/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "BotMovementFlags.h"
#include "BotPathGenerator.h"
#include "JumpArc.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "Player.h"
#include "PlayerbotAIConfig.h"
#include "PlayerMovementMgr.h"
#include "SpellAuraEffects.h"
#include "TravelMgr.h"
#include "WorldPacket.h"
#include <algorithm>
#include <vector>

namespace
{
constexpr uint32 FLYING_FLAGS = MOVEMENTFLAG_CAN_FLY | MOVEMENTFLAG_DISABLE_GRAVITY | MOVEMENTFLAG_FLYING;
// A bot that flies has landed when it stands this near to the ground.
constexpr float LANDING_HEIGHT = 1.0f;
// The core counts a unit as in the water when 75% of its height is (Unit::ProcessTerrainStatusUpdate).
constexpr float SWIM_DEPTH_PART = 0.8f;
constexpr float MIN_SETTLE_HEIGHT = 0.3f;
// A path on the surface is half a yard above it, a flight ends at most LANDING_HEIGHT above it, and a fight can stop a
// bot on its way down from a bank.
constexpr float MAX_SINK_HEIGHT = 2.0f;
constexpr float MAX_AIR_HEIGHT = 1000.0f;

// The packet for a unit without a client. A client shows an update as from another client, such as a heartbeat, later
// than the moves of the core: the bot would stand still, and jump back.
void Send(Player* bot, uint16 opcode)
{
    WorldPacket data(opcode, 9);
    data << bot->GetPackGUID();
    bot->SendMessageToSet(&data, false);
}

/// Does its player fly near it?
bool IsNearFlyingMaster(Player const* bot, Player const* master)
{
    return master && master != bot && master->IsInWorld() && master->IsInMap(bot) &&
           master->HasUnitMovementFlag(MOVEMENTFLAG_FLYING) &&
           bot->GetExactDist2d(master) < sPlayerbotAIConfig.SightDistance;
}

/// Lets a bot fly up or land, together with its player.
void UpdateFlying(Player* bot, Player const* master)
{
    if (!bot->IsFreeFlying())
    {
        return;
    }

    // In a dungeon only a spell lets it fly. A bot without a player does not wait for one.
    if (IsNearFlyingMaster(bot, master) || (bot->GetMap()->IsDungeon() && (!master || master == bot)))
    {
        BotMovementFlags::TakeOff(bot);
        return;
    }

    // On its own trip (MovementAction::FlyDirect) the bot starts near the ground.
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType() == ESCORT_MOTION_TYPE || bot->GetMap()->IsDungeon())
    {
        return;
    }

    // After a login or a teleport the bot can be in the air without the flags.
    float const ground = bot->GetMapWaterOrGroundLevel(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    if (bot->GetPositionZ() < ground + LANDING_HEIGHT)
    {
        BotMovementFlags::Land(bot);
    }
    else if (ground > INVALID_HEIGHT && bot->GetPositionZ() > ground + BotMovementFlags::LANDED_HEIGHT &&
             !bot->isMoving())
    {
        BotMovementFlags::TakeOff(bot);
    }
}

/// A move goes along the surface or in the water, and nothing pulls a bot up or down after it. Without a move, a bot
/// with Water Walking stands on the surface, and one without it floats in deep water.
void SettleInWater(Player* bot, bool walksOnWater)
{
    LiquidData const& liquid = bot->GetLiquidData();
    if (liquid.Status == LIQUID_MAP_NO_WATER || bot->HasUnitMovementFlag(FLYING_FLAGS) || bot->GetTransport() ||
        !bot->movespline->Finalized() || bot->HasUnitState(UNIT_STATE_NOT_MOVE) || bot->IsMovementPreventedByCasting())
    {
        return;
    }

    float const z = bot->GetPositionZ();
    float height = liquid.Level;
    if (walksOnWater)
    {
        if (z > height - MIN_SETTLE_HEIGHT)
        {
            return;
        }
    }
    else
    {
        // GetFloorZ does not know small models, such as a hut on poles, a rock or a boat.
        height -= BotMovementFlags::GetSwimDepth(bot);
        if (!(liquid.Flags & (MAP_LIQUID_TYPE_WATER | MAP_LIQUID_TYPE_OCEAN)) || z < height + MIN_SETTLE_HEIGHT ||
            z > liquid.Level + MAX_SINK_HEIGHT || height < liquid.DepthLevel ||
            height < bot->GetMapHeight(bot->GetPositionX(), bot->GetPositionY(), z))
        {
            return;
        }
    }

    Movement::MoveSplineInit init(bot);
    init.MoveTo(bot->GetPositionX(), bot->GetPositionY(), height);
    init.SetOrientationFixed(true);
    init.Launch();
}

/// The points of a way have a fixed height: on the surface, or in the water. When Water Walking begins or ends on the
/// way, the bot needs a new one to the same place. Not in dungeons and raids, where the strategies move the bot.
void RenewWay(Player* bot)
{
    MotionMaster* motionMaster = bot->GetMotionMaster();
    if (motionMaster->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE || bot->movespline->Finalized() ||
        bot->HasUnitState(UNIT_STATE_CHARGING) || bot->HasUnitMovementFlag(FLYING_FLAGS) || bot->GetTransport() ||
        bot->GetMap()->IsDungeon())
    {
        return;
    }

    G3D::Vector3 const end = bot->movespline->FinalDestination();
    BotPathGenerator path(bot);
    path.CalculatePath(end.x, end.y, end.z, false);
    // Without a whole way to that place the old one is better.
    constexpr uint32 NO_WAY = PATHFIND_NOPATH | PATHFIND_NOT_USING_PATH | PATHFIND_SHORT | PATHFIND_INCOMPLETE;
    if (path.GetPath().size() < 2 || path.GetPathType() & NO_WAY)
    {
        return;
    }

    // Its last point has the new height.
    G3D::Vector3 const goal = path.GetPath().back();
    motionMaster->Clear();
    motionMaster->MovePoint(0, goal.x, goal.y, goal.z, FORCED_MOVEMENT_NONE, 0.0f, 0.0f, /*generatePath*/ true,
                            /*forceDestination*/ false);
}

/// Levitate. The core tells only the client of the player about it, so everybody saw the bot stand on the ground. A bot
/// walks on the ground, and floats again when it stands still.
void UpdateHover(Player* bot)
{
    bool const hovers = bot->IsAlive() && bot->HasHoverAura();
    if (hovers != bot->IsHovering())
    {
        if (hovers)
        {
            bot->AddUnitMovementFlag(MOVEMENTFLAG_HOVER);
        }
        else
        {
            bot->RemoveUnitMovementFlag(MOVEMENTFLAG_HOVER);
        }

        Send(bot, hovers ? SMSG_SPLINE_MOVE_SET_HOVER : SMSG_SPLINE_MOVE_UNSET_HOVER);
    }

    if (!hovers || !bot->IsStandState() || bot->HasUnitMovementFlag(FLYING_FLAGS) || bot->GetTransport() ||
        !bot->movespline->Finalized() || bot->HasUnitState(UNIT_STATE_NOT_MOVE) || bot->IsMovementPreventedByCasting())
    {
        return;
    }

    float const x = bot->GetPositionX();
    float const y = bot->GetPositionY();
    float const ground = bot->GetMapWaterOrGroundLevel(x, y, bot->GetPositionZ());
    float const height = ground + bot->GetHoverHeight();
    if (ground <= INVALID_HEIGHT || bot->GetPositionZ() > height - MIN_SETTLE_HEIGHT)
    {
        return;
    }

    Movement::MoveSplineInit init(bot);
    init.MoveTo(x, y, height);
    init.SetOrientationFixed(true);
    init.Launch();
}

/// Lets a bot swim or walk, by the water around it.
void UpdateSwimming(Player* bot, bool walksOnWater)
{
    // The ground can be a ship, a dock or stairs in the water: the liquid data only knows the terrain.
    LiquidData const& liquid = bot->GetLiquidData();
    bool const swims =
        !walksOnWater && !bot->GetTransport() && !bot->HasUnitMovementFlag(FLYING_FLAGS) &&
        liquid.Status & MAP_LIQUID_STATUS_IN_CONTACT &&
        liquid.Level - std::max(liquid.DepthLevel, bot->GetFloorZ()) >= BotMovementFlags::GetSwimDepth(bot);
    if (bot->SetSwim(swims))
    {
        Send(bot, swims ? SMSG_SPLINE_MOVE_START_SWIM : SMSG_SPLINE_MOVE_STOP_SWIM);
        // A move keeps the speed of its start.
        bot->propagateSpeedChange();
    }

    // A teleport takes the movement flag away, and only that.
    if (!swims)
    {
        bot->RemoveUnitFlag(UNIT_FLAG_SWIMMING);
    }

    // As the core does when a client reports it (WorldSession::ProcessMovementInfo).
    bot->SetInWater(swims);
}
}  // namespace

float BotMovementFlags::GetSurfaceBelow(Unit const* unit, float* ground)
{
    float const x = unit->GetPositionX();
    float const y = unit->GetPositionY();
    return unit->GetMapWaterOrGroundLevel(x, y, unit->GetMapHeight(x, y, unit->GetPositionZ(), true, MAX_AIR_HEIGHT),
                                          ground);
}

void BotMovementFlags::PutOnGround(Player* bot)
{
    constexpr float STANDING_HEIGHT = 2.0f;
    constexpr float NAVMESH_RANGE = 5.0f;
    constexpr float WALKABLE_RANGE = 50.0f;

    // The core can send a bot away at the login, from a dungeon that it may not enter. This teleport would take the
    // place of that one.
    if (!bot->IsInWorld() || bot->GetMovementMgr().IsBeingTeleported() || bot->IsInFlight() || bot->GetTransport())
    {
        return;
    }

    Position const& position = bot->GetPosition();
    float const ground = GetSurfaceBelow(bot);
    if (ground <= INVALID_HEIGHT || position.GetPositionZ() < ground + STANDING_HEIGHT)
    {
        return;
    }

    // On a peak or a steep slope the bot could not walk away: then to the nearest place where it can.
    WorldPosition landing(bot->GetMapId(), position.GetPositionX(), position.GetPositionY(), ground);
    G3D::Vector3 const below(position.GetPositionX(), position.GetPositionY(), ground);
    if (BotPathGenerator::IsOnNavMesh(bot->GetMap(), below, NAVMESH_RANGE) ||
        (!bot->GetMap()->IsDungeon() && landing.ClosestCorrectPoint(WALKABLE_RANGE, WALKABLE_RANGE)))
    {
        bot->NearTeleportTo(landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ(),
                            position.GetOrientation());
    }
}

bool BotMovementFlags::WalksOnWater(Unit const* unit)
{
    // The core also gives it to a ghost (Player::BuildPlayerRepop).
    return unit->HasWaterWalkAura() || unit->HasGhostAura();
}

void BotMovementFlags::EndWaterWalking(Player* bot)
{
    std::vector<std::pair<uint32, ObjectGuid>> ending;
    for (AuraEffect const* effect : bot->GetAuraEffectsByType(SPELL_AURA_WATER_WALK))
    {
        bool const isShared = bot->GetGroup() && effect->GetCasterGUID() == bot->GetGUID() &&
                              effect->GetSpellInfo()->Effects[effect->GetEffIndex()].IsAreaAuraEffect();
        if (!isShared)
        {
            ending.push_back({effect->GetId(), effect->GetCasterGUID()});
        }
    }

    for (auto const& [spellId, caster] : ending)
    {
        bot->RemoveAurasDueToSpell(spellId, caster);
    }
}

float BotMovementFlags::GetSwimDepth(Unit const* unit)
{
    return SWIM_DEPTH_PART * unit->GetCollisionHeight();
}

void BotMovementFlags::TakeOff(Player* bot)
{
    // The core takes the flags of a move away before it roots a unit.
    if (bot->HasUnitMovementFlag(MOVEMENTFLAG_FLYING) || bot->IsRooted())
    {
        return;
    }

    bot->AddUnitMovementFlag(FLYING_FLAGS);
    Send(bot, SMSG_SPLINE_MOVE_SET_FLYING);
}

void BotMovementFlags::Land(Player* bot)
{
    if (!bot->HasUnitMovementFlag(FLYING_FLAGS))
    {
        return;
    }

    bot->RemoveUnitMovementFlag(FLYING_FLAGS);
    Send(bot, SMSG_SPLINE_MOVE_UNSET_FLYING);
}

void BotMovementFlags::EndFlight(Player* bot)
{
    Land(bot);
    JumpArc::Drop(bot);
}

bool BotMovementFlags::IsLiftedBySpell(Player const* bot)
{
    ShapeshiftForm const form = bot->GetShapeshiftForm();
    return bot->IsAlive() && bot->IsFreeFlying() && !bot->GetMap()->IsDungeon() && !bot->IsMounted() &&
           form != FORM_FLIGHT && form != FORM_FLIGHT_EPIC;
}

bool BotMovementFlags::IsFloating(Player const* bot)
{
    return bot->IsFlying() && IsLiftedBySpell(bot);
}

bool BotMovementFlags::CanFloatTo(Player const* bot, float x, float y, float z)
{
    return z > bot->GetMapWaterOrGroundLevel(x, y, z) + LANDED_HEIGHT && bot->IsWithinLOS(x, y, z);
}

bool BotMovementFlags::StaysBelow(Player const* bot, Unit const* flyer)
{
    return flyer->IsFlying() && !bot->IsFreeFlying() && !bot->IsFlying() && !bot->GetVehicle();
}

bool BotMovementFlags::PutBelow(Player const* bot, float x, float y, float& z)
{
    float ground = INVALID_HEIGHT;
    bot->UpdateAllowedPositionZ(x, y, z, &ground);
    return ground > INVALID_HEIGHT;
}

bool BotMovementFlags::IsMasterDiving(Player const* bot, Player const* master)
{
    return master && master != bot && master->IsInMap(bot) && master->IsUnderWater() &&
           bot->GetExactDist2d(master) < sPlayerbotAIConfig.SightDistance;
}

void BotMovementFlags::Update(Player* bot, Player const* master)
{
    if (bot->IsInFlight() || bot->GetVehicle())
    {
        return;
    }

    if (!bot->IsFreeFlying() && bot->HasUnitMovementFlag(FLYING_FLAGS))
    {
        EndFlight(bot);
    }

    if (!bot->IsAlive() && !bot->HasPlayerFlag(PLAYER_FLAGS_GHOST))
    {
        return;
    }

    UpdateFlying(bot, master);

    // A player who wants to dive ends the effect.
    if (bot->HasWaterWalkAura() && IsMasterDiving(bot, master))
    {
        EndWaterWalking(bot);
    }

    // It lifts nobody up from the depth.
    bool const walksOnWater = WalksOnWater(bot) && !bot->IsUnderWater();
    if (walksOnWater != bot->HasUnitMovementFlag(MOVEMENTFLAG_WATERWALKING))
    {
        if (walksOnWater)
        {
            bot->AddUnitMovementFlag(MOVEMENTFLAG_WATERWALKING);
        }
        else
        {
            bot->RemoveUnitMovementFlag(MOVEMENTFLAG_WATERWALKING);
        }

        Send(bot, walksOnWater ? SMSG_SPLINE_MOVE_WATER_WALK : SMSG_SPLINE_MOVE_LAND_WALK);
        RenewWay(bot);
    }

    SettleInWater(bot, walksOnWater);
    UpdateSwimming(bot, walksOnWater);
    UpdateHover(bot);
}
