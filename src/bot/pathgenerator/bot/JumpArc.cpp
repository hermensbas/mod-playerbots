/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "JumpArc.h"
#include "BotMovementFlags.h"
#include "BotPathGenerator.h"
#include "LastMovementValue.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "MovementTypedefs.h"
#include "Player.h"
#include "Playerbots.h"
#include "PlayerMovementMgr.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr float MAX_TIME_STEP = 0.1f;
// The way between two checks for a wall, in yards.
constexpr float MAX_WAY_STEP = 1.0f;
constexpr uint32 MAX_STEPS = 500;
// Finds the moment of the landing in a time step.
constexpr uint32 LANDING_SEARCH_STEPS = 6;
// A ledge that is higher than this is a wall (cmangos checks for a wall at this height too).
constexpr float MAX_LEDGE = 0.5f;
// Deeper below the terrain than this, a bot is in a cave or a house.
constexpr float UNDER_TERRAIN_DEPTH = 1.0f;
// Without a way a client shows no flight, and the core has no time for it.
constexpr float MIN_SPEED = 0.4f;
// The core refuses a slower jump.
constexpr float MIN_JUMP_SPEED = 0.11f;
// cmangos: 200 yards.
constexpr float KNOCKBACK_MAX_DROP = 200.0f;
// The scripts of dungeons and raids do not count on bots that fall off a platform.
constexpr float KNOCKBACK_MAX_DROP_DUNGEON = 5.0f;
// Something that ends a flight can happen much higher than a knockback.
constexpr float DROP_MAX_HEIGHT = 1000.0f;
// Not a step or a bump.
constexpr float MIN_FALL_HEIGHT = 0.5f;
// How far the navmesh may be from a landing.
constexpr float LANDING_MESH_RANGE = 2.0f;
// The damage of a fall starts at 13.48 yards (Player::HandleFall).
constexpr float SAFE_FALL_HEIGHT = 13.0f;
}  // namespace

JumpArc JumpArc::Jump(Player const* bot, WorldPosition const& start, float angle, float speed, float maxDrop)
{
    return Calculate(bot, start, angle, speed, JUMP_SPEED, maxDrop, false);
}

JumpArc JumpArc::Knockback(Player* bot, float angle, float speed, float verticalSpeed)
{
    if (bot->isSwimming() || IsSelfBot(bot) || bot->IsFlying() || bot->GetTransport())
    {
        return {};
    }

    bool const isDungeon = bot->GetMap()->IsDungeon();
    JumpArc const arc = Calculate(bot, WorldPosition(bot), angle, speed, verticalSpeed,
                                  isDungeon ? KNOCKBACK_MAX_DROP_DUNGEON : KNOCKBACK_MAX_DROP, true);
    if (arc.IsEmpty() || (isDungeon && arc._isInLiquid))
    {
        return {};
    }

    WorldPosition const& landing = arc._landing;
    G3D::Vector3 const point(landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ());
    return arc._isInLiquid || BotPathGenerator::IsOnNavMesh(bot->GetMap(), point, LANDING_MESH_RANGE) ? arc : JumpArc();
}

JumpArc JumpArc::KnockbackToEdge(Player* bot, float angle, float speed, float verticalSpeed)
{
    float const gravity = float(Movement::gravity);
    verticalSpeed = std::max(verticalSpeed, 0.0f);
    Position landing = bot->GetPosition();
    bot->MovePositionToFirstCollision(landing, speed * 2.0f * verticalSpeed / gravity, angle - bot->GetOrientation());

    JumpArc arc;
    arc._landing =
        WorldPosition(bot->GetMapId(), landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ());
    arc._isInLiquid = bot->GetMap()->IsInWater(bot->GetPhaseMask(), landing.GetPositionX(), landing.GetPositionY(),
                                               landing.GetPositionZ(), bot->GetCollisionHeight());
    arc._top = bot->GetPositionZ() + verticalSpeed * verticalSpeed / (2.0f * gravity);
    // Up to the top, and down from there. The landing can be higher than the top.
    arc._time = (verticalSpeed + std::sqrt(2.0f * gravity * std::max(0.0f, arc.GetFallHeight()))) / gravity;
    return bot->GetExactDist(&landing) > MIN_JUMP_SPEED * arc._time ? arc : JumpArc();
}

namespace
{
/// What a bot lands on.
struct Surface
{
    float z;
    bool isLiquid = false;
    bool isLava = false;
};
}  // namespace

JumpArc JumpArc::Calculate(Player const* bot, WorldPosition const& start, float angle, float speed, float verticalSpeed,
                           float maxDrop, bool isKnocked)
{
    Map* map = bot->GetMap();
    uint32 const phaseMask = bot->GetPhaseMask();
    float const height = bot->GetCollisionHeight();
    float const gravity = float(Movement::gravity);
    // In less deep water the bot lands on the ground.
    float const swimDepth = BotMovementFlags::GetSwimDepth(bot);
    speed = std::max(speed, MIN_SPEED);
    float const step = std::min(MAX_TIME_STEP, MAX_WAY_STEP / speed);

    // At the height of the knees and of the head. The line of sight does not see the terrain.
    bool const isUnderTerrain =
        start.GetPositionZ() < map->GetGridHeight(start.GetPositionX(), start.GetPositionY()) - UNDER_TERRAIN_DEPTH;
    auto const isFree = [&](G3D::Vector3 const& from, G3D::Vector3 const& to)
    {
        if ((!isUnderTerrain && map->GetGridHeight(to.x, to.y) > to.z + MAX_LEDGE) ||
            BotPathGenerator::EntersImpassable(map, from, to))
        {
            return false;
        }

        for (float const up : {MAX_LEDGE, height})
        {
            if (!map->isInLineOfSight(from.x, from.y, from.z + up, to.x, to.y, to.z + up, phaseMask,
                                      LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
            {
                return false;
            }
        }

        return true;
    };

    // The first surface below a bot that comes from the height `fromZ`.
    auto const getSurface = [&](float fromZ, G3D::Vector3 const& to)
    {
        Surface surface;
        surface.z =
            map->GetHeight(phaseMask, to.x, to.y, std::max(fromZ, to.z) + height, true, 2.0f * maxDrop + height);
        LiquidData const liquid = map->GetLiquidData(phaseMask, to.x, to.y, to.z, height, {});
        // A bot that stands in the water does not land on it when it jumps off.
        if (liquid.Status == LIQUID_MAP_NO_WATER || liquid.Level <= surface.z || fromZ < liquid.Level)
        {
            return surface;
        }

        surface.isLava = liquid.Flags & (MAP_LIQUID_TYPE_MAGMA | MAP_LIQUID_TYPE_SLIME);
        surface.isLiquid = surface.isLava || liquid.Level - surface.z >= swimDepth;
        if (surface.isLiquid)
        {
            surface.z = liquid.Level;
        }

        return surface;
    };

    G3D::Vector3 position(start.GetPositionX(), start.GetPositionY(), start.GetPositionZ());
    G3D::Vector3 velocity(speed * std::cos(angle), speed * std::sin(angle), verticalSpeed);
    auto const getNext = [&](float time)
    {
        G3D::Vector3 next = position + velocity * time;
        next.z -= gravity * time * time / 2.0f;
        return next;
    };

    JumpArc arc;
    arc._top = position.z;
    float time = 0.0f;
    bool isAtWall = false;
    for (uint32 i = 0; i < MAX_STEPS; ++i)
    {
        G3D::Vector3 const next = getNext(step);
        if (next.z <= getSurface(position.z, next).z)
        {
            float before = 0.0f;
            float after = step;
            for (uint32 j = 0; j < LANDING_SEARCH_STEPS; ++j)
            {
                float const middle = (before + after) / 2.0f;
                G3D::Vector3 const point = getNext(middle);
                (point.z <= getSurface(position.z, point).z ? after : before) = middle;
            }

            G3D::Vector3 landing = getNext(after);
            Surface const surface = getSurface(position.z, landing);
            float const ledge = surface.z - landing.z;
            landing.z = surface.z;
            if (ledge <= MAX_LEDGE && isFree(position, landing))
            {
                if (surface.isLava && !isKnocked)
                {
                    return {};
                }

                arc._landing = WorldPosition(start.GetMapId(), landing.x, landing.y, landing.z);
                arc._time = time + after;
                arc._isInLiquid = surface.isLiquid;
                arc._isInLava = surface.isLava;
                return arc;
            }
        }
        else if (isFree(position, next))
        {
            position = next;
            velocity.z -= gravity * step;
            time += step;
            arc._top = std::max(arc._top, position.z);
            if (start.GetPositionZ() - position.z > maxDrop)
            {
                return {};
            }

            continue;
        }

        if (!isKnocked)
        {
            return {};
        }

        // Under a ceiling the bot flies on. At a wall it comes off it a little, and falls down.
        G3D::Vector3 const level(next.x, next.y, position.z);
        if (velocity.z > 0.0f && getSurface(position.z, level).z <= level.z && isFree(position, level))
        {
            velocity.z = 0.0f;
        }
        else if (!isAtWall)
        {
            isAtWall = true;
            velocity.x = -MIN_SPEED * std::cos(angle);
            velocity.y = -MIN_SPEED * std::sin(angle);
        }
        else if (velocity.z > 0.0f)
        {
            velocity.z = 0.0f;
        }
        else
        {
            return {};
        }
    }

    return {};
}

bool JumpArc::IsHarmless() const
{
    return !_isInLava && (_isInLiquid || GetFallHeight() < SAFE_FALL_HEIGHT);
}

void JumpArc::Fly(Player* bot, Facing facing, bool isKnocked) const
{
    // The core puts the arc on the straight line to the landing, and takes the time from its length and the speed. This
    // height makes that the arc of a real fall.
    float const verticalSpeed = float(Movement::gravity) * _time / 2.0f;
    float const speed = std::max(MIN_JUMP_SPEED, bot->GetExactDist(&_landing) / _time);
    bot->GetMotionMaster()->MoveJump(_landing.GetPositionX(), _landing.GetPositionY(), _landing.GetPositionZ(), speed,
                                     verticalSpeed);
    if (facing != Facing::AHEAD)
    {
        // The core has no such jump. Its move only waits for the end of the spline, so it goes along with this one. The
        // first spline already looks ahead, and a new one takes over where it looks.
        bot->DisableSpline();
        Movement::MoveSplineInit init(bot);
        init.MoveTo(_landing.GetPositionX(), _landing.GetPositionY(), _landing.GetPositionZ());
        init.SetParabolic(verticalSpeed * _time / 4.0f, 0.0f);
        init.SetVelocity(speed);
        if (facing == Facing::BACK)
        {
            init.SetOrientationInversed();
        }
        else
        {
            init.SetOrientationFixed(true);
        }

        init.Launch();
    }

    uint32 const spline = bot->movespline->GetId();
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (!botAI)
    {
        return;
    }

    LastMovement& lastMove = botAI->GetAiObjectContext()->GetValue<LastMovement&>("last movement")->Get();
    lastMove.jumpSpline = spline;
    lastMove.isKnocked = isKnocked;

    // A player who can fly does not come down: it floats at the highest point until the spell ends. The spell can come
    // after the push. Not after a fall without a push (Drop): the mount is gone then, and its spell for a moment not
    // yet.
    if (float const rise = _top - bot->GetPositionZ(); isKnocked && rise > 0.0f)
    {
        uint32 const riseTime = std::sqrt(2.0f * rise / float(Movement::gravity)) * IN_MILLISECONDS;
        bot->m_Events.AddEventAtOffset(
            [bot, spline]
            {
                if (!bot->IsInWorld() || bot->movespline->Finalized() || bot->movespline->GetId() != spline ||
                    !BotMovementFlags::IsLiftedBySpell(bot))
                {
                    return;
                }

                BotMovementFlags::TakeOff(bot);
                bot->StopMoving();
                bot->GetMotionMaster()->Clear();
                LOG_DEBUG("playerbots", "[Knockback] {} floats at ({:.0f},{:.0f},{:.0f}) map {}", bot->GetName(),
                          bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId());
            },
            Milliseconds(riseTime));
    }

    // The client of a player reports the landing.
    bot->m_Events.AddEventAtOffset(
        [bot, spline, arc = *this]
        {
            if (!bot->IsInWorld() || !bot->IsAlive() || bot->GetMapId() != arc._landing.GetMapId())
            {
                return;
            }

            // The core counts the time of the events before that of the splines, so the bot is still on its way here.
            if (bot->movespline->Finalized())
            {
                Drop(bot);
                return;
            }

            if (bot->movespline->GetId() != spline)
            {
                return;
            }

            if (!arc._isInLiquid && !bot->IsFlying() && arc.GetFallHeight() >= SAFE_FALL_HEIGHT)
            {
                MovementInfo landing = bot->m_movementInfo;
                landing.pos.Relocate(arc._landing);
                bot->GetMovementMgr().SetFallInformation(0, arc._top);
                bot->GetMovementMgr().HandleFall(landing);
                bot->GetMovementMgr().SetFallInformation(0, arc._landing.GetPositionZ());
            }

            bot->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_LANDING);
        },
        Milliseconds(bot->movespline->Duration()));
}

void JumpArc::Drop(Player* bot)
{
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (!botAI || IsSelfBot(bot) || bot->IsFlying() || bot->IsInFlight() || bot->GetTransport() || bot->GetVehicle())
    {
        return;
    }

    // A fall would end the move of a bot that runs away in fear.
    MovementGeneratorType const move = bot->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_CONTROLLED);
    if (move != NULL_MOTION_TYPE && move != EFFECT_MOTION_TYPE)
    {
        return;
    }

    // It falls already.
    if (botAI->GetAiObjectContext()->GetValue<LastMovement&>("last movement")->Get().IsJumping(bot))
    {
        return;
    }

    // On the ground, or in the water.
    float const surface = bot->GetMapWaterOrGroundLevel(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    if (surface <= INVALID_HEIGHT || bot->GetPositionZ() < surface + MIN_FALL_HEIGHT)
    {
        return;
    }

    JumpArc const arc = Calculate(bot, WorldPosition(bot), bot->GetOrientation(), 0.0f, 0.0f, DROP_MAX_HEIGHT, true);
    if (!arc.IsEmpty())
    {
        arc.Fly(bot, Facing::AHEAD, true);
        return;
    }

    // The core sets the flag of a fall, and the client of a player takes it away.
    bot->GetMotionMaster()->MoveFall();
    bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR);
}
