/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGINFO_H
#define PLAYERBOTS_NEWRPGINFO_H

#include <deque>
#include <unordered_set>

#include "Common.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "QuestDef.h"
#include "Strategy.h"
#include "Timer.h"
#include "TravelMgr.h"
#include "TravelNode.h"

#include <array>
#include <string>
#include <unordered_map>

using NewRpgStatusTransitionProb = std::vector<std::vector<int>>;

// How long a bot leaves a quest alone, in seconds. A missing path is often the fault of the place where
// the bot stands, so that block is short (the cooldown of a cmangos travel target).
constexpr uint32 QUEST_BLOCK_NO_PATH = MINUTE;
constexpr uint32 QUEST_BLOCK_NO_PROGRESS = HOUR;
// A quest that is blocked again this soon after its last block stays blocked for a longer time.
constexpr uint32 QUEST_BLOCK_AGAIN_WITHIN = 5 * MINUTE;
constexpr uint32 QUEST_BLOCK_AGAIN = 15 * MINUTE;

// The same for a quest giver that a bot travels to: there is no path to it, or the bot was there and could not take the
// quest.
constexpr uint32 QUEST_GIVER_BLOCK_NO_PATH = 10 * MINUTE;
constexpr uint32 QUEST_GIVER_BLOCK_VISITED = HOUR;

struct NewRpgInfo
{
    NewRpgInfo() : data(Idle{}) {}
    ~NewRpgInfo() = default;

    // RPG_GO_GRIND
    struct GoGrind
    {
        WorldPosition pos{};
    };
    // RPG_GO_CAMP
    struct GoCamp
    {
        WorldPosition pos{};
        bool toQuestGiver{false};
    };
    // RPG_WANDER_NPC
    struct WanderNpc
    {
        ObjectGuid npcOrGo{};
        uint32 lastReach{0};
        // Approaches to npcOrGo in a row that found no point on the navmesh next to it.
        uint32 moveFails{0};
        // The bot travelled to this place (GO_CAMP), so the wander is what it came for.
        bool afterTrip{false};
        // It came for the quests of the quest giver at this place.
        WorldPosition giverPos{};
        // Where the bot was already (the ignored rpg targets of cmangos).
        GuidSet visited;
    };
    // RPG_WANDER_RANDOM
    struct WanderRandom
    {
        WanderRandom() = default;
    };
    // RPG_DO_QUEST
    struct DoQuest
    {
        Quest const* quest{nullptr};
        uint32 questId{0};
        int32 objectiveIdx{0};
        WorldPosition pos{};
        // The height of pos is the top surface (a roof, a tree top), not the height of a spawn. Only then
        // can the bot arrive under it in 2D when the navmesh has no path to that height.
        bool posFromSurface{false};
        uint32 lastReachPOI{0};
        // committed target per objective type. stops zig-zagging in
        // dense spawn clusters when "nearest" would flip each tick.
        ObjectGuid pursuedLootGO{};      // GOs we loot (lilies, eggs)
        ObjectGuid pursuedUseGO{};       // GOs we click or focus on
        ObjectGuid pursuedUseTarget{};   // creature we apply an item to
        // Markers in a row where the bot found nothing to do, and the progress of the quest at the last one.
        uint32 emptyMarkers{0};
        uint32 lastProgress{0};
    };
    // RPG_TRAVEL_FLIGHT
    struct TravelFlight
    {
        uint32 flightMasterEntry{0};
        WorldPosition flightMasterPos{};
        std::vector<uint32> path;
        bool inFlight{false};
    };
    // RPG_REST
    struct Rest
    {
        Rest() = default;
    };
    // RPG_OUTDOOR_PVP
    struct OutdoorPvP
    {
        ObjectGuid::LowType capturePointSpawnId{0};
    };
    // RPG_DO_GATHER
    struct DoGather
    {
        ObjectGuid::LowType nodeSpawnId{0};
        WorldPosition nodePos{};
        std::unordered_set<ObjectGuid::LowType> visited;
        uint32 lastReach{0};
        uint32 lastPassiveCheck{0};
        ObjectGuid::LowType lastSwitchedFrom{0};
    };
    // RPG_GO_CITY
    struct CityStop
    {
        // Where the bot stands, and the NPC or mailbox in front of it.
        WorldPosition pos;
        WorldPosition place;
    };
    struct GoCity
    {
        // The next one is the last of the list.
        std::vector<CityStop> stops;
        uint32 lastReach{0};
        uint32 stay{0};
        uint32 nextEmote{0};
    };
    struct Idle
    {
    };

    uint32 startT{0};  // start timestamp of the current status

    uint32 lastCityVisit{0};

    // Hash of the quest log at the last log-pressure scan.
    uint64 pressureLogKey{0};

    // A new status starts without the move state of the previous one.
    void ClearTravel()
    {
        moveFarPos = WorldPosition();
        moveFarRetry = 0;
        travelLimit = 0;
        travelExtensions = 0;
        moveObjectPos = WorldPosition();
    }

    // MOVE_FAR
    // The destination of the last MoveFarTo, to tell a new destination from a move in progress.
    WorldPosition moveFarPos;
    // The retry counter of the cmangos travel target: +2 for a move that found no path, -1 for a move
    // that started. Above MOVE_FAR_MAX_RETRY the status ends, so a destination the navmesh cannot
    // reach does not hold the bot forever.
    uint32 moveFarRetry{0};
    // The expiry of the cmangos travel target: a trip that takes longer than this ends the status, so the
    // bot chooses again. 0 = no trip, or the bot arrived.
    uint32 travelStart{0};
    uint32 travelLimit{0};
    float travelDistance{0.0f};
    // The fights since the start of the trip or its last extension.
    uint32 travelFights{0};
    // How many times the trip to moveFarPos got a new time limit (extendRetryCount of the cmangos travel target).
    uint32 travelExtensions{0};
    static constexpr uint32 MAX_TRAVEL_EXTENSIONS = 5;
    void StartTravel(uint32 limit, float distance)
    {
        travelStart = getMSTime();
        travelLimit = limit;
        travelDistance = distance;
        travelFights = 0;
    }
    // Returns the time of the trip in ms.
    uint32 EndTravel()
    {
        uint32 const travelTime = travelLimit ? GetMSTimeDiffToNow(travelStart) : 0;
        travelLimit = 0;
        return travelTime;
    }
    bool IsTraveling() const { return travelLimit != 0; }
    bool IsTravelExpired() const { return travelLimit && GetMSTimeDiffToNow(travelStart) > travelLimit; }
    // The destination of the last move that does not count for the retry limit (the approach to a
    // quest giver, quest object or mob). It has its own give-up rules.
    WorldPosition moveObjectPos;
    // The last step of the movement code (EmitDebugMove), for the log line of a trip that ends. String literals.
    char const* lastMoveStep = "none";
    // Why the bot did not fly on its own mount at the last move. String literal.
    char const* lastFlight = "no flying mount";
    // The landing place for the destination of a flight. A flight goes on in parts, and the way on the ground that gave
    // the landing place is not there any more after the first part.
    WorldPosition flightGoal;
    WorldPosition flightLanding;
    // 1 or -1: on which side the flight goes around a no-fly zone, until it lands. 0: straight.
    float flightSide{0.0f};
    // Trips in a row that found no path, where the first one began, and when.
    uint32 noPathTrips{0};
    WorldPosition noPathFrom;
    uint32 noPathSince{0};
    // The step at which the last move to the destination of the trip failed.
    char const* lastFailedStep = "none";
    char const* lastFailedResult = "";
    char const* lastFailedFlight = "";
    char const* lastMoveResult = "";
    uint32 lastMoveTime = 0;
    // The time of the last mount for a trip (MoveFarTo).
    uint32 mountTry{0};
    static constexpr uint32 MOVE_FAR_MAX_RETRY = 10;
    // The approach point of an object moves a little between calls. A destination nearer than this to
    // the last one is the same destination, so the retry counter continues.
    static constexpr float MOVE_FAR_SAME_DEST_RANGE = 10.0f;
    // END MOVE_FAR

    // QUEST GIVER
    ObjectGuid questGiver;  // giver the bot is walking to or talking with
    uint32 questGiverSince{0};
    uint32 questGiverLastTry{0};
    GuidSet ignoredQuestGivers;  // skipped until the next IDLE
    // END QUEST GIVER

    // QUEST ITEM
    uint32 questItemSearch{0};  // the last time the bot looked for a target
    uint32 questVendorSearch{0};  // and for a vendor of a quest item
    uint32 questSpellSearch{0};  // and for a creature that needs a spell
    uint32 questTalkSearch{0};  // and for a creature to talk to
    uint32 questClickSearch{0};  // and for a creature to click
    // Where the bot used a quest item or a quest object: the time, and how long it leaves the target alone (the "quest
    // item used targets" of cmangos). So a use without effect does not repeat on every tick.
    std::unordered_map<ObjectGuid, std::pair<uint32, uint32>> usedQuestTargets;
    static constexpr uint32 USED_QUEST_TARGET_WAIT = 20 * IN_MILLISECONDS;
    void SetQuestTargetUsed(ObjectGuid target, uint32 wait = USED_QUEST_TARGET_WAIT)
    {
        std::erase_if(usedQuestTargets,
                      [](auto const& used) { return GetMSTimeDiffToNow(used.second.first) >= used.second.second; });
        usedQuestTargets[target] = {getMSTime(), wait};
    }
    bool IsQuestTargetUsed(ObjectGuid target) const
    {
        auto const used = usedQuestTargets.find(target);
        return used != usedQuestTargets.end() && GetMSTimeDiffToNow(used->second.first) < used->second.second;
    }
    // How often the bot talked to or clicked on a creature. Some quests name a creature only as a counter, and a talk to it
    // never counts: after a few tries the bot leaves it alone for longer.
    std::unordered_map<ObjectGuid, uint32> questTalks;
    static constexpr uint32 QUEST_TALK_TRIES = 3;
    static constexpr uint32 QUEST_TALK_TARGET_WAIT = 15 * IN_MILLISECONDS;
    static constexpr uint32 QUEST_TALK_USELESS_WAIT = 30 * MINUTE * IN_MILLISECONDS;
    void SetQuestTalkDone(ObjectGuid target)
    {
        SetQuestTargetUsed(target, ++questTalks[target] % QUEST_TALK_TRIES ? QUEST_TALK_TARGET_WAIT : QUEST_TALK_USELESS_WAIT);
    }
    // The quest object that the bot stands at and waits for the loot of, since when, and the last time it did.
    ObjectGuid questLootObject;
    uint32 questLootSince{0};
    uint32 questLootLast{0};
    // END QUEST ITEM

    // For the log line of a bot that stands still: the last decision at a quest place, and why the bot did not start
    // its last fight. String literals.
    char const* questStep{"none"};
    char const* attackFailure{"none"};

    using RpgData = std::variant<
        Idle,
        GoGrind,
        GoCamp,
        WanderNpc,
        WanderRandom,
        DoQuest,
        Rest,
        TravelFlight,
        OutdoorPvP,
        DoGather,
        GoCity
    >;
    RpgData data;

    NewRpgStatus GetStatus();
    static NewRpgStatus StatusFromString(std::string const& name);
    // Whether the bot has nothing to do, as a cmangos bot without a travel target. Only then can the random
    // teleport or the randomize take it away from its place.
    bool HasNothingToDo();
    bool HasStatusPersisted(uint32 maxDuration) { return GetMSTimeDiffToNow(startT) > maxDuration; }
    void ChangeToGoGrind(WorldPosition pos);
    void ChangeToGoCamp(WorldPosition pos, bool toQuestGiver = false);
    void ChangeToWanderNpc(bool afterTrip = false, WorldPosition giverPos = WorldPosition());
    void ChangeToWanderRandom();
    void ChangeToDoQuest(uint32 questId, Quest const* quest);
    void ChangeToTravelFlight(uint32 flightMasterEntry, WorldPosition flightMasterPos, std::vector<uint32> path);
    void ChangeToOutdoorPvp(ObjectGuid::LowType capturePointSpawnId = 0);
    void ChangeToDoGather();
    void ChangeToGoCity(std::vector<CityStop> stops);
    void ChangeToRest();
    void ChangeToIdle();
    void Reset();
    std::string ToString();
};

enum class QuestDropReason : uint8
{
    Trivial,
    NotWorth,
    NotCapable,
    Failed,
    LogFull,
    Count
};

enum class QuestAbandonReason : uint8
{
    NoProgress,
    CannotTurnIn,
    Count
};

inline char const* QuestDropReasonName(QuestDropReason reason)
{
    switch (reason)
    {
        case QuestDropReason::Trivial:
            return "trivial";
        case QuestDropReason::NotWorth:
            return "not_worth";
        case QuestDropReason::NotCapable:
            return "not_capable";
        case QuestDropReason::Failed:
            return "failed";
        case QuestDropReason::LogFull:
            return "log_full";
        default:
            return "unknown";
    }
}

inline char const* QuestAbandonReasonName(QuestAbandonReason reason)
{
    switch (reason)
    {
        case QuestAbandonReason::NoProgress:
            return "no_progress";
        case QuestAbandonReason::CannotTurnIn:
            return "cannot_turn_in";
        default:
            return "unknown";
    }
}

struct QuestCounters
{
    uint32 accepted{0};
    uint32 completed{0};
    uint32 rewarded{0};
    std::array<uint32, static_cast<size_t>(QuestDropReason::Count)> dropped{};
    std::array<uint32, static_cast<size_t>(QuestAbandonReason::Count)> abandoned{};
};

struct NewRpgStatistic
{
    uint32 questAccepted{0};
    uint32 questCompleted{0};
    uint32 questAbandoned{0};
    uint32 questRewarded{0};
    uint32 questDropped{0};
    // Filled only while CollectDetailedQuestStats is enabled.
    std::unordered_map<uint32, QuestCounters> byQuest;

    NewRpgStatistic& operator+=(NewRpgStatistic const& other)
    {
        questAccepted += other.questAccepted;
        questCompleted += other.questCompleted;
        questAbandoned += other.questAbandoned;
        questRewarded += other.questRewarded;
        questDropped += other.questDropped;

        for (auto const& [questId, counters] : other.byQuest)
        {
            QuestCounters& target = byQuest[questId];
            target.accepted += counters.accepted;
            target.completed += counters.completed;
            target.rewarded += counters.rewarded;
            for (size_t i = 0; i < target.dropped.size(); ++i)
                target.dropped[i] += counters.dropped[i];
            for (size_t i = 0; i < target.abandoned.size(); ++i)
                target.abandoned[i] += counters.abandoned[i];
        }
        return *this;
    }
};

#endif
