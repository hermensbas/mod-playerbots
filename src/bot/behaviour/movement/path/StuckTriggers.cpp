/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 *
 * Ported from cmangos-playerbots.
 */

#include "StuckTriggers.h"
#include "CellImpl.h"
#include "DetourNavMesh.h"
#include "GridDefines.h"
#include "LastMovementValue.h"
#include "Map.h"
#include "MapCollisionData.h"
#include "PathGenerator.h"
#include "Playerbots.h"
#include <ctime>

namespace
{
constexpr uint32 MOVE_STUCK_TIME = 5 * MINUTE;
constexpr uint32 MOVE_STUCK_DISTANCE_TIME = 10 * MINUTE;
constexpr uint32 MOVE_LONG_STUCK_TIME = 10 * MINUTE;
constexpr uint32 MOVE_LONG_STUCK_DISTANCE_TIME = 15 * MINUTE;
constexpr uint32 COMBAT_STUCK_TIME = 5 * MINUTE;
constexpr uint32 COMBAT_LONG_STUCK_TIME = 15 * MINUTE;
constexpr uint32 STUCK_DISTANCE = 50;

// The bot must also be without progress for this long.
constexpr uint32 MOVE_STUCK_PROGRESS_TIME = 10 * MINUTE;
constexpr uint32 MOVE_LONG_STUCK_PROGRESS_TIME = 15 * MINUTE;

// A fight in which somebody loses health is not stuck.
constexpr uint32 COMBAT_STUCK_HEALTH_AGE = MINUTE;

// Nobody loses health and the bot does not move for this long: a standoff.
constexpr uint32 STANDOFF_TIME = 30;

// One movement action without getting anywhere for this long: a loop.
constexpr uint32 MOVEMENT_LOOP_TIME = 30;

// The same trigger frees a bot only once in this time.
constexpr time_t STUCK_REARM_TIME = 5 * MINUTE;

/// A player decides where the bot goes, so the bot does not free itself.
bool HasPlayerLeader(PlayerbotAI* botAI)
{
    return botAI->HasGameClientMaster() || IsRealPlayer(botAI->GetGroupLeader());
}

/// In a battleground a long fight is normal, and a player in a vehicle there stays in combat. A bot that has just
/// chosen a target has the combat state already, but is not in combat yet.
bool CanBeCombatStuck(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    return botAI->GetState() == BOT_STATE_COMBAT && bot->IsInCombat() && !bot->InBattleground() &&
           !HasPlayerLeader(botAI) && botAI->AllowActivity(ALL_ACTIVITY);
}

/// Has nobody lost health for a while, in a fight that lasts longer than this?
bool IsCombatStuckFor(AiObjectContext* context, uint32 seconds)
{
    return AI_VALUE(uint32, "combat health age") >= COMBAT_STUCK_HEALTH_AGE &&
           AI_VALUE2(uint32, "time since last change", "combat::self target") > seconds;
}

/// Whether the bot is outside of the world, or at a place without a navmesh tile.
bool IsOutsideNavMesh(Player* bot)
{
    GridCoord const grid = WorldPosition(bot).getGridCoord();
    if (grid.x_coord >= MAX_NUMBER_OF_GRIDS || grid.y_coord >= MAX_NUMBER_OF_GRIDS)
    {
        return true;
    }

    dtNavMesh const* navMesh = bot->GetMap()->GetMapCollisionData().GetMMapData().GetNavMesh();
    if (!navMesh)
    {
        return false;
    }

    float const point[VERTEX_SIZE] = {bot->GetPositionY(), bot->GetPositionZ(), bot->GetPositionX()};
    int tileX = -1;
    int tileY = -1;
    navMesh->calcTileLoc(point, &tileX, &tileY);
    return tileX < 0 || tileY < 0 || !navMesh->getTileAt(tileX, tileY, 0);
}

/// A bot on a small island takes small steps, so its position changes. This finds it.
bool MovedLessThanStuckDistance(AiObjectContext* context, uint32 seconds)
{
    uint32 const distance = AI_VALUE2(uint32, "distance moved since", std::to_string(seconds));
    return distance > 0 && distance < STUCK_DISTANCE;
}
}  // namespace

bool StuckRearmTrigger::IsActive()
{
    return !botAI->WasFreedWithin(getName(), STUCK_REARM_TIME) && IsStuck();
}

bool MoveStuckTrigger::IsStuck()
{
    if (HasPlayerLeader(botAI) || !botAI->AllowActivity(ALL_ACTIVITY))
    {
        return false;
    }

    if (AI_VALUE2(uint32, "time since last change", "progress") < MOVE_STUCK_PROGRESS_TIME)
    {
        return false;
    }

    // The wait at a dock has its own time limit.
    if (AI_VALUE(LastMovement&, "last movement").IsWaitingForTransport())
    {
        return false;
    }

    return AI_VALUE2(uint32, "time since last change", "current position") > MOVE_STUCK_TIME ||
           MovedLessThanStuckDistance(context, MOVE_STUCK_DISTANCE_TIME);
}

bool MoveLongStuckTrigger::IsStuck()
{
    if (HasPlayerLeader(botAI) || !botAI->AllowActivity(ALL_ACTIVITY))
    {
        return false;
    }

    // A taxi flies over places without a navmesh.
    if (bot->IsInFlight())
    {
        return false;
    }

    // So does a bot on its own mount, for example over the void of Outland, and a ship or a zeppelin on the open sea.
    // There it can only be stuck by time.
    if (!botAI->IsAirborne() && !bot->GetTransport() && IsOutsideNavMesh(bot))
    {
        return true;
    }

    if (AI_VALUE2(uint32, "time since last change", "progress") < MOVE_LONG_STUCK_PROGRESS_TIME)
    {
        return false;
    }

    return AI_VALUE2(uint32, "time since last change", "current position") > MOVE_LONG_STUCK_TIME ||
           MovedLessThanStuckDistance(context, MOVE_LONG_STUCK_DISTANCE_TIME);
}

bool CombatStuckTrigger::IsStuck()
{
    return CanBeCombatStuck(botAI) && IsCombatStuckFor(context, COMBAT_STUCK_TIME);
}

bool CombatLongStuckTrigger::IsStuck()
{
    return CanBeCombatStuck(botAI) && IsCombatStuckFor(context, COMBAT_LONG_STUCK_TIME);
}

bool CombatStandoffTrigger::IsActive()
{
    // Without attackers the health age is one hour: the bot is still on its way to its target.
    if (!CanBeCombatStuck(botAI) || bot->isMoving() || AI_VALUE(GuidVector, "attackers").empty())
    {
        _standsSince = 0;
        return false;
    }

    time_t const now = std::time(nullptr);
    if (!_standsSince)
    {
        _standsSince = now;
    }

    return now - _standsSince >= STANDOFF_TIME && AI_VALUE(uint32, "combat health age") >= STANDOFF_TIME;
}

bool LeaderIsAfkTrigger::IsActive()
{
    if (!bot->GetGroup() || botAI->HasGameClientMaster())
    {
        return false;
    }

    Player* leader = botAI->GetGroupLeader();
    return leader && leader->isAFK();
}

bool MovementLoopStuckTrigger::IsActive()
{
    return AI_VALUE(uint32, "movement loop age") >= MOVEMENT_LOOP_TIME && !HasPlayerLeader(botAI) &&
           (bot->IsInCombat() || !botAI->rpgInfo.IsAtPlace()) && botAI->AllowActivity(ALL_ACTIVITY);
}
