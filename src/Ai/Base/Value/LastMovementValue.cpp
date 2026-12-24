/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "LastMovementValue.h"
#include "Timer.h"

LastMovement::LastMovement() { clear(); }

LastMovement::LastMovement(LastMovement& other)
    : taxiNodes(other.taxiNodes),
      taxiMaster(other.taxiMaster),
      lastFollow(other.lastFollow),
      lastAreaTrigger(other.lastAreaTrigger),
      lastFlee(other.lastFlee),
      lastFleeTo(other.lastFleeTo),
      lastMoveToX(other.lastMoveToX),
      lastMoveToY(other.lastMoveToY),
      lastMoveToZ(other.lastMoveToZ),
      lastMoveToOri(other.lastMoveToOri)
{
    lastMoveShort = other.lastMoveShort;
    nextTeleport = other.nextTeleport;
    lastPath = other.lastPath;
    priority = other.priority;
    transportWaitEntry = other.transportWaitEntry;
    transportWaitSince = other.transportWaitSince;
}

void LastMovement::clear()
{
    lastMoveShort = WorldPosition();
    lastPath.clear();
    lastMoveToMapId = 0;
    lastMoveToX = 0;
    lastMoveToY = 0;
    lastMoveToZ = 0;
    lastMoveToOri = 0;
    lastFollow = nullptr;
    lastAreaTrigger = 0;
    lastFlee = 0;
    lastFleeTo = WorldPosition();
    nextTeleport = 0;
    msTime = 0;
    lastdelayTime = 0;
    priority = MovementPriority::MOVEMENT_NORMAL;
    transportWaitEntry = 0;
    transportWaitSince = 0;
}

void LastMovement::Set(Unit* follow)
{
    Set(0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    setShort(WorldPosition());
    setPath(TravelPath());
    lastFollow = follow;
}

void LastMovement::Set(uint32 mapId, float x, float y, float z, float ori, float delayTime, MovementPriority pri)
{
    // A point move replaces the travel route. Without this MoveTo2 reuses the old route after combat,
    // loot or follow movement and walks back to rejoin it (cmangos overwrites the path on every move).
    lastPath.clear();
    lastMoveToMapId = mapId;
    lastMoveToX = x;
    lastMoveToY = y;
    lastMoveToZ = z;
    lastMoveToOri = ori;
    lastFollow = nullptr;
    lastMoveShort = WorldPosition(mapId, x, y, z, ori);
    msTime = getMSTime();
    lastdelayTime = delayTime;
    priority = pri;
}

void LastMovement::setShort(WorldPosition point)
{
    lastMoveShort = point;
    lastFollow = nullptr;
}

void LastMovement::setPath(TravelPath path) { lastPath = path; }

bool LastMovement::IsWaitingForTransport() const
{
    return transportWaitEntry && GetMSTimeDiffToNow(transportWaitSince) <= TRANSPORT_MAX_WAIT_MS;
}
