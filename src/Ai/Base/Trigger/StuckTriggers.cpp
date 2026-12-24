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
#include "Map.h"
#include "MapCollisionData.h"
#include "PathGenerator.h"
#include "Playerbots.h"

namespace
{
constexpr uint32 MOVE_STUCK_TIME = 5 * MINUTE;
constexpr uint32 MOVE_STUCK_DISTANCE_TIME = 10 * MINUTE;
constexpr uint32 MOVE_LONG_STUCK_TIME = 10 * MINUTE;
constexpr uint32 MOVE_LONG_STUCK_DISTANCE_TIME = 15 * MINUTE;
constexpr uint32 COMBAT_STUCK_TIME = 5 * MINUTE;
constexpr uint32 COMBAT_LONG_STUCK_TIME = 15 * MINUTE;
constexpr uint32 STUCK_DISTANCE = 50;

// A player decides where the bot goes, so the bot does not free itself.
bool HasPlayerLeader(PlayerbotAI* botAI)
{
    return botAI->HasGameClientMaster() || IsRealPlayer(botAI->GetGroupLeader());
}

// In a battleground a long fight is normal, and a player in a vehicle there stays in combat.
bool CanBeCombatStuck(PlayerbotAI* botAI)
{
    return botAI->GetState() == BOT_STATE_COMBAT && !botAI->GetBot()->InBattleground() && !HasPlayerLeader(botAI) &&
           botAI->AllowActivity(ALL_ACTIVITY);
}

// Whether the bot is outside of the world, or at a place without a navmesh tile.
bool IsOutsideNavMesh(Player* bot)
{
    GridCoord const grid = WorldPosition(bot).getGridCoord();
    if (grid.x_coord >= MAX_NUMBER_OF_GRIDS || grid.y_coord >= MAX_NUMBER_OF_GRIDS)
        return true;

    dtNavMesh const* navMesh = bot->GetMap()->GetMapCollisionData().GetMMapData().GetNavMesh();
    if (!navMesh)
        return false;

    float const point[VERTEX_SIZE] = {bot->GetPositionY(), bot->GetPositionZ(), bot->GetPositionX()};
    int tileX = -1;
    int tileY = -1;
    navMesh->calcTileLoc(point, &tileX, &tileY);
    return tileX < 0 || tileY < 0 || !navMesh->getTileAt(tileX, tileY, 0);
}

// As in cmangos this has almost no effect: the position log holds the last 30 looks at the position, and
// that is not enough to go back this long.
bool MovedLessThanStuckDistance(AiObjectContext* context, uint32 seconds)
{
    uint32 const distance = AI_VALUE2(uint32, "distance moved since", std::to_string(seconds));
    return distance > 0 && distance < STUCK_DISTANCE;
}
}  // namespace

bool MoveStuckTrigger::IsActive()
{
    if (HasPlayerLeader(botAI) || !botAI->AllowActivity(ALL_ACTIVITY))
        return false;

    return AI_VALUE2(uint32, "time since last change", "current position") > MOVE_STUCK_TIME ||
           MovedLessThanStuckDistance(context, MOVE_STUCK_DISTANCE_TIME);
}

bool MoveLongStuckTrigger::IsActive()
{
    if (HasPlayerLeader(botAI) || !botAI->AllowActivity(ALL_ACTIVITY))
        return false;

    // A taxi flies over places without a navmesh.
    if (bot->IsInFlight())
        return false;

    if (IsOutsideNavMesh(bot))
        return true;

    if (AI_VALUE2(uint32, "time since last change", "current position") > MOVE_LONG_STUCK_TIME)
        return true;

    return AI_VALUE2(uint32, "time since last change", "experience") >= MOVE_LONG_STUCK_DISTANCE_TIME &&
           MovedLessThanStuckDistance(context, MOVE_LONG_STUCK_DISTANCE_TIME);
}

bool CombatStuckTrigger::IsActive()
{
    if (!CanBeCombatStuck(botAI))
        return false;

    return AI_VALUE2(uint32, "time since last change", "combat::self target") > COMBAT_STUCK_TIME;
}

bool CombatLongStuckTrigger::IsActive()
{
    if (!CanBeCombatStuck(botAI))
        return false;

    return AI_VALUE2(uint32, "time since last change", "combat::self target") > COMBAT_LONG_STUCK_TIME;
}
