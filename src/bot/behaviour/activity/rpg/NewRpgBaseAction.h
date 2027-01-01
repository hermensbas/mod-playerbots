/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGBASEACTION_H
#define PLAYERBOTS_NEWRPGBASEACTION_H

#include "LastMovementValue.h"
#include "MovementActions.h"
#include "NewRpgInfo.h"
#include "NewRpgStrategy.h"
#include "Object.h"
#include "ObjectDefines.h"
#include "ObjectGuid.h"
#include "PlayerbotAI.h"
#include "QuestDef.h"
#include "Trainer.h"
#include "TravelMgr.h"

#include <optional>
#include <unordered_set>

/// A place where the bot works on a quest or hands it in.
struct QuestPlace
{
    WorldPosition pos;
    // The number of the objective (NewRpgHelpers::QUEST_MARKER_ITEM and so on), or -1 to hand in.
    int32 objectiveIdx;
    // In 2D. To another map it is the way over the nearest ship, zeppelin or portal.
    float distance;
    // The creature (entry) or gameobject (-entry) there, 0 for a place to explore.
    int32 entry{0};
    // The bot fights the creature: without a living one in sight there is nothing to do.
    bool isPrey{false};
    uint32 areaId{0};
};

/// A base (composition) class for all new rpg actions
/// All functions that may be shared by multiple actions should be declared here
/// And we should make all actions composable instead of inheritable
class NewRpgBaseAction : public MovementAction
{
public:
    /// The action with this name.
    NewRpgBaseAction(PlayerbotAI* botAI, std::string name) : MovementAction(botAI, name) {}

protected:
    /* MOVEMENT RELATED */
    /// countRetry: a failed move counts for the retry limit of the status (NewRpgInfo::moveFarRetry).
    /// Only the destination of the status counts; an approach to a nearby object has its own give-up.
    /// isBeside: not to the exact place, but to a random spot a few yards beside it (INTERACTION_DISTANCE at most).
    bool MoveFarTo(WorldPosition dest, bool countRetry = true, bool isBeside = false);
    /// The searches of the trip found no way. One time for each trip, before the bot gives it up: a much larger one.
    bool FindWayWithLastTry();
    /// Starts the time limit of the trip from here to its destination.
    void StartTripTimer();
    /// The time limit counts the way over the travel nodes, when the bot has one. `distance`: to its goal.
    void GiveTimeForWay(float distance);
    /// A move that started makes up for an earlier one that did not. `distance`: to the goal.
    void TakeBackRetry(float distance);
    /// The time limit of a trip of this many yards.
    uint32 GetTripTime(float distance) const;
    /// Continues a flight that stopped, or that goes on to another map.
    void ContinueTaxi();
    /// Goes to a creature or object, to a place from which it can be used.
    bool MoveWorldObjectTo(ObjectGuid guid, float distance = INTERACTION_DISTANCE, bool countRetry = false);
    /// Takes a few steps in any direction.
    bool MoveRandomNear(float moveStep = 50.0f, MovementPriority priority = MovementPriority::MOVEMENT_NORMAL,
                        WorldObject* center = nullptr);
    /// Walks around within `range` of a place. At the end of each walk the bot stands for a moment and looks around.
    bool RoamNear(WorldPosition const& place, float range, float moveStep);
    /// Up to `maxTurn` to the left or the right of `direction`.
    bool WalkAtRandom(float moveStep, float direction, float maxTurn);
    /// Lets no other movement begin during this time.
    bool ForceToWait(uint32 duration, MovementPriority priority = MovementPriority::MOVEMENT_NORMAL);
    /// Lets the flight master send the bot along these flight points.
    bool TakeFlight(std::vector<uint32> const& taxiNodes, Creature* flightMaster);

    /* QUEST RELATED CHECK */
    /// Takes and hands in the quests that this creature or object has for the bot.
    bool InteractWithNpcOrGameObjectForQuest(ObjectGuid guid);
    /// Stops, turns to the object and selects it.
    void TurnToObject(WorldObject* object);
    /// Is the bot near enough to talk to this quest giver?
    bool IsWithinInteractionDist(Object* object);
    /// Is the bot still on its way to a place nearer to the object? Then it walks on before it talks.
    bool WalksNearerTo(WorldObject const* object) const;
    /// The number of the best reward to choose.
    uint32 BestRewardIndex(Quest const* quest);

    /* QUEST RELATED ACTION */
    /// Looks for a quest giver near the bot, and takes or hands in quests there.
    bool SearchQuestGiverAndAcceptOrReward();
    /// A bot stops for a moment and goes on: at a vendor after a quest giver, with its bags more than half full (from
    /// cmangos, whose bots sell at each vendor that they visit), or only as players do (RpgChance.WhenPassBy).
    void ChooseVendorForJunk();
    /// Now and then on its way it chooses somebody to visit for a moment.
    void ChooseStopOnTheWay();
    /// Is this near enough to the way, and friendly, for a short visit?
    bool CanStopAt(WorldObject const* object) const;
    /// Goes on with the short visit.
    /// @return true as long as it takes
    bool StopOnTheWay();
    /// Sells, and throws away what no vendor buys.
    void SellTo(Creature* vendor, std::string const& what);
    /// Sells, buys, repairs, learns, and uses its bank, as cmangos does with each NPC that it visits.
    void DoBusinessWith(Creature* creature);
    /// Takes a quest from this creature, object or player.
    bool AcceptQuest(Quest const* quest, ObjectGuid guid);
    /// Hands in a quest there, with the best reward.
    bool TurnInQuest(Quest const* quest, ObjectGuid guid);
    /// Cleans the quest log from time to time. Not for the bots of a player.
    void OrganizeQuestLog();

    /* QUEST PROGRESSION HELPERS (at POI) */
    /// Walk to a GO that drops a needed quest item. The loot strategy
    /// opens and loots it once in range.
    bool TryLootQuestGO(ObjectGuid& pursuedGO);
    /// The nearest object in view with an item for a quest of the bot, or only one of this entry. After a search that
    /// found nothing it does not look for a moment.
    GameObject* FindQuestObjectToLoot(uint32 entry = 0);
    /// Whether the object is there and has an item for a quest of the bot.
    bool HasQuestLoot(GameObject* go);
    /// Can the bot take something for its quest out of this object?
    bool CanLootQuestObject(GameObject* go);
    /// Whether this is an object to take something from (the entry of a quest place: below 0 for an object).
    static bool IsLootObject(int32 entry);

    /// Cast an own spell on a friendly creature that the quest counts for it: the heal on a wounded draenei.
    bool TryCastQuestSpell(float searchRange = 60.0f);
    /// Is the bot at a place that it has to explore for the quest? Then it counts.
    bool TryExploreQuestPlace(Quest const* quest);
    /// Talks to a creature for a quest, and goes to it first.
    bool TryTalkToQuestCreature(float searchRange = 60.0f);
    /// Clicks on a creature for a quest, and goes to it first.
    bool TryClickQuestCreature(float searchRange = 60.0f);
    /// The creatures to which the bot has to talk for its quests.
    std::unordered_set<int32> GetQuestTalkEntries();

    /// Buy an item that a quest still needs from a vendor near the bot.
    bool TryBuyQuestItem(float searchRange = 60.0f);

    /// Walk to / use a GO that is itself the objective (rune, lever,
    /// altar, coffin — RequiredNpcOrGo with a negative entry).
    bool TryUseQuestGO(ObjectGuid& pursuedGO, float searchRange = 60.0f);

    /// Fire a quest item's OnUse spell at the right target: a spell-focus
    /// GO (moonwell), a required creature or object, or the bot itself near one.
    bool TryUseQuestItem(ObjectGuid& pursuedGO, ObjectGuid& pursuedTarget, float searchRange = 60.0f);

    /// True when a quest-relevant mob is within range — used during
    /// travel so we yield to attack-anything instead of running past.
    /// A grind target that attacks the bot soon. The caller gives the tick to the grind action.
    bool HasCreatureAboutToAttack();
    /// Is there a creature for its quest near, that the bot would attack?
    bool HasNearbyQuestMob(float range = 20.0f);

    /// The nearest quest-relevant mob (kill credit or needed item drop)
    /// within range, else nullptr. Lets the gather roam head toward mobs
    /// in sight instead of camping for local respawns.
    Creature* NearestQuestMob(float range = 20.0f);

protected:
    /// Where the bot can work on a quest now, or hand it in: as in cmangos one place for each creature and object of it
    /// (TravelMgr::GetPartitions), a random one of its nearest spawns.
    std::vector<QuestPlace> GetQuestPlaces(uint32 questId, bool otherMaps = true);
    /// Where the bot gets a quest that it does not have.
    std::vector<QuestPlace> GetStarterPlaces(uint32 questId);
    /// The nearest one of the quests that the player named (NewRpgInfo::onlyQuests). False when none is possible.
    bool StartListedQuest();
    /// Adds the nearest places of a creature or object. `isPrey`: something to kill. `otherMaps`: also on other maps.
    void AddQuestPlace(std::vector<QuestPlace>& places, int32 entry, int32 objectiveIdx, bool isPrey, bool otherMaps);
    /// Whether the bot is this near to any spawn of the creature or object.
    bool IsAtSpawn(int32 entry, float distance);
    /// Whether a living one of this creature is in sight, so that the bot can attack it.
    bool HasLivingTarget(uint32 entry);
    /// Chooses this place for the quest, and forgets what it was busy with at the last one.
    void GoToPlace(NewRpgInfo::DoQuest& data, QuestPlace const& place);
    /// As in cmangos (RefreshTravelTargetAction): on to another spawn of the same creature or object, mostly near the
    /// last one. False when the bot has to choose something else.
    bool GoToNextSpawn(NewRpgInfo::DoQuest& data);
    /// Is there another place on this map for the same creature or object?
    bool HasOtherSpawn(NewRpgInfo::DoQuest const& data) const;
    /// A new choice between all quests, or inside the quest that the player asked for.
    void ChooseAgain(NewRpgInfo::DoQuest& data);
    /// A random one of the nearest, and sometimes of the next ones.
    static QuestPlace const& PickQuestPlace(std::vector<QuestPlace> const& places);
    /// For the place of a quest, on the map of the bot or on another continent.
    Map* GetPlaceMap(uint32 mapId) const;
    /// The largest float for a position on another map.
    float GetDistanceTo(WorldPosition const& pos) const;
    /// For the log: "120 yards away" or "on another map".
    std::string DescribeDistance(WorldPosition const& pos) const;
    /// The places of quest givers that have a quest for the bot, on its map or on the others. Without a limit when
    /// `maxDistance` is 0.
    std::vector<WorldPosition> GetQuestGivers(float maxDistance = 0.0f, bool isOtherMap = false);
    /// Remembers that the bot has been at this quest giver.
    void EndQuestGiverVisit();
    /// A random place with creatures of its level. Empty when there is none.
    static WorldPosition SelectRandomGrindPos(Player* bot);
    /// The place of a boss or a rare that has something for the bot, when its group can fight it, or an empty position.
    WorldPosition SelectBossPos();
    /// Whether something that the creature drops is better than what the bot wears.
    bool HasUpgrade(uint32 entry);
    /// The leader of a group waits for a member that is far behind and on its way.
    bool WaitForGroup(WorldPosition const& dest);
    /// A random inn or village for its level. Empty when there is none.
    static WorldPosition SelectRandomCampPos(Player* bot);
    /// The places to visit in a city, or an empty list when there is no city for the bot. The first one is the last.
    /// `errands`: only these, in the nearest city within `range`. After an auctioneer always a mailbox.
    std::vector<NewRpgInfo::CityStop> SelectCityStops(std::vector<TravelMgr::CityPlaceType> const& errands = {},
                                                      float range = 0.0f);

    // A bot that hangs around in a city or a village.
    static constexpr uint32 IDLE_TIME_MIN = 60 * IN_MILLISECONDS;
    static constexpr uint32 IDLE_TIME_MAX = 120 * IN_MILLISECONDS;
    /// Waves, laughs or dances. Mostly it does nothing.
    void PlayEmoteWhileIdle();
    /// The bot looks busy with this one. Without an NPC, at a mailbox and so on, it works with its hands.
    void PlayEmoteAt(Creature* npc);
    /// Casts something without a use now, such as a buff that it already has.
    bool CastForFun();
    /// Sits down now and then, on a chair when there is one.
    void SitDownAtTimes();
    /// Stands up again after a pause.
    void EndHangingAround();
    /// Empties its mailbox in the world thread, and puts on what is better.
    void TakeMail();
    /// The nearest vendor for the bot, or one that repairs. An empty position when there is none within `range`.
    WorldPosition SelectVendor(bool isToRepair, float range);
    /// One of the nearest trainers that can teach the bot something now, or an empty position.
    /// `range` as for the mailbox: 0 = also far away.
    WorldPosition SelectTrainer(Trainer::Type type, float range);
    /// A mailbox within this range, 0 = everywhere on the map.
    WorldPosition SelectMailbox(float range);
    /// One of the nearest on this continent, also outside of the big cities.
    WorldPosition SelectBanker(float range);
    /// One of the places within this range, 0 = all of them.
    WorldPosition PickPlaceWithin(std::vector<QuestPlace>& places, float range);
    /// What the quests of the bot need and it has no other way to: herbs without the skill, or what a profession makes.
    std::unordered_map<uint32, uint32> GetQuestItemsToBuy();
    /// One of the nearest vendors on this map that have one of the items, or an empty position.
    WorldPosition SelectVendorOf(std::vector<uint32> const& items, float range = 0.0f);
    /// Whether the bot can kill this creature, and may: no vendor, no friend, and not much stronger.
    bool CanHunt(uint32 entry);
    /// Those that the bot can go to, with their distance.
    std::vector<QuestPlace> GetPlacesForBot(std::vector<WorldPosition> const& positions);
    /// To the nearest herbs, ore or creatures of its level, for one of the gathering skills of the bot. False when
    /// there is nothing.
    bool StartGatherTrip();
    /// To an area that the bot does not know yet, on this map within `range` of `start`, or anywhere when it is 0.
    /// `found`: how many areas it found on this trip.
    bool StartExploring(WorldPosition const& start, float range, uint32 found = 0);
    /// Can the bot explore this area: not known yet, not too hard, and not of the enemy?
    bool CanExplore(uint32 areaId);
    /// A place in such an area, or nothing when the bot cannot go there.
    std::optional<WorldPosition> GetExplorePlace(uint32 areaId, WorldPosition const& start, float range);
    /// A place at the water in the area, or an empty position when the bot cannot fish.
    WorldPosition SelectFishSpot();
    /// Chooses a flight at random. False when there is no flight master or no flight.
    bool SelectRandomFlightTaxiNode(uint32& flightMasterEntry, WorldPosition& flightMasterPos,
                                    std::vector<uint32>& path);
    /// The lottery (RpgStatusProbWeight), and how long the bot stays with it.
    bool RandomChangeStatus(std::vector<NewRpgStatus> candidateStatus);
    /// Begins with this activity. False when it has no place for it.
    bool StartStatus(NewRpgStatus status);
    /// Was the last visit to a city more than an hour ago, and is the bot high enough for one?
    bool IsTimeForCity();
    /// Is there something to do for the bot in this activity now?
    bool CheckRpgStatusAvailable(NewRpgStatus status);

protected:
    /* FOR QUEST GIVER */
    // Time on one giver, walking and interacting, after which it is skipped until the next IDLE.
    const uint32 questGiverGiveUpTime = 60 * IN_MILLISECONDS;
    // A longer pause (combat, eating) starts the timer over. The gap must be longer than the sleep of
    // the AI after a move (MaxWaitForMove), or each step of the walk starts the timer over.
    const uint32 questGiverRetryGap = 30 * IN_MILLISECONDS;
};

#endif
