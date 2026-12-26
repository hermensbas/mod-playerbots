/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgHelpers.h"
#include "QuestLevelRules.h"
#include "ConditionMgr.h"
#include "Creature.h"
#include "GameObject.h"
#include "GossipDef.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"
#include "QuestDef.h"
#include "SmartScriptMgr.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "World.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <mutex>
#include <numeric>
#include <shared_mutex>
#include <unordered_map>
#include <unordered_set>

namespace
{
std::unordered_map<uint32, std::vector<AreaTrigger const*>> BuildExplorePlaces()
{
    // The object manager gives the quest of a trigger, but not the list of all triggers.
    constexpr uint32 MAX_TRIGGER_ID = 10000;
    std::unordered_map<uint32, std::vector<AreaTrigger const*>> places;
    for (uint32 id = 1; id < MAX_TRIGGER_ID; ++id)
        if (uint32 const questId = sObjectMgr->GetQuestForAreaTrigger(id))
            if (AreaTrigger const* place = sObjectMgr->GetAreaTrigger(id))
                places[questId].push_back(place);

    return places;
}

struct TalkCreatures
{
    std::unordered_map<uint32, std::vector<uint32>> byQuest;
    std::unordered_map<uint32, std::vector<uint32>> byCredit;
};

TalkCreatures BuildTalkCreatures()
{
    TalkCreatures creatures;
    for (auto const& [entry, creature] : *sObjectMgr->GetCreatureTemplates())
    {
        if (creature.AIName != "SmartAI")
            continue;

        SmartAIEventList events = sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE);
        if (std::none_of(events.begin(), events.end(), [](SmartScriptHolder const& holder)
                         { return holder.event.type == SMART_EVENT_GOSSIP_SELECT ||
                                  holder.event.type == SMART_EVENT_GOSSIP_HELLO; }))
            continue;

        // The talk often starts a list of actions, and the last of them counts for the quest.
        SmartAIEventList const own = events;
        for (SmartScriptHolder const& holder : own)
        {
            if (holder.action.type != SMART_ACTION_CALL_TIMED_ACTIONLIST)
                continue;

            SmartAIEventList const list =
                sSmartScriptMgr->GetScript(int32(holder.action.timedActionList.id), SMART_SCRIPT_TYPE_TIMED_ACTIONLIST);
            events.insert(events.end(), list.begin(), list.end());
        }

        for (SmartScriptHolder const& holder : events)
        {
            if (holder.action.type == SMART_ACTION_CALL_KILLEDMONSTER)
                creatures.byCredit[holder.action.killedMonster.creature].push_back(entry);
            else if (holder.action.type == SMART_ACTION_CALL_AREAEXPLOREDOREVENTHAPPENS ||
                     holder.action.type == SMART_ACTION_CALL_GROUPEVENTHAPPENS)
                creatures.byQuest[holder.action.quest.quest].push_back(entry);
        }
    }
    return creatures;
}

TalkCreatures const& GetTalkCreatures()
{
    static TalkCreatures const creatures = BuildTalkCreatures();
    return creatures;
}

// Whether the click puts the player on a vehicle or a mount. A bot does not steer the vehicle of a quest.
bool IsRideSpell(SpellInfo const* spellInfo)
{
    for (SpellEffectInfo const& effect : spellInfo->Effects)
    {
        if (effect.ApplyAuraName == SPELL_AURA_CONTROL_VEHICLE || effect.ApplyAuraName == SPELL_AURA_MOUNTED)
            return true;

        if (effect.Effect == SPELL_EFFECT_SUMMON)
            if (CreatureTemplate const* summon = sObjectMgr->GetCreatureTemplate(effect.MiscValue))
                if (summon->VehicleId)
                    return true;
    }
    return false;
}

// The creatures that a player clicks while the quest runs: the condition of the click asks for the quest.
std::unordered_map<uint32, std::vector<uint32>> BuildClickCreatures()
{
    std::unordered_map<uint32, std::vector<uint32>> creatures;
    for (auto const& [entry, creature] : *sObjectMgr->GetCreatureTemplates())
    {
        if (creature.VehicleId)
            continue;

        SpellClickInfoMapBounds const clicks = sObjectMgr->GetSpellClickInfoMapBounds(entry);
        for (auto itr = clicks.first; itr != clicks.second; ++itr)
        {
            SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(itr->second.spellId);
            if (!spellInfo || IsRideSpell(spellInfo))
                continue;

            for (Condition const* condition :
                 sConditionMgr->GetConditionsForSpellClickEvent(entry, itr->second.spellId))
            {
                if (condition->ConditionType != CONDITION_QUESTTAKEN || condition->NegativeCondition)
                    continue;

                std::vector<uint32>& entries = creatures[condition->ConditionValue1];
                if (std::find(entries.begin(), entries.end(), entry) == entries.end())
                    entries.push_back(entry);
            }
        }
    }
    return creatures;
}

std::unordered_map<uint32, std::vector<uint32>> BuildUsedObjects()
{
    std::unordered_map<uint32, std::vector<uint32>> objects;
    for (auto const& [entry, object] : *sObjectMgr->GetGameObjectTemplates())
        if (object.type == GAMEOBJECT_TYPE_GOOBER && object.goober.questId > 0)
            objects[object.goober.questId].push_back(entry);

    return objects;
}

// The quests for which a player steers a vehicle: the click on it asks for the quest.
std::unordered_set<uint32> BuildVehicleQuests()
{
    std::unordered_set<uint32> quests;
    for (auto const& [entry, creature] : *sObjectMgr->GetCreatureTemplates())
    {
        if (!creature.VehicleId)
            continue;

        SpellClickInfoMapBounds const clicks = sObjectMgr->GetSpellClickInfoMapBounds(entry);
        for (auto itr = clicks.first; itr != clicks.second; ++itr)
            for (Condition const* condition :
                 sConditionMgr->GetConditionsForSpellClickEvent(entry, itr->second.spellId))
                if (condition->ConditionType == CONDITION_QUESTTAKEN && !condition->NegativeCondition)
                    quests.insert(condition->ConditionValue1);
    }
    return quests;
}

struct CorpseItem
{
    uint32 item;
    std::vector<uint32> creatures;
};

// The quests with an item for a corpse, and the creatures: the conditions of the spell name them.
std::unordered_map<uint32, std::vector<CorpseItem>> BuildCorpseItems()
{
    std::unordered_map<uint32, std::vector<CorpseItem>> items;
    for (auto const& [questId, quest] : sObjectMgr->GetQuestTemplates())
    {
        std::vector<uint32> entries(std::begin(quest->ItemDrop), std::end(quest->ItemDrop));
        entries.push_back(quest->GetSrcItemId());
        for (uint32 const entry : entries)
        {
            ItemTemplate const* item = entry ? sObjectMgr->GetItemTemplate(entry) : nullptr;
            if (!item || item->Spells[0].SpellId <= 0 || !NewRpgHelpers::IsSpellForCorpse(item->Spells[0].SpellId))
                continue;

            CorpseItem corpseItem{entry, {}};
            for (Condition const* condition :
                 sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_SPELL, item->Spells[0].SpellId))
                if (condition->ConditionType == CONDITION_OBJECT_ENTRY_GUID && !condition->NegativeCondition &&
                    condition->ConditionValue1 == TYPEID_UNIT)
                    corpseItem.creatures.push_back(condition->ConditionValue2);

            items[questId].push_back(std::move(corpseItem));
        }
    }
    return items;
}

constexpr uint32 QUEST_GIVEN_UP_LIMIT = 5;
// One of this many bots still tries a quest that the others leave alone.
constexpr uint32 QUEST_STILL_TRIED_BY = 10;

struct QuestResults
{
    std::atomic<uint32> givenUp{0};
    std::atomic<bool> handedIn{false};
};

// A place that this many bots did not reach is left alone by the others.
constexpr uint32 PLACE_NOT_REACHED_LIMIT = 2;
constexpr float PLACE_SIZE = 15.0f;
constexpr uint32 RIDING_SKILL_TO_FLY = 225;

struct PlaceResult
{
    uint32 bots = 0;
    ObjectGuid lastBot;
};

std::shared_mutex placeResultsLock;
std::unordered_map<uint64, PlaceResult> placeResults;

// The place of a goal. A bot that can fly gets to other places, so it has its own list.
uint64 GetPlaceKey(Player* bot, WorldPosition const& pos)
{
    auto const cell = [](float value) { return uint64(int32(std::floor(value / PLACE_SIZE)) + 8192) & 0x3FFF; };
    uint64 const flies = bot->GetSkillValue(SKILL_RIDING) >= RIDING_SKILL_TO_FLY;
    return (flies << 63) | (uint64(pos.GetMapId()) << 42) | (cell(pos.GetPositionX()) << 28) |
           (cell(pos.GetPositionY()) << 14) | cell(pos.GetPositionZ());
}

// The bots of several maps update at the same time. Quests with a higher number are not counted.
std::array<QuestResults, 32768> questResults;

template <typename Value>
std::vector<Value> const& FindOrEmpty(std::unordered_map<uint32, std::vector<Value>> const& map, uint32 key)
{
    static std::vector<Value> const none;
    auto const itr = map.find(key);
    return itr == map.end() ? none : itr->second;
}
}  // namespace

namespace NewRpgHelpers
{
bool CanInteractWithQuestGiver(Player* bot, Object* questGiver)
{
    // This is a variant of Player::CanInteractWithQuestGiver
    // that removes the distance check and keeps all other checks
    switch (questGiver->GetTypeId())
    {
        case TYPEID_UNIT:  // Player::GetNPCIfCanInteractWith
        {
            ObjectGuid guid = questGiver->GetGUID();

            // unit checks
            if (!guid)
                return false;

            if (!bot->IsInWorld() || bot->IsDuringRemoveFromWorld())
                return false;

            if (bot->IsInFlight())
                return false;

            // exist (we need look pets also for some interaction (quest/etc)
            Creature* creature = ObjectAccessor::GetCreatureOrPetOrVehicle(*bot, guid);
            if (!creature)
                return false;

            // Deathstate checks
            if (!bot->IsAlive() &&
                !(creature->GetCreatureTemplate()->type_flags & CREATURE_TYPE_FLAG_VISIBLE_TO_GHOSTS))
                return false;

            // alive or spirit healer
            if (!creature->IsAlive() &&
                !(creature->GetCreatureTemplate()->type_flags & CREATURE_TYPE_FLAG_INTERACT_WHILE_DEAD))
                return false;

            // appropriate npc type
            if (!creature->HasNpcFlag(UNIT_NPC_FLAG_QUESTGIVER))
                return false;

            // not allow interaction under control, but allow with own pets
            if (creature->GetCharmerGUID())
                return false;

            // xinef: perform better check
            if (creature->GetReactionTo(bot) <= REP_UNFRIENDLY)
                return false;

            return true;
        }
        case TYPEID_GAMEOBJECT:  // Player::GetGameObjectIfCanInteractWith
        {
            ObjectGuid guid = questGiver->GetGUID();

            if (GameObject* go = bot->GetMap()->GetGameObject(guid))
            {
                if (go->GetGoType() == GAMEOBJECT_TYPE_QUESTGIVER)
                {
                    // Players cannot interact with gameobjects that use the "Point" icon
                    if (go->GetGOInfo()->IconName == "Point")
                        return false;

                    return true;
                }
            }

            return false;
        }
        default:
            break;
    }
    return false;
}

bool HasQuestToAcceptOrReward(Player* bot, WorldObject* object)
{
    ObjectGuid guid = object->GetGUID();
    bot->PrepareQuestMenu(guid);
    QuestMenu const& menu = bot->PlayerTalkClass->GetQuestMenu();
    if (menu.Empty())
        return false;

    for (uint8 idx = 0; idx < menu.GetMenuItemCount(); idx++)
    {
        QuestMenuItem const& item = menu.GetItem(idx);
        Quest const* quest = sObjectMgr->GetQuestTemplate(item.QuestId);
        if (!quest)
            continue;
        QuestStatus const& status = bot->GetQuestStatus(item.QuestId);
        if (status == QUEST_STATUS_COMPLETE && bot->CanRewardQuest(quest, 0, false))
        {
            return true;
        }
    }
    for (uint8 idx = 0; idx < menu.GetMenuItemCount(); idx++)
    {
        QuestMenuItem const& item = menu.GetItem(idx);
        Quest const* quest = sObjectMgr->GetQuestTemplate(item.QuestId);
        if (!quest)
            continue;

        // The accept menu refuses blocked quests, so this giver has no offer.
        if (PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot); botAI && botAI->IsQuestBlocked(item.QuestId))
            continue;

        QuestStatus const& status = bot->GetQuestStatus(item.QuestId);
        if (status == QUEST_STATUS_NONE && bot->CanTakeQuest(quest, false) && bot->CanAddQuest(quest, false) &&
            IsQuestWorthDoing(bot, quest) && IsQuestCapableDoing(bot, quest))
        {
            return true;
        }
    }
    return false;
}

bool IsQuestWorthDoing(Player* bot, Quest const* quest)
{
    bool isLowLevelQuest =
        bot->GetLevel() > (bot->GetQuestLevel(quest) + sWorld->getIntConfig(CONFIG_QUEST_LOW_LEVEL_HIDE_DIFF));

    if (isLowLevelQuest)
        return false;

    if (quest->IsRepeatable())
        return false;

    if (quest->IsSeasonal())
        return false;

    return true;
}

bool IsQuestCapableDoing(Player* bot, Quest const* quest)
{
    bool highLevelQuest = bot->GetLevel() + QUEST_MAX_LEVELS_ABOVE_BOT < bot->GetQuestLevel(quest);
    if (highLevelQuest)
        return false;

    // Elite quest and dungeon quest etc
    if (quest->GetType() != 0)
        return false;

    // now we only capable of doing solo quests
    if (quest->GetSuggestedPlayers() >= 2)
        return false;

    if (IsEscortQuest(quest) || IsVehicleQuest(quest->GetQuestId()))
        return false;

    return !IsQuestGivenUpByAll(bot, quest->GetQuestId());
}

bool IsEscortQuest(Quest const* quest)
{
    if (!quest->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT) ||
        !quest->HasFlag(QUEST_FLAGS_PARTY_ACCEPT | QUEST_FLAGS_STAY_ALIVE))
        return false;

    ItemTemplate const* startItem = sObjectMgr->GetItemTemplate(quest->GetSrcItemId());
    bool const usesItem = startItem && startItem->Spells[0].SpellId > 0;
    return !usesItem && GetExplorePlaces(quest->GetQuestId()).empty() &&
           GetTalkCreaturesForQuest(quest->GetQuestId()).empty();
}

bool IsSpellForCorpse(uint32 spellId)
{
    ConditionList const conditions =
        sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_SPELL, spellId);
    return std::any_of(conditions.begin(), conditions.end(), [](Condition const* condition)
                       { return condition->ConditionType == CONDITION_ALIVE && condition->NegativeCondition; });
}

void AddCorpseCreatures(Player* bot, uint32 questId, std::unordered_set<uint32>& creatures)
{
    static std::unordered_map<uint32, std::vector<CorpseItem>> const items = BuildCorpseItems();
    for (CorpseItem const& corpseItem : FindOrEmpty(items, questId))
        if (bot->HasItemCount(corpseItem.item))
            creatures.insert(corpseItem.creatures.begin(), corpseItem.creatures.end());
}

bool IsCorpseNeeded(Player* bot, uint32 creatureEntry)
{
    std::unordered_set<uint32> creatures;
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
        if (uint32 const questId = bot->GetQuestSlotQuestId(slot);
            questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
            AddCorpseCreatures(bot, questId, creatures);

    return creatures.contains(creatureEntry);
}

bool IsVehicleQuest(uint32 questId)
{
    static std::unordered_set<uint32> const quests = BuildVehicleQuests();
    return quests.contains(questId);
}

void CountQuestGivenUp(uint32 questId)
{
    if (questId >= questResults.size())
        return;

    if (++questResults[questId].givenUp == QUEST_GIVEN_UP_LIMIT && !questResults[questId].handedIn)
        LOG_DEBUG("playerbots", "[New RPG] quest {} was given up {} times and never handed in, most bots skip it now",
                  questId, QUEST_GIVEN_UP_LIMIT);
}

void CountQuestHandedIn(uint32 questId)
{
    if (questId < questResults.size())
        questResults[questId].handedIn = true;
}

bool IsQuestGivenUpByAll(Player* bot, uint32 questId)
{
    if (questId >= questResults.size() || questResults[questId].handedIn ||
        questResults[questId].givenUp < QUEST_GIVEN_UP_LIMIT)
        return false;

    // This bot has done what the others could not do.
    if (bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE)
        return false;

    return (bot->GetGUID().GetCounter() + questId) % QUEST_STILL_TRIED_BY != 0;
}

void CountPlaceNotReached(Player* bot, WorldPosition const& pos)
{
    if (pos == WorldPosition())
        return;

    std::unique_lock<std::shared_mutex> lock(placeResultsLock);
    PlaceResult& place = placeResults[GetPlaceKey(bot, pos)];
    if (place.lastBot == bot->GetGUID())
        return;

    place.lastBot = bot->GetGUID();
    if (++place.bots == PLACE_NOT_REACHED_LIMIT)
        LOG_DEBUG("playerbots", "[New RPG] {} bots did not reach ({:.0f},{:.0f},{:.0f}) map {}, most bots skip it now",
                  place.bots, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetMapId());
}

void CountPlaceReached(Player* bot, WorldPosition const& pos)
{
    uint64 const key = GetPlaceKey(bot, pos);
    {
        std::shared_lock<std::shared_mutex> lock(placeResultsLock);
        if (!placeResults.contains(key))
            return;
    }

    std::unique_lock<std::shared_mutex> lock(placeResultsLock);
    placeResults.erase(key);
}

bool IsPlaceNotReachable(Player* bot, WorldPosition const& pos)
{
    uint64 const key = GetPlaceKey(bot, pos);
    std::shared_lock<std::shared_mutex> lock(placeResultsLock);
    auto const itr = placeResults.find(key);
    return itr != placeResults.end() && itr->second.bots >= PLACE_NOT_REACHED_LIMIT &&
           (bot->GetGUID().GetCounter() + key) % QUEST_STILL_TRIED_BY != 0;
}

bool IsQuestTooHardForNow(Player* bot, uint32 questId)
{
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    return quest && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE &&
           bot->GetQuestLevel(quest) > int32(bot->GetLevel()) + QUEST_MAX_LEVELS_ABOVE_BOT_TO_DO;
}

bool IsMaterialMarker(int32 marker)
{
    return marker >= QUEST_MARKER_MATERIAL && marker < QUEST_MARKER_MATERIAL + QUEST_SOURCE_ITEM_IDS_COUNT;
}

uint32 GetQuestMarkerItem(Quest const* quest, int32 marker)
{
    if (IsMaterialMarker(marker))
        return quest->ItemDrop[marker - QUEST_MARKER_MATERIAL];

    if (marker >= QUEST_MARKER_ITEM && marker < QUEST_MARKER_ITEM + QUEST_ITEM_OBJECTIVES_COUNT)
        return quest->RequiredItemId[marker - QUEST_MARKER_ITEM];

    return 0;
}

bool IsQuestMarkerOpen(Player* bot, Quest const* quest, int32 marker)
{
    auto const itr = bot->getQuestStatusMap().find(quest->GetQuestId());
    if (itr == bot->getQuestStatusMap().end() || itr->second.Status != QUEST_STATUS_INCOMPLETE)
        return false;

    QuestStatusData const& status = itr->second;
    if (marker >= 0 && marker < QUEST_OBJECTIVES_COUNT)
        return quest->RequiredNpcOrGo[marker] &&
               status.CreatureOrGOCount[marker] < quest->RequiredNpcOrGoCount[marker];

    if (marker == QUEST_MARKER_EXPLORE)
        return quest->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT) && !status.Explored &&
               (!GetExplorePlaces(quest->GetQuestId()).empty() ||
                !GetTalkCreaturesForQuest(quest->GetQuestId()).empty());

    uint32 const item = GetQuestMarkerItem(quest, marker);
    if (!item)
        return false;

    if (!IsMaterialMarker(marker))
        return status.ItemCount[marker - QUEST_MARKER_ITEM] < quest->RequiredItemCount[marker - QUEST_MARKER_ITEM];

    // A quest uses its materials one by one (slimes to test) or all at once (the parts of a pendant). So the bot
    // gets all of them before the first use, and comes back only when nothing is left.
    uint32 const owned = bot->GetItemCount(item, true);
    uint32 const progress =
        std::accumulate(std::begin(status.CreatureOrGOCount), std::end(status.CreatureOrGOCount), 0u) +
        std::accumulate(std::begin(status.ItemCount), std::end(status.ItemCount), 0u);
    return !owned || (!progress && owned < quest->ItemDropQuantity[marker - QUEST_MARKER_MATERIAL]);
}

std::vector<AreaTrigger const*> const& GetExplorePlaces(uint32 questId)
{
    static std::unordered_map<uint32, std::vector<AreaTrigger const*>> const places = BuildExplorePlaces();
    return FindOrEmpty(places, questId);
}

std::vector<uint32> const& GetTalkCreaturesForQuest(uint32 questId)
{
    return FindOrEmpty(GetTalkCreatures().byQuest, questId);
}

std::vector<uint32> const& GetTalkCreaturesForCredit(uint32 credit)
{
    return FindOrEmpty(GetTalkCreatures().byCredit, credit);
}

std::vector<uint32> const& GetClickCreaturesForQuest(uint32 questId)
{
    static std::unordered_map<uint32, std::vector<uint32>> const creatures = BuildClickCreatures();
    return FindOrEmpty(creatures, questId);
}

std::vector<uint32> const& GetUsedObjectsForQuest(uint32 questId)
{
    static std::unordered_map<uint32, std::vector<uint32>> const objects = BuildUsedObjects();
    return FindOrEmpty(objects, questId);
}

ObjectGuid FindQuestGiver(PlayerbotAI* botAI, float distanceLimit)
{
    Player* bot = botAI->GetBot();
    GuidSet const& ignored = botAI->rpgInfo.ignoredQuestGivers;
    WorldObject* nearestObject = nullptr;

    for (char const* candidates : {"possible new rpg targets", "possible new rpg game objects"})
    {
        GuidVector const guids = botAI->GetAiObjectContext()->GetValue<GuidVector>(candidates)->Get();
        for (ObjectGuid const& guid : guids)
        {
            if (ignored.count(guid))
                continue;

            WorldObject* object = ObjectAccessor::GetWorldObject(*bot, guid);

            if (!object || !object->IsInWorld())
                continue;

            if (distanceLimit && bot->GetDistance(object) > distanceLimit)
                continue;

            if (CanInteractWithQuestGiver(bot, object) && HasQuestToAcceptOrReward(bot, object))
            {
                if (!nearestObject || bot->GetExactDist(nearestObject) > bot->GetExactDist(object))
                    nearestObject = object;
                break;
            }
        }
    }

    return nearestObject ? nearestObject->GetGUID() : ObjectGuid();
}
}  // namespace NewRpgHelpers
