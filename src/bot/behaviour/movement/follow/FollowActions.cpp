/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "FollowActions.h"
#include "BotMovementFlags.h"
#include "Event.h"
#include "Formations.h"
#include "GameObjectModel.h"
#include "MotionMaster.h"
#include "NewRpgHelpers.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"
#include "ServerFacade.h"
#include "Transport.h"
#include <cmath>

namespace
{
// The deck of a transport is searched this far above and below the feet of the player.
constexpr float DECK_HEIGHT_RANGE = 2.0f;

// A bot that finds no way to its far player looks again after this time.
constexpr uint32 NO_WAY_RETRY_MS = 5 * IN_MILLISECONDS;

// The time for the cast of the mount, and the time before the next try.
constexpr uint32 MOUNT_CAST_WAIT_MS = 3 * IN_MILLISECONDS;
constexpr uint32 MOUNT_RETRY_MS = 15 * IN_MILLISECONDS;

/// Is this a lift, and not a ship?
bool IsLift(Transport const* transport)
{
    return transport && transport->IsStaticTransport();
}
}  // namespace

// The bot and its player are not on the same lift, ship or zeppelin.
bool FollowAction::IsOnOtherTransport(Player* master)
{
    if (!botAI->IsSafe(master) || !master->IsInWorld() || bot->GetVehicle() ||
        bot->GetTransport() == master->GetTransport())
    {
        return false;
    }

    return ServerFacade::instance().IsDistanceLessOrEqualThan(ServerFacade::instance().GetDistance2d(bot, master),
                                                              sPlayerbotAIConfig.SightDistance);
}

float FollowAction::GetDistanceOnTransport()
{
    return botAI->GetRange("follow") + bot->GetCombatReach();
}

// The player steps on at the edge and walks on. In cmangos the bot follows over the navmesh of the platform. This core
// has none, so the bot goes to its place once more when the player stands still.
bool FollowAction::IsBehindOnLift(Player* master)
{
    return botAI->IsSafe(master) && !master->isMoving() && IsLift(bot->GetTransport()) &&
           bot->GetTransport() == master->GetTransport() &&
           bot->m_movementInfo.transport.pos.GetExactDist2d(&master->m_movementInfo.transport.pos) >
               GetDistanceOnTransport() + 1.0f;
}

// The place of the bot next to its player on the deck, as far away as on foot. Without a deck there it is closer, or
// the place of the player.
Position FollowAction::GetPlaceOnTransport(Player* master, Transport* transport)
{
    // From the place of the player on the deck: the position in the world is behind when the transport moves.
    float x, y, z, o;
    master->m_movementInfo.transport.pos.GetPosition(x, y, z, o);
    transport->CalculatePassengerPosition(x, y, z, &o);
    Position const player(x, y, z, o);
    float const angle = o + GetFollowAngle();
    float const distance = GetDistanceOnTransport();

    for (float const range : {distance, distance / 2.0f})
    {
        Position place = player;
        place.m_positionX += range * std::cos(angle);
        place.m_positionY += range * std::sin(angle);

        // The deck, at most DECK_HEIGHT_RANGE higher or lower than the player.
        G3D::Ray const down(G3D::Vector3(place.m_positionX, place.m_positionY, place.m_positionZ + DECK_HEIGHT_RANGE),
                            G3D::Vector3(0.0f, 0.0f, -1.0f));
        float depth = 2.0f * DECK_HEIGHT_RANGE;
        if (transport->m_model && transport->m_model->intersectRay(down, depth, false, master->GetPhaseMask(),
                                                                   VMAP::ModelIgnoreFlags::Nothing))
        {
            place.m_positionZ += DECK_HEIGHT_RANGE - depth;
            return place;
        }
    }

    return player;
}

// Port of cmangos MovementAction::FollowOnTransport. The bot goes to its player at once, on the transport and off it.
bool FollowAction::FollowOnTransport(Player* master)
{
    if (!IsOnOtherTransport(master) && !IsBehindOnLift(master))
    {
        return false;
    }

    bot->GetMotionMaster()->Clear();
    bot->StopMoving();

    if (Transport* transport = bot->GetTransport())
    {
        transport->RemovePassenger(bot, true);
    }

    Transport* transport = master->GetTransport();
    bot->UpdatePosition(transport ? GetPlaceOnTransport(master, transport) : master->GetPosition(), true);

    if (transport)
    {
        transport->AddPassenger(bot, true);
    }

    bot->SendMovementFlagUpdate();
    return true;
}

// The player is out of sight or on another continent. A trip ends near the player, not at the edge of the sight: the
// last part can need a lift.
bool FollowAction::IsFarFromPlayer()
{
    bool const isFar =
        botAI->IsFarFromPlayer(isTravelling ? sPlayerbotAIConfig.FarDistance : sPlayerbotAIConfig.SightDistance);
    if (!isFar)
    {
        isTravelling = false;
    }

    return isFar;
}

// From cmangos (Follow, MoveTo2): the bot travels to its player as on its own trips, with lifts, flight masters, ships
// and portals.
bool FollowAction::JourneyToPlayer(Player* master)
{
    // A ship takes the player on. The bot goes when the player is off.
    if (master->GetTransport() || (noWayTime && GetMSTimeDiffToNow(noWayTime) < NO_WAY_RETRY_MS))
    {
        return false;
    }

    // No path ends in the air: a bot that cannot fly goes to the ground below its player, and waits there.
    WorldPosition destination(master);
    if (BotMovementFlags::StaysBelow(bot, master) && master->FindMap() == bot->FindMap())
    {
        float z = destination.GetPositionZ();
        if (!BotMovementFlags::PutBelow(bot, destination.GetPositionX(), destination.GetPositionY(), z))
        {
            return false;
        }

        destination.setZ(z);
        if (bot->GetExactDist(&destination) < sPlayerbotAIConfig.TooCloseDistance)
        {
            return false;
        }
    }

    // Let the bot finish its leg, as on its own trips. A new command while it moves takes another shortcut each time,
    // and on a winding way the bot goes back and forth.
    if (isTravelling && bot->isMoving())
    {
        return true;
    }

    // The move interrupts the cast of the mount.
    if (bot->HasUnitState(UNIT_STATE_CASTING) && GetMSTimeDiffToNow(mountTime) < MOUNT_CAST_WAIT_MS)
    {
        return true;
    }

    // For a long way the bot mounts first, and again after a fight.
    if (!bot->IsMounted() && !bot->IsInCombat() && botAI->IsFarFromPlayer(sPlayerbotAIConfig.SightDistance) &&
        (!mountTime || GetMSTimeDiffToNow(mountTime) > MOUNT_RETRY_MS))
    {
        mountTime = getMSTime();
        if (botAI->DoSpecificAction("check mount state", Event(), true))
        {
            return true;
        }
    }

    // Far from the player each bot chooses its own way, as for its own trips. It does not go past the player to a town.
    NewRpgInfo& info = botAI->rpgInfo;
    info.moveFarPos = destination;
    if (!isTravelling)
    {
        NewRpgHelpers::ChooseRoute(botAI, destination);
    }

    if (bot->GetExactDist2d(&destination) < bot->GetExactDist2d(&info.routeTown))
    {
        info.routeTown = WorldPosition();
    }

    WorldPosition const goal = NewRpgHelpers::GetNextGoal(botAI, destination);
    isTravelling = JourneyTo(goal);
    if (!isTravelling && (!(goal == destination) || info.prefersFlight))
    {
        // No way to the town, or the flight did not start.
        info.ClearRoute();
        isTravelling = JourneyTo(destination);
    }

    noWayTime = isTravelling ? 0 : getMSTime();
    return isTravelling;
}

bool FollowAction::Execute(Event /*event*/)
{
    Formation* formation = AI_VALUE(Formation*, "formation");
    std::string const target = formation->GetTargetName();

    // From cmangos: the living wait at the corpse, and do not run after the ghost. Here also when the ghost is on
    // another map, outside of a dungeon.
    if (Player const* leader = botAI->GetFollowTarget();
        leader && bot->IsAlive() && !leader->IsAlive() && leader->HasCorpse())
    {
        if (WorldLocation const corpse = leader->GetCorpseLocation(); corpse.GetMapId() == bot->GetMapId())
        {
            return bot->GetExactDist(&corpse) > sPlayerbotAIConfig.SpellDistance &&
                   MoveTo(corpse.GetMapId(), corpse.GetPositionX(), corpse.GetPositionY(), corpse.GetPositionZ());
        }
    }

    // "follow target": the ships and journeys of its own player do not count then.
    Player* master = botAI->GetMaster();
    bool const isWithPlayer = botAI->GetFollowTarget() == master;
    if (isWithPlayer && FollowOnTransport(master))
    {
        return true;
    }

    if (isWithPlayer && IsFarFromPlayer())
    {
        return JourneyToPlayer(master);
    }

    bool moved = false;
    if (!target.empty())
    {
        moved = Follow(AI_VALUE(Unit*, target));
    }
    else
    {
        WorldLocation loc = formation->GetLocation();
        if (Formation::IsNullLocation(loc) || loc.GetMapId() == MAPID_INVALID)
        {
            return false;
        }

        // In a straight line when there is no path, for example up to a player on a roof. Not down from an island of
        // Outland, to the ground far below a player who flies.
        bool const isExact = !master || !BotMovementFlags::StaysBelow(bot, master);
        MovementPriority priority = botAI->GetState() == BOT_STATE_COMBAT ? MovementPriority::MOVEMENT_COMBAT
                                                                          : MovementPriority::MOVEMENT_NORMAL;
        moved = MoveTo(loc.GetMapId(), loc.GetPositionX(), loc.GetPositionY(), loc.GetPositionZ(), false, false, false,
                       isExact, priority, true);
    }

    // This section has been commented out because it was forcing the pet to
    // follow the bot on every "follow" action tick, overriding any attack or
    // stay commands that might have been issued by the player.
    // if (Pet* pet = bot->GetPet())
    // {
    //     botAI->PetFollow();
    // }
    // if (moved)
    // botAI->SetNextCheckDelay(sPlayerbotAIConfig.ReactDelay);

    return moved;
}

bool FollowAction::isUseful()
{
    // Otherwise a bot that is knocked back ends its flight in the air (cmangos).
    if (!botAI->CanMove())
    {
        return false;
    }

    // move from group takes priority over follow as it's added and removed automatically
    // (without removing/adding follow)
    if (botAI->HasStrategy("move from group", BOT_STATE_COMBAT) ||
        botAI->HasStrategy("move from group", BOT_STATE_NON_COMBAT))
    {
        return false;
    }

    if (bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL) != nullptr || bot->IsInFlight() || IsHealingFromHere())
    {
        return false;
    }

    // From cmangos: it is on its way to an NPC near its player, stands there, or does its own work there.
    if (botAI->rpgInfo.GetStatus() != RPG_IDLE && NewRpgHelpers::CanVisitNearLeader(botAI))
    {
        return false;
    }

    Formation* formation = AI_VALUE(Formation*, "formation");
    if (!formation)
    {
        return false;
    }

    std::string const target = formation->GetTargetName();

    Unit* fTarget = nullptr;
    if (!target.empty())
    {
        fTarget = AI_VALUE(Unit*, target);
    }
    else if (botAI->GetMaster())
    {
        fTarget = botAI->GetFollowTarget();
    }
    else
    {
        fTarget = AI_VALUE(Unit*, "group leader");
    }

    if (fTarget)
    {
        if (fTarget->HasUnitState(UNIT_STATE_IN_FLIGHT))
        {
            return false;
        }

        if (!CanDeadFollow(fTarget))
        {
            return false;
        }

        if (fTarget->GetGUID() == bot->GetGUID())
        {
            return false;
        }
    }

    Player* master = botAI->GetMaster();
    if (master && IsLift(bot->GetTransport()) && bot->GetTransport() == master->GetTransport())
    {
        return IsBehindOnLift(master);
    }

    // The distance below does not count the height, so a bot under the platform of its player would stay there.
    if (botAI->GetFollowTarget() == master && (IsOnOtherTransport(master) || IsFarFromPlayer()))
    {
        return true;
    }

    // The bot fishes next to its player, not at its place in the formation.
    if (AI_VALUE(WorldPosition, "fish spot"))
    {
        return false;
    }

    float distance = 0.f;
    if (!target.empty())
    {
        distance = AI_VALUE2(float, "distance", target);
    }
    else
    {
        WorldLocation loc = formation->GetLocation();
        if (Formation::IsNullLocation(loc) || bot->GetMapId() != loc.GetMapId())
        {
            return false;
        }

        distance = bot->GetDistance(loc.GetPositionX(), loc.GetPositionY(), loc.GetPositionZ());
    }

    return ServerFacade::instance().IsDistanceGreaterThan(distance, formation->GetMaxDistance());
}

bool StopFollowAction::Execute(Event /*event*/)
{
    bot->GetMotionMaster()->Clear();
    bot->StopMoving();
    return true;
}

bool StopFollowAction::isUseful()
{
    return bot->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE;
}

bool FollowAction::CanDeadFollow(Unit* target)
{
    // In battleground, wait for spirit healer
    if (bot->InBattleground() && !bot->IsAlive())
    {
        return false;
    }

    // Move to corpse when dead and player is alive or not a ghost.
    if (!bot->IsAlive() && (target->IsAlive() || !target->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_GHOST)))
    {
        return false;
    }

    return true;
}
