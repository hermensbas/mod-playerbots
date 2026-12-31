/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "LastMovementValue.h"
#include "MoveSpline.h"
#include "Timer.h"
#include "Unit.h"
#include <utility>

LastMovement::LastMovement()
{
    clear();
}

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
    isLastPathWhole = other.isLastPathWhole;
    tripPath = other.tripPath;
    priority = other.priority;
    castTarget = other.castTarget;
    transportWaitEntry = other.transportWaitEntry;
    transportWaitSince = other.transportWaitSince;
}

void LastMovement::clear()
{
    lastMoveShort = WorldPosition();
    lastPath = TravelPath();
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
    castTarget.Clear();
    transportWaitEntry = 0;
    transportWaitSince = 0;
}

void LastMovement::Set(Unit* follow)
{
    lastPath = TravelPath();
    Set(0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    setShort(WorldPosition());
    setPath(TravelPath());
    lastFollow = follow;
}

void LastMovement::Set(uint32 mapId, float x, float y, float z, float ori, float delayTime, MovementPriority pri)
{
    // A point move replaces the travel route. Without this JourneyTo reuses the old route after combat,
    // loot or follow movement and walks back to rejoin it (cmangos overwrites the path on every move).
    KeepTrip(WorldPosition(mapId, x, y, z));
    lastPath = TravelPath();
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
    castTarget.Clear();
}

void LastMovement::setShort(WorldPosition point)
{
    lastMoveShort = point;
    lastFollow = nullptr;
}

// clear() and a copy keep the memory of the longest route that the bot ever had.
void LastMovement::setPath(TravelPath path, bool isWhole)
{
    lastPath = std::move(path);
    isLastPathWhole = isWhole;
}

void LastMovement::KeepTrip(WorldPosition const& place)
{
    constexpr float MIN_DISTANCE_LEFT = 50.0f;
    if (lastPath.empty() || !isLastPathWhole)
    {
        return;
    }

    // The end of a way into a mine can be right below the bot, with a long way left.
    WorldPosition const back = lastPath.getBack();
    if (back.GetMapId() != place.GetMapId() || back.GetExactDist(&place) > MIN_DISTANCE_LEFT ||
        lastPath.GetLengthLeft(place) > MIN_DISTANCE_LEFT)
    {
        tripPath = TravelPath(lastPath);
    }
}

bool LastMovement::IsTripTo(WorldPosition const& goal, float maxDistance)
{
    if (tripPath.empty())
    {
        return false;
    }

    WorldPosition const back = tripPath.getBack();
    return back.GetMapId() == goal.GetMapId() && back.GetExactDist(&goal) < maxDistance;
}

bool LastMovement::IsWaitingForTransport() const
{
    return transportWaitEntry && GetMSTimeDiffToNow(transportWaitSince) <= TRANSPORT_MAX_WAIT_MS;
}

bool LastMovement::IsJumping(Unit const* bot) const
{
    return bot->IsOnParabolicSpline() && bot->movespline->GetId() == jumpSpline;
}
