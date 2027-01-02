/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGHELPERS_H
#define PLAYERBOTS_NEWRPGHELPERS_H

#include "ObjectGuid.h"

#include <string>
#include <unordered_set>
#include <vector>

struct AreaTrigger;
class Object;
class Player;
class PlayerbotAI;
class Quest;
class SpellInfo;
class WorldObject;
class WorldPosition;
struct ItemTemplate;

// Quest checks shared by the new RPG actions and values. They encode new RPG questing policy
// (solo, non-repeatable, level window), not general quest rules.
namespace NewRpgHelpers
{
// Radius within which a quest giver with something to accept or reward pulls the bot over.
constexpr float QUEST_GIVER_SEARCH_DISTANCE = 80.0f;

// The numbers of the quest markers (ObjectiveIndex in quest_poi): the creatures and objects of the quest from 0, its
// items from 4, the materials for them (ItemDrop) from 10, and an event or a place to explore.
constexpr int32 QUEST_MARKER_ITEM = 4;
constexpr int32 QUEST_MARKER_MATERIAL = 10;
constexpr int32 QUEST_MARKER_EXPLORE = 16;

/// Player::CanInteractWithQuestGiver without the distance check.
bool CanInteractWithQuestGiver(Player* bot, Object* questGiver);
/// Would the bot take or hand in a quest here?
bool HasQuestToAcceptOrReward(Player* bot, WorldObject* object);
/// Does the bot get something for this quest: experience, or money when it cannot fight well?
bool IsQuestWorthDoing(Player* bot, Quest const* quest);
/// Grey, and neither a class quest nor one with a useful reward.
bool IsQuestTooEasy(Player* bot, Quest const* quest);
/// Whether the bot can do this quest now, or later with a higher level or after another quest.
bool IsQuestAhead(Player* bot, Quest const* quest);
/// Whether the bot needs an item for a quest that it has or that is ahead. Some items stand in no field of their quest,
/// for example what an NPC gives in a talk: the texts of the quests in the log count too.
bool IsNeededForQuest(Player* bot, ItemTemplate const* proto);
/// Is there a quest that this item begins, needs or gives?
bool HasKnownQuest(uint32 itemId);
/// The items that the quests in the log still need, and how many.
std::unordered_map<uint32, uint32> GetMissingQuestItems(Player* bot);
/// A quest that the bot does again, or that never gets into the log. As in cmangos only with much room in the log, and
/// never as the goal of a trip.
bool IsRepeatQuest(Player* bot, Quest const* quest);
/// A quest without a log entry: the NPC takes something at once.
bool IsHandOverQuest(Quest const* quest);
/// Whether the bot has what this NPC wants for such a quest.
bool CanHandOver(Player* bot, Object const* object, Quest const* quest);
/// The same, when nobody asked the bot for it. It gives away nothing that belongs to a player.
bool WantsToHandOver(Player* bot, Object const* object, Quest const* quest);
/// Can the bot do this quest? Not one that is too hard, or for a group that it does not have.
bool IsQuestCapableDoing(Player* bot, Quest const* quest);
/// Do we know a place in the world for each thing that the quest asks for? Without one a bot can still be lucky, for
/// example when the creature comes in an event.
bool HasPlaceForEachPart(uint32 questId);
/// Does somebody on a continent take the finished quest? Some stand on a flying ship, others come only when called.
bool HasTaker(uint32 questId);
/// Is this a quest with the taming rod, and the hunter has a pet already? Then the rod does not work.
bool IsPetInTheWay(Player* bot, Quest const* quest);
/// Bots do not take these. An escort ends with the event of a script, and nothing else tells what to do: no place to
/// find, nobody to talk to, no item to use. The flag alone is not enough, normal quests have it too.
bool IsEscortQuest(Quest const* quest);
/// Does this quest need a vehicle?
bool IsVehicleQuest(uint32 questId);
/// Some quest items work only on a corpse ("Testing the Vessel"). The bot kills these creatures for it.
bool IsSpellForCorpse(uint32 spellId);
/// Does this spell let somebody see invisible creatures?
bool IsSightSpell(SpellInfo const* spellInfo);
/// The item that lets a bot see the invisible creature of a quest, such as the drink of a shaman. 0 without one.
uint32 GetSightItemForQuest(Quest const* quest);
/// Adds the creatures whose bodies the bot needs for this quest.
void AddCorpseCreatures(Player* bot, uint32 questId, std::unordered_set<uint32>& creatures);
/// Does the bot need the body of this creature for a quest?
bool IsCorpseNeeded(Player* bot, uint32 creatureEntry);
/// Too little health, or less than `minMana` percent mana, to go on without a rest.
bool IsWeak(Player const* bot, uint32 minMana);
/// A weak bot on the surface of deep water. It cannot sit down there, so it starts no fight. On a trip it swims on and
/// rests on land, at a quest place it waits.
bool IsWeakSwimmer(Player const* bot);
/// A weak bot under water at a quest place, with open water above it. It comes up to breathe and to wait.
bool IsWeakDiver(PlayerbotAI* botAI);
/// How many creatures, objects and items of the quest the bot has.
uint32 GetQuestProgress(Player* bot, uint32 questId);
/// Whether a quest in the log has objectives left that are too hard for the level of the bot, for now.
bool IsQuestTooHardForNow(Player* bot, uint32 questId);

/// From cmangos (the free range of "wander"): a bot in a group may visit the NPCs around the one that leads it.
bool CanVisitNearLeader(PlayerbotAI* botAI);

/// Whether the bot was in this area before. Also true for an area that nobody can discover.
bool IsAreaExplored(Player* bot, uint32 areaId);

/// Whether the bot still needs what this marker of the quest stands for.
bool IsQuestMarkerOpen(Player* bot, Quest const* quest, int32 marker);
/// Is this number of an objective one for a material?
bool IsMaterialMarker(int32 marker);
/// The item of a marker for an item or a material, otherwise 0.
uint32 GetQuestMarkerItem(Quest const* quest, int32 marker);
/// The places that the quest wants a player to walk into.
std::vector<AreaTrigger const*> const& GetExplorePlaces(uint32 questId);
/// The creatures whose script finishes the quest, or counts for the creature `credit`, when a player talks to them.
std::vector<uint32> const& GetTalkCreaturesForQuest(uint32 questId);
/// The creatures that give this credit when somebody talks to them.
std::vector<uint32> const& GetTalkCreaturesForCredit(uint32 credit);
/// The creatures that a player clicks for the quest, such as an animal to catch or a body to search.
std::vector<uint32> const& GetClickCreaturesForQuest(uint32 questId);
/// The objects that a player uses for the quest, such as an altar or a signal fire. The quest itself does not name
/// them.
std::vector<uint32> const& GetUsedObjectsForQuest(uint32 questId);
/// Whether a creature counts for a quest that asks for `questEntry`: the core also gives the credit of its KillCredit.
bool CountsAs(uint32 creatureEntry, uint32 questEntry);
/// Makes room in the quest log.
void CleanQuestLog(PlayerbotAI* botAI);
/// The creatures with a script for the hit of this spell.
std::vector<uint32> const& GetSpellHitCreatures(uint32 spellId);
/// The creatures, and the objects as negative numbers, that the items of the quest are used on: the conditions of the
/// spell name them (ItemRequiredTarget of cmangos).
std::vector<int32> const& GetItemTargetsForQuest(uint32 questId);
/// Not in cmangos: the objects where the items of the quest work (a spell focus), such as a summoning circle or a well,
/// and the creatures with a script for the hit of the spell.
std::vector<int32> const& GetItemPlacesForQuest(uint32 questId);
/// The spell of an item that a player clicks, or nullptr.
SpellInfo const* GetItemUseSpell(ItemTemplate const* proto);

/// Nearest giver in the new RPG target caches with something to accept or reward, skipping givers
/// the bot gave up on. A distanceLimit of 0 searches the whole cache.
ObjectGuid FindQuestGiver(PlayerbotAI* botAI, float distanceLimit = 0.0f);

/// The bot follows a player or another bot in its group, or stays where the player put it. Not the own character of a
/// player, and not while the bot does what the player asked for (HasOrder).
bool IsLed(PlayerbotAI* botAI);
/// Does the bot follow a player, and not only another bot?
bool IsLedByPlayer(PlayerbotAI* botAI);
/// The bot does now what the player said (NewRpgInfo::isOrder). An altbot gets the strategy "rpg" for it.
void StartOrder(PlayerbotAI* botAI);
/// Switches the strategy "rpg" on, and tells its player.
void SwitchOnRpg(PlayerbotAI* botAI);
/// Whether the bot does what its player said: one thing (NewRpgInfo::isOrder), or a list of quests (onlyQuests). In a
/// dungeon the list waits.
bool HasOrder(PlayerbotAI* botAI);
/// Whether the bot attacks for its work without the strategy "grind": it works beside its player, or has an order.
bool FightsForWork(PlayerbotAI* botAI);
/// With broken gear, or sick after a resurrection, a bot only does easy quests. Is this one too hard for it now? Never
/// when a player said to do it.
bool IsTooWeakForQuest(PlayerbotAI* botAI, Quest const* quest);
/// Whether the bot takes this quest from its giver.
bool WantsQuest(Player* bot, Quest const* quest);
/// One of the quests of `doquest` is done. True when it was the last one.
bool EndListedQuest(PlayerbotAI* botAI, uint32 questId);
/// Whether the bot may work at this place: a bot that works beside its player stays near the player.
bool IsInReachOfPlayer(PlayerbotAI* botAI, WorldPosition const& place);

/// Whether the bot has a profession, something to make for it, and room for that in its bags.
bool HasSomethingToMake(PlayerbotAI* botAI);

/// A bot that fishes goes on at another place at the same water. False when there is none.
bool ChooseOtherFishSpot(PlayerbotAI* botAI);
/// The bot cannot fish where it is: go to another place, or stop.
void LeaveFishSpot(PlayerbotAI* botAI);

/// Chooses the way of a long trip from here to `dest` (NewRpgInfo::routeTown, prefersFlight): the short one, a longer
/// one over a town, or a flight.
void ChooseRoute(PlayerbotAI* botAI, WorldPosition const& dest);
/// The town of the way until the bot is there, then `dest`.
WorldPosition GetNextGoal(PlayerbotAI* botAI, WorldPosition const& dest);

/// The RPG status of a bot and its goal, for "debug move". The distance is -1 when the goal has no place.
struct GoalText
{
    std::string status;
    std::string name;
    float distance = -1.0f;
};
/// What the bot is doing now, as texts for its player.
GoalText DescribeGoal(PlayerbotAI* botAI);
}  // namespace NewRpgHelpers

#endif
