/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGHELPERS_H
#define PLAYERBOTS_NEWRPGHELPERS_H

#include "ObjectGuid.h"

#include <unordered_set>
#include <vector>

struct AreaTrigger;
class Object;
class Player;
class PlayerbotAI;
class Quest;
class WorldObject;
class WorldPosition;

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

// Player::CanInteractWithQuestGiver without the distance check.
bool CanInteractWithQuestGiver(Player* bot, Object* questGiver);
bool HasQuestToAcceptOrReward(Player* bot, WorldObject* object);
bool IsQuestWorthDoing(Player* bot, Quest const* quest);
bool IsQuestCapableDoing(Player* bot, Quest const* quest);
// Bots do not take these. An escort ends with the event of a script, and nothing else tells what to do: no place to find,
// nobody to talk to, no item to use. The flag alone is not enough, normal quests have it too.
bool IsEscortQuest(Quest const* quest);
bool IsVehicleQuest(uint32 questId);
// Some quest items work only on a corpse ("Testing the Vessel"). The bot kills these creatures for it.
bool IsSpellForCorpse(uint32 spellId);
void AddCorpseCreatures(Player* bot, uint32 questId, std::unordered_set<uint32>& creatures);
bool IsCorpseNeeded(Player* bot, uint32 creatureEntry);
// Whether a quest in the log has objectives left that are too hard for the level of the bot, for now.
bool IsQuestTooHardForNow(Player* bot, uint32 questId);

// Some quests need a step that bots cannot do: fishing, a battleground, the use of an item at one exact spot. The bots
// share what they learn. When a quest was given up some times and no bot handed it in, most bots leave it alone until
// the server restarts. A few still try, and the first hand-in opens the quest for all again.
void CountQuestGivenUp(uint32 questId);
void CountQuestHandedIn(uint32 questId);
bool IsQuestGivenUpByAll(Player* bot, uint32 questId);

// The same for places: when two bots did not reach a goal, 9 of 10 bots leave it alone until one of the others gets there.
void CountPlaceNotReached(Player* bot, WorldPosition const& pos);
void CountPlaceReached(Player* bot, WorldPosition const& pos);
bool IsPlaceNotReachable(Player* bot, WorldPosition const& pos);

// Whether the bot still needs what this marker of the quest stands for.
bool IsQuestMarkerOpen(Player* bot, Quest const* quest, int32 marker);
bool IsMaterialMarker(int32 marker);
// The item of a marker for an item or a material, otherwise 0.
uint32 GetQuestMarkerItem(Quest const* quest, int32 marker);
// The places that the quest wants a player to walk into.
std::vector<AreaTrigger const*> const& GetExplorePlaces(uint32 questId);
// The creatures whose script finishes the quest, or counts for the creature `credit`, when a player talks to them.
std::vector<uint32> const& GetTalkCreaturesForQuest(uint32 questId);
std::vector<uint32> const& GetTalkCreaturesForCredit(uint32 credit);
// The creatures that a player clicks for the quest, such as an animal to catch or a body to search.
std::vector<uint32> const& GetClickCreaturesForQuest(uint32 questId);
// The objects that a player uses for the quest, such as an altar or a signal fire. The quest itself does not name them.
std::vector<uint32> const& GetUsedObjectsForQuest(uint32 questId);

// Nearest giver in the new RPG target caches with something to accept or reward, skipping givers
// the bot gave up on. A distanceLimit of 0 searches the whole cache.
ObjectGuid FindQuestGiver(PlayerbotAI* botAI, float distanceLimit = 0.0f);
}  // namespace NewRpgHelpers

#endif
