/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LASTMOVEMENTVALUE_H
#define PLAYERBOTS_LASTMOVEMENTVALUE_H

#include "JumpArc.h"
#include "ObjectGuid.h"
#include "TravelNode.h"
#include "Value.h"

class PlayerbotAI;
class Unit;

// High priority movement can override the previous low priority one
enum class MovementPriority
{
    MOVEMENT_IDLE,
    MOVEMENT_WANDER,
    MOVEMENT_NORMAL,
    MOVEMENT_COMBAT,
    MOVEMENT_FORCED
};

// A bot waits at the dock for its ship or zeppelin up to this time. A transport that does not come to
// the stop position stored in the travel nodes must not hold the bot at the dock without end.
constexpr uint32 TRANSPORT_MAX_WAIT_MS = 10 * MINUTE * IN_MILLISECONDS;

/// The last way of the bot: where to, for how long, and how important it was.
class LastMovement
{
public:
    /// Nothing yet.
    LastMovement();
    /// A copy.
    LastMovement(LastMovement& other);

    /// A copy.
    LastMovement& operator=(LastMovement const& other)
    {
        taxiNodes = other.taxiNodes;
        taxiMaster = other.taxiMaster;
        lastFollow = other.lastFollow;
        lastAreaTrigger = other.lastAreaTrigger;
        lastMoveShort = other.lastMoveShort;
        lastPath = other.lastPath;
        isLastPathWhole = other.isLastPathWhole;
        tripPath = other.tripPath;
        nextTeleport = other.nextTeleport;
        priority = other.priority;
        castTarget = other.castTarget;
        transportWaitEntry = other.transportWaitEntry;
        transportWaitSince = other.transportWaitSince;
        return *this;
    };

    /// Forgets everything.
    void clear();

    /// The bot follows this one.
    void Set(Unit* follow);
    /// The bot goes to this place. `delayTime`: how long it takes, in milliseconds.
    void Set(uint32 mapId, float x, float y, float z, float ori, float delayTime,
             MovementPriority priority = MovementPriority::MOVEMENT_NORMAL);

    /// The bot goes to this place next, and follows nobody.
    void setShort(WorldPosition point);
    /// `isWhole`: it leads to the goal. KeepTrip does not keep a way that ends somewhere else.
    void setPath(TravelPath path, bool isWhole = false);

    /// A fight, a corpse or a quest giver interrupts a trip. The rest of its way is worth to keep: a new search takes
    /// up to 40 parts, and most of them are the same. Not when little of the way is left at `place`, where the bot is
    /// or goes now: then it has arrived, and an older trip can go on.
    void KeepTrip(WorldPosition const& place);
    /// Whether the kept way leads to `goal`.
    bool IsTripTo(WorldPosition const& goal, float maxDistance);

    /// Whether the bot waits at a dock for its transport. After the time limit it goes across without it.
    bool IsWaitingForTransport() const;

    /// A jump down that the bot has chosen (MovementAction::JumpDown). It goes to the edge first.
    struct JumpPlan
    {
        WorldPosition edge;
        JumpArc arc;
        WorldPosition goal;
        uint32 time = 0;
        // The last goal that no jump leads to, and when the bot found that out.
        WorldPosition noneFor;
        uint32 noneTime = 0;
    };
    JumpPlan jump;

    /// Whether the bot is in the air of a JumpArc (PlayerbotAI::IsJumping in cmangos).
    bool IsJumping(Unit const* bot) const;
    uint32 jumpSpline = 0;
    bool isKnocked = false;

    std::vector<uint32> taxiNodes;
    ObjectGuid taxiMaster;
    Unit* lastFollow;
    uint32 lastAreaTrigger;
    time_t lastFlee;
    WorldPosition lastFleeTo;
    uint32 lastMoveToMapId;
    float lastMoveToX;
    float lastMoveToY;
    float lastMoveToZ;
    float lastMoveToOri;
    float lastdelayTime;
    WorldPosition lastMoveShort;
    uint32 msTime;
    MovementPriority priority;
    // Whom the bot walked to for a spell ("reach spell::frostbolt"). Another move ends that.
    ObjectGuid castTarget;
    TravelPath lastPath;
    bool isLastPathWhole = false;
    TravelPath tripPath;
    time_t nextTeleport;
    std::future<TravelPath> future;
    // The transport the bot waits for at a dock, and the time the wait started.
    uint32 transportWaitEntry = 0;
    uint32 transportWaitSince = 0;
};

/// Remembers the last way of the bot.
class LastMovementValue : public ManualSetValue<LastMovement&>
{
public:
    /// The value of a bot.
    LastMovementValue(PlayerbotAI* botAI) : ManualSetValue<LastMovement&>(botAI, data) {}

private:
    LastMovement data = LastMovement();
};

/// Since when the bot stands at one place.
class StayTimeValue : public ManualSetValue<time_t>
{
public:
    /// The value of a bot.
    StayTimeValue(PlayerbotAI* botAI) : ManualSetValue<time_t>(botAI, 0) {}
};

#endif
