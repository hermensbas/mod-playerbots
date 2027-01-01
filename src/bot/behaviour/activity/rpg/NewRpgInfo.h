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

#include <algorithm>
#include <array>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>

struct GuildOrder;

using NewRpgStatusTransitionProb = std::vector<std::vector<int>>;

// How long a bot leaves a quest alone, in seconds. A missing path is often the fault of the place where
// the bot stands, so that block is short (the cooldown of a cmangos travel target).
constexpr uint32 QUEST_BLOCK_NO_PATH = MINUTE;
constexpr uint32 QUEST_BLOCK_NO_PROGRESS = HOUR;
// It was at a place of the quest, and nothing came of it: the next quest gets its turn. As in cmangos for a minute. Our
// bots take their easiest quest first and would come back all the time, so each time in a row it is twice as long.
constexpr uint32 QUEST_BLOCK_NOTHING_DONE = MINUTE;
constexpr uint32 QUEST_BLOCK_NOTHING_DONE_MAX = 10 * MINUTE;

// The same for a quest giver that a bot travels to: there is no path to it, or the bot was there and could not take the
// quest.
constexpr uint32 QUEST_GIVER_BLOCK_NO_PATH = 10 * MINUTE;
constexpr uint32 QUEST_GIVER_BLOCK_VISITED = HOUR;

/// What the bot does by itself now, and all it must remember for it.
struct NewRpgInfo
{
    /// A bot that does nothing yet.
    NewRpgInfo() : data(Idle{}) {}
    /// Nothing to clean up.
    ~NewRpgInfo() = default;

    /// RPG_GO_GRIND: goes to a place with creatures to fight.
    struct GoGrind
    {
        WorldPosition pos{};
    };
    /// RPG_GO_INN_OR_VILLAGE: goes to an inn, a village, or somebody there.
    struct GoInnOrVillage
    {
        WorldPosition pos{};
        bool toQuestGiver{false};
        // Or to a trainer or a mailbox.
        bool toVendor{false};
    };
    // What a bot does at a stop in a city or a village.
    enum class StopKind : uint8
    {
        Visit,
        // It only hangs around there: it sits down, waves or dances.
        Idle,
        // It makes something for its profession.
        Craft
    };
    /// RPG_DO_WANDER_NPC: visits the people in a town.
    struct DoWanderNpc
    {
        ObjectGuid npcOrGo{};
        uint32 lastReach{0};
        // Approaches to npcOrGo in a row that found no point on the navmesh next to it.
        uint32 moveFails{0};
        // The bot travelled to this place (GO_INN_OR_VILLAGE), so the wander is what it came for.
        bool afterTrip{false};
        // It came for the quests of the quest giver at this place.
        WorldPosition giverPos{};
        // It came for the vendor, the trainer or the mailbox at this place.
        WorldPosition vendorPos{};
        // It did not use that one yet. Everything else waits: crafting, quests, other visits.
        bool hasErrand{false};
        // It leaves its work only for `npcOrGo`, and goes on with it after that.
        bool isOneVisit{false};
        // Where the bot was already (the ignored rpg targets of cmangos).
        GuidSet visited;
        // At an inn (GO_INN_OR_VILLAGE): what it does now, for how long, and when it does the next emote.
        StopKind kind{StopKind::Visit};
        uint32 stay{0};
        uint32 nextEmote{0};
    };
    /// RPG_DO_GRIND_NEAR: also at the place of GO_GRIND, then `activity` is RPG_GO_GRIND.
    struct DoGrindNear
    {
        // Where the bot began.
        WorldPosition pos{};
        // How long it looks for the next creature. The time of a fight does not count.
        uint32 lastLook{0};
        uint32 lookTime{0};
    };
    /// RPG_DO_QUEST: does a quest, and hands it in.
    struct DoQuest
    {
        uint32 questId{0};
        /// Not kept: `.reload quest_template` deletes all quests and makes new ones.
        [[nodiscard]] Quest const* GetQuest() const { return sObjectMgr->GetQuestTemplate(questId); }
        int32 objectiveIdx{0};
        WorldPosition pos{};
        // The creature (entry) or gameobject (-entry) of that place, and whether the bot needs it alive.
        int32 entry{0};
        bool isPrey{false};
        // The spawn that the bot leaves for this one, or an empty position.
        WorldPosition from{};
        // How much of the quest was done when the bot went for it (NewRpgHelpers::GetQuestProgress).
        uint32 startProgress{0};
        uint32 lastReachPOI{0};
        // committed target per objective type. stops zig-zagging in
        // dense spawn clusters when "nearest" would flip each tick.
        ObjectGuid pursuedLootGO{};     // GOs we loot (lilies, eggs)
        ObjectGuid pursuedUseGO{};      // GOs we click or focus on
        ObjectGuid pursuedUseTarget{};  // creature we apply an item to
    };
    /// RPG_GO_TRAVEL_FLIGHT: flies to another zone.
    struct GoTravelFlight
    {
        uint32 flightMasterEntry{0};
        WorldPosition flightMasterPos{};
        std::vector<uint32> path;
        bool inFlight{false};
    };
    /// RPG_DO_REST: takes a break.
    struct DoRest
    {
        /// Begins empty.
        DoRest() = default;
    };
    /// RPG_GO_OUTDOOR_PVP: takes and guards the towers of a zone.
    struct GoOutdoorPvp
    {
        ObjectGuid::LowType capturePointSpawnId{0};
    };
    /// RPG_DO_GATHER: goes from herb to herb, or from ore to ore.
    struct DoGather
    {
        ObjectGuid::LowType nodeSpawnId{0};
        WorldPosition nodePos{};
        std::unordered_set<ObjectGuid::LowType> visited;
        uint32 lastReach{0};
        uint32 lastPassiveCheck{0};
        ObjectGuid::LowType lastSwitchedFrom{0};
        // Only these herbs and veins. Empty: any.
        std::unordered_set<uint32> entries;
        // The creatures that the bot hunts at `place`, for what their corpse gives.
        std::unordered_set<uint32> prey;
        // Where the bot goes first, or an empty position. `isThere`: it arrived.
        WorldPosition place{};
        bool isThere{false};
        // Until the guild has enough.
        bool isForGuild{false};
    };
    /// One place on a visit to a city, and what the bot does there.
    struct CityStop
    {
        // Where the bot stands, and the NPC or mailbox in front of it.
        WorldPosition pos;
        WorldPosition place;
        TravelMgr::CityPlaceType type{TravelMgr::CityPlaceType::Other};
        StopKind kind{StopKind::Visit};
    };
    /// RPG_GO_CITY: a visit to a city, with the places on it, and how long the bot stays there.
    struct GoCity
    {
        // The next one is the last of the list.
        std::vector<CityStop> stops;
        uint32 lastReach{0};
        uint32 stay{0};
        uint32 nextEmote{0};
        // How long the bot stays at a place on this visit. 0: not chosen yet.
        uint32 minStay{0};
        uint32 maxStay{0};
        // Players near it hear what it does here.
        bool hasSounds{false};
        // Something that the bot needs, not a visit for the time (NewRpgStatusUpdateAction::GoOnErrand).
        bool isErrand{false};
    };
    /// RPG_GO_FISH: goes to the water, and fishes.
    struct GoFish
    {
        // At the water, with the face to it.
        WorldPosition pos{};
        uint32 lastReach{0};
        uint32 lastCast{0};
    };
    /// RPG_GO_EXPLORE: finds areas that the bot has not seen yet.
    struct GoExplore
    {
        WorldPosition pos{};
        uint32 areaId{0};
        // How many areas it found on this trip.
        uint32 found{0};
        // All areas of the trip are within `range` of the place where it began. 0 = no limit.
        WorldPosition start{};
        float range{0.0f};
        uint32 lastReach{0};
    };
    /// RPG_GUILD_MEETING: goes to the meeting of its guild.
    struct GuildMeeting
    {
        WorldPosition pos{};
    };
    /// RPG_GUILD_ORDER: does what the leader of its guild ordered.
    struct DoGuildOrder
    {
        std::shared_ptr<GuildOrder const> order;
        WorldPosition pos{};
        // The creatures that the bot hunts there.
        std::unordered_set<uint32> prey;
        // The herbs and veins that it came for.
        std::unordered_set<uint32> nodes;
        uint32 lastReach{0};
    };
    /// The bot has nothing to do yet.
    struct Idle
    {
    };

    uint32 startT{0};  // start timestamp of the current status
    // The player gave this status (TellRpgStatusAction), so a bot that follows the player does it too
    bool isOrder{false};
    // Only these quests (OnlyQuestsAction), or empty for all. Not saved.
    std::set<uint32> onlyQuests;
    // The one of them that the bot goes to a quest giver for.
    uint32 questToFetch{0};
    /// The player calls the bot back.
    void EndOrder()
    {
        onlyQuests.clear();
        ChangeToIdle();
    }
    // The bot works for its guild now (NewRpgStatusUpdateAction::PutGuildFirst).
    bool worksForGuild{false};
    // It does its own work, but only near the player that it follows (NewRpgStatusUpdateAction::WorkNearPlayer).
    bool staysNearPlayer{false};
    // What the bot makes now without materials, and does not use itself. It is gone at once.
    uint32 itemForShow{0};
    // The only activity that the player allows (RpgOnlyAction), or RPG_STATUS_END for all. Not saved.
    NewRpgStatus only{RPG_STATUS_END};
    // What the lottery gave, and how long the bot stays with it. The time of its trips does not count.
    NewRpgStatus activity{RPG_STATUS_END};
    uint32 activityStart{0};
    uint32 activityTime{0};
    // The one that began last. It stays when the bot is done with it.
    NewRpgStatus lastActivity{RPG_STATUS_END};
    /// Begins an activity that takes this time, in milliseconds.
    void StartActivity(NewRpgStatus status, uint32 time)
    {
        activity = status;
        lastActivity = status;
        activityStart = getMSTime();
        activityTime = time;
    }

    // By its own choice. An errand to a city does not count.
    uint32 lastCityVisit{0};
    uint32 lastMeetingTrip{0};
    uint32 lastGuildOrder{0};
    uint32 lastReagentTrip{0};
    // A bot crafts for a short time, and then goes on with other things for a longer one.
    uint32 craftStart{0};
    static constexpr uint32 CRAFT_TIME = 45 * IN_MILLISECONDS;
    static constexpr uint32 MIN_CRAFT_PAUSE = 10 * MINUTE * IN_MILLISECONDS;
    /// Only after the pause: the last action of a session can come a moment after its end.
    void StartCrafting()
    {
        if (!craftStart || GetMSTimeDiffToNow(craftStart) > MIN_CRAFT_PAUSE)
        {
            craftStart = getMSTime();
        }
    }
    // When the bot last cleaned its quest log.
    uint32 questLogCheck{0};

    /// A new status starts without the move state of the previous one.
    void ClearTravel()
    {
        moveFarPos = WorldPosition();
        moveFarRetry = 0;
        travelLimit = 0;
        travelExtensions = 0;
        hadLastTry = false;
        isNextSpawn = false;
        moveFarSpot = WorldPosition();
        moveObjectPos = WorldPosition();
        ClearRoute();
    }

    // MOVE_FAR
    // The destination of the last MoveFarTo, to tell a new destination from a move in progress.
    WorldPosition moveFarPos;
    // The spot beside moveFarPos that the bot goes to, or an empty position.
    WorldPosition moveFarSpot;
    // The next trip goes to another spawn of the same creature or object, so it keeps the number of extensions.
    bool isNextSpawn{false};
    // The way of the trip to moveFarPos (NewRpgHelpers::ChooseRoute): over this town first, or with a flight also when
    // the bot can walk.
    WorldPosition routeTown;
    bool prefersFlight{false};
    /// Forgets the town on its way.
    void ClearRoute()
    {
        routeTown = WorldPosition();
        prefersFlight = false;
    }
    /// What is left of the trip in yards, over the town of its way.
    float GetTravelLeft(WorldPosition from);
    // The retry counter of the cmangos travel target: +2 for a move that found no path, -1 for a move
    // that started. Above MOVE_FAR_MAX_RETRY the status ends, so a destination the navmesh cannot
    // reach does not hold the bot forever. A move only counts as a success nearer to the destination than the
    // last failure, or far away from it: a bot can walk up and down below a place that it cannot reach.
    uint32 moveFarRetry{0};
    float moveFarFailDistance{0.0f};
    WorldPosition moveFarFailPos;
    // The last walk around a place (RoamNear), and how long the bot walks and then looks around.
    uint32 roamStart{0};
    uint32 roamTime{0};
    // The expiry of the cmangos travel target: a trip that takes longer than this ends the status, so the
    // bot chooses again. 0 = no trip, or the bot arrived.
    uint32 travelStart{0};
    uint32 travelLimit{0};
    float travelDistance{0.0f};
    // The bot was on the map of its goal when this time began. Without that, travelDistance is only a guess.
    bool travelIsOnMap{false};
    // The fights since the start of the trip or its last extension.
    uint32 travelFights{0};
    // The time limit counts the real way over the travel nodes, and not only the straight line (SetWay).
    bool knowsWay{false};
    // How many times the trip to moveFarPos got a new time limit (extendRetryCount of the cmangos travel target).
    uint32 travelExtensions{0};
    // The bot has used its largest search for the way to moveFarPos (NewRpgBaseAction::FindWayWithLastTry).
    bool hadLastTry{false};
    static constexpr uint32 MAX_TRAVEL_EXTENSIONS = 5;
    /// Begins a journey. `limit`: the longest time that it may take, in milliseconds.
    void StartTravel(uint32 limit, float distance, bool isOnMap)
    {
        travelStart = getMSTime();
        travelLimit = limit;
        travelDistance = distance;
        travelIsOnMap = isOnMap;
        travelFights = 0;
        knowsWay = false;
    }
    /// The bot found its way. `limit`: how long that way may take from here. It is never less than before.
    void SetWay(uint32 limit)
    {
        knowsWay = true;
        travelLimit = std::max(travelLimit, GetMSTimeDiffToNow(travelStart) + limit);
    }
    /// From now on the trip can take this long.
    void ExtendTravel(uint32 limit) { travelLimit = GetMSTimeDiffToNow(travelStart) + limit; }
    /// Returns the time of the trip in ms.
    uint32 EndTravel()
    {
        uint32 const travelTime = travelLimit ? GetMSTimeDiffToNow(travelStart) : 0;
        travelLimit = 0;
        activityStart += travelTime;
        return travelTime;
    }
    /// Moves the time limits of the status by the time that the bot was paused (BotActivity). Not those of a visit to a
    /// city: the bot leaves when its time is over.
    void AddPause(uint32 time);
    /// Is the bot on a journey?
    bool IsTraveling() const { return travelLimit != 0; }
    /// It stands there on purpose: with an NPC, at a stop in a city, or while it crafts or fishes.
    bool IsAtPlace() const;
    /// Does the journey take longer than it may?
    bool IsTravelExpired() const { return travelLimit && GetMSTimeDiffToNow(travelStart) > travelLimit; }

    /// The bot is much farther from its goal than when its time began: a hearthstone, or a graveyard after a death.
    bool IsFarAway(float distance) const
    {
        constexpr float RATIO = 2.0f;
        constexpr float MIN_FARTHER = 500.0f;
        return travelIsOnMap && distance > travelDistance * RATIO && distance > travelDistance + MIN_FARTHER;
    }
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

    // The last block of each quest of which nothing came, in seconds.
    std::unordered_map<uint32, uint32> nothingDoneBlocks;

    // A STOP ON THE WAY
    ObjectGuid stop;
    uint32 stopSince{0};
    uint32 stopSearch{0};
    std::unordered_set<ObjectGuid> metOnTheWay;
    /// Begins a short visit on the way.
    void StartStop(ObjectGuid guid)
    {
        stop = guid;
        stopSince = getMSTime();
    }
    /// Whether the bot passes this one for the first time. It forgets all of them now and then.
    bool MeetOnTheWay(ObjectGuid guid)
    {
        constexpr std::size_t MAX_MET = 100;
        if (metOnTheWay.size() >= MAX_MET)
        {
            metOnTheWay.clear();
        }

        return metOnTheWay.insert(guid).second;
    }
    // END STOP

    // QUEST GIVER
    ObjectGuid questGiver;  // giver the bot is walking to or talking with
    uint32 questGiverSince{0};
    uint32 questGiverLastTry{0};
    // The givers that the bot gave up, and when. A new status comes after each part of a quest, so they have a time.
    std::unordered_map<ObjectGuid, uint32> ignoredQuestGivers;
    static constexpr uint32 IGNORED_GIVER_TIME = 10 * MINUTE * IN_MILLISECONDS;
    /// Leaves this quest giver alone for some time.
    void IgnoreQuestGiver(ObjectGuid guid)
    {
        std::erase_if(ignoredQuestGivers,
                      [](auto const& giver) { return GetMSTimeDiffToNow(giver.second) >= IGNORED_GIVER_TIME; });
        ignoredQuestGivers[guid] = getMSTime();
    }
    /// Does the bot leave this quest giver alone now?
    bool IsQuestGiverIgnored(ObjectGuid guid) const
    {
        auto const itr = ignoredQuestGivers.find(guid);
        return itr != ignoredQuestGivers.end() && GetMSTimeDiffToNow(itr->second) < IGNORED_GIVER_TIME;
    }
    // END QUEST GIVER

    // QUEST ITEM
    uint32 questItemSearch{0};    // the last time the bot looked for a target
    uint32 questVendorSearch{0};  // and for a vendor of a quest item
    uint32 questSpellSearch{0};   // and for a creature that needs a spell
    uint32 questTalkSearch{0};    // and for a creature to talk to
    uint32 questClickSearch{0};   // and for a creature to click
    uint32 questLootSearch{0};    // and for an object to loot; 0 when it found one
    uint32 questUseSearch{0};     // and for an object to use
    // Where the bot used a quest item or a quest object: the time, and how long it leaves the target alone (the "quest
    // item used targets" of cmangos). So a use without effect does not repeat on every tick.
    std::unordered_map<ObjectGuid, std::pair<uint32, uint32>> usedQuestTargets;
    static constexpr uint32 USED_QUEST_TARGET_WAIT = 20 * IN_MILLISECONDS;
    /// Leaves this one alone for some time, because the bot has used it for a quest.
    void SetQuestTargetUsed(ObjectGuid target, uint32 wait = USED_QUEST_TARGET_WAIT)
    {
        std::erase_if(usedQuestTargets,
                      [](auto const& used) { return GetMSTimeDiffToNow(used.second.first) >= used.second.second; });
        usedQuestTargets[target] = {getMSTime(), wait};
    }
    /// Has the bot used this one for a quest a short while ago?
    bool IsQuestTargetUsed(ObjectGuid target) const
    {
        auto const used = usedQuestTargets.find(target);
        return used != usedQuestTargets.end() && GetMSTimeDiffToNow(used->second.first) < used->second.second;
    }
    // How often the bot talked to or clicked on a creature. Some quests name a creature only as a counter, and a talk
    // to it never counts: after a few tries the bot leaves it alone for longer.
    std::unordered_map<ObjectGuid, uint32> questTalks;
    static constexpr uint32 QUEST_TALK_TRIES = 3;
    static constexpr uint32 QUEST_TALK_TARGET_WAIT = 15 * IN_MILLISECONDS;
    static constexpr uint32 QUEST_TALK_USELESS_WAIT = 30 * MINUTE * IN_MILLISECONDS;
    /// Counts a talk for a quest. After some of them without a result the bot leaves this one alone longer.
    void SetQuestTalkDone(ObjectGuid target)
    {
        SetQuestTargetUsed(target,
                           ++questTalks[target] % QUEST_TALK_TRIES ? QUEST_TALK_TARGET_WAIT : QUEST_TALK_USELESS_WAIT);
    }
    // The quest object that the bot goes to, and since when.
    ObjectGuid questLootGoal;
    uint32 questLootGoalSince{0};
    // The quest object that the bot stands at and waits for the loot of, since when, and the last time it did.
    ObjectGuid questLootObject;
    uint32 questLootSince{0};
    uint32 questLootLast{0};
    // END QUEST ITEM

    // What a bot goes to a village or a city for (NewRpgStatusUpdateAction::GoOnErrand).
    enum class Errand : uint8
    {
        Auction,
        Vendor,
        ClassTrainer,
        RidingTrainer,
        Mount,
        Mail,
        Bank,
        QuestItem,
        ProfessionTrainer,
        WorldPvp,
        Count
    };
    // When the bot planned each of them for the last time.
    std::array<uint32, size_t(Errand::Count)> lastErrands{};

    // For the log line of a bot that stands still: the last decision at a quest place, and why the bot did not start
    // its last fight. String literals.
    char const* questStep{"none"};
    char const* attackFailure{"none"};

    using RpgData =
        std::variant<Idle, GoGrind, GoInnOrVillage, DoWanderNpc, DoGrindNear, DoQuest, DoRest, GoTravelFlight,
                     GoOutdoorPvp, DoGather, GoCity, GoFish, GuildMeeting, DoGuildOrder, GoExplore>;
    RpgData data;

    /// What the bot does now.
    NewRpgStatus GetStatus();
    /// In a town or at rest: time for others.
    bool HasTime();
    /// What it does at the place in a city or at an inn where it is now.
    StopKind GetStopKind();
    /// Time for its professions.
    bool IsTimeToCraft();
    /// It just stands or sits there for a while.
    bool IsHangingAround();
    /// It is at a place in a city, and its time there is not over.
    bool IsStayingInCity();
    /// The status with this name, in any case. RPG_STATUS_END when there is none.
    static NewRpgStatus StatusFromString(std::string const& text);
    /// Whether the bot has nothing to do, as a cmangos bot without a travel target. Only then can the random
    /// teleport or the randomize take it away from its place.
    bool HasNothingToDo();
    /// Is the bot busy with this for longer than that many milliseconds?
    bool HasStatusPersisted(uint32 maxDuration) { return GetMSTimeDiffToNow(startT) > maxDuration; }
    /// Goes to a place with creatures to fight.
    void ChangeToGoGrind(WorldPosition pos);
    /// Goes to an inn or a village, or for an errand to a quest giver or a vendor.
    void ChangeToGoInnOrVillage(WorldPosition pos, bool toQuestGiver = false, bool toVendor = false);
    /// Visits only this one, and then it is free again.
    void ChangeToOneVisit(ObjectGuid guid);
    /// Visits the people here. `afterTrip`: it came here for that. `giverPos`, `vendorPos`: whom it came for.
    void ChangeToDoWanderNpc(bool afterTrip = false, WorldPosition giverPos = WorldPosition(),
                             WorldPosition vendorPos = WorldPosition());
    /// Fights around this place.
    void ChangeToDoGrindNear(WorldPosition pos);
    /// Does this quest.
    void ChangeToDoQuest(uint32 questId);
    /// Goes to this flight master and takes this flight.
    void ChangeToGoTravelFlight(uint32 flightMasterEntry, WorldPosition flightMasterPos, std::vector<uint32> path);
    /// Goes to the towers of this zone, 0 = it chooses one itself.
    void ChangeToGoOutdoorPvp(ObjectGuid::LowType capturePointSpawnId = 0);
    /// Gathers here. `entries`: only these, for its guild.
    void ChangeToDoGather(std::unordered_set<uint32> entries = {});
    /// Goes to a place to gather.
    void ChangeToGatherTrip(DoGather trip);
    /// Goes to an area that it does not know.
    void ChangeToGoExplore(GoExplore trip);
    /// Goes to the meeting of its guild.
    void ChangeToGuildMeeting(WorldPosition pos);
    /// Does something for its guild.
    void ChangeToGuildOrder(DoGuildOrder order);
    /// Goes to a city, with these stops. `isErrand`: it has to do something there.
    void ChangeToGoCity(std::vector<CityStop> stops, bool isErrand = false);
    /// On its way for something that it needs.
    [[nodiscard]] bool IsOnErrand() const;
    /// Goes to a place to fish.
    void ChangeToGoFish(WorldPosition pos);
    /// Takes a rest.
    void ChangeToDoRest();
    /// Does nothing, until it chooses again.
    void ChangeToIdle();
    /// Forgets what it does, and whose order it was.
    void Reset();
    /// What the bot does as a text, for its player and the log.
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

/// The name of this reason for the statistics.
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

/// The name of this reason for the statistics.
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

/// Counts for one quest: taken, done, handed in, dropped, given up.
struct QuestCounters
{
    uint32 accepted{0};
    uint32 completed{0};
    uint32 rewarded{0};
    std::array<uint32, static_cast<size_t>(QuestDropReason::Count)> dropped{};
    std::array<uint32, static_cast<size_t>(QuestAbandonReason::Count)> abandoned{};
};

/// Counts how the quests of a bot went.
struct NewRpgStatistic
{
    uint32 questAccepted{0};
    uint32 questCompleted{0};
    uint32 questAbandoned{0};
    uint32 questRewarded{0};
    uint32 questDropped{0};
    // Filled only while CollectDetailedQuestStats is enabled.
    std::unordered_map<uint32, QuestCounters> byQuest;

    /// Adds the numbers of another bot.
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
            {
                target.dropped[i] += counters.dropped[i];
            }
            for (size_t i = 0; i < target.abandoned.size(); ++i)
            {
                target.abandoned[i] += counters.abandoned[i];
            }
        }
        return *this;
    }
};

#endif
