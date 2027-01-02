/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgHelpers.h"
#include "QuestLevelRules.h"
#include "ChatHelper.h"
#include "ConditionMgr.h"
#include "Config.h"
#include "Containers.h"
#include "Creature.h"
#include "DBCStores.h"
#include "GameObject.h"
#include "GossipDef.h"
#include "GuildOrderMgr.h"
#include "ItemUsageValue.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "QuestDef.h"
#include "QuestPackets.h"
#include "Random.h"
#include "RandomPlayerbotMgr.h"
#include "SmartScriptMgr.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TravelMgr.h"
#include "World.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <set>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <variant>

namespace
{
/// Finds all places that a quest wants to be explored. Once, at the start.
std::unordered_map<uint32, std::vector<AreaTrigger const*>> BuildExplorePlaces()
{
    // The object manager gives the quest of a trigger, but not the list of all triggers.
    constexpr uint32 MAX_TRIGGER_ID = 10000;
    std::unordered_map<uint32, std::vector<AreaTrigger const*>> places;
    for (uint32 id = 1; id < MAX_TRIGGER_ID; ++id)
    {
        if (uint32 const questId = sObjectMgr->GetQuestForAreaTrigger(id))
        {
            if (AreaTrigger const* place = sObjectMgr->GetAreaTrigger(id))
            {
                places[questId].push_back(place);
            }
        }
    }

    return places;
}

/// The creatures that a quest wants the bot to talk to.
struct TalkCreatures
{
    std::unordered_map<uint32, std::vector<uint32>> byQuest;
    std::unordered_map<uint32, std::vector<uint32>> byCredit;
};

/// Finds all creatures for which talking counts for a quest. Once, at the first question.
TalkCreatures BuildTalkCreatures()
{
    TalkCreatures creatures;
    for (auto const& [entry, creature] : *sObjectMgr->GetCreatureTemplates())
    {
        if (creature.AIName != "SmartAI")
        {
            continue;
        }

        SmartAIEventList events = sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE);
        if (std::none_of(events.begin(), events.end(),
                         [](SmartScriptHolder const& holder)
                         {
                             return holder.event.type == SMART_EVENT_GOSSIP_SELECT ||
                                    holder.event.type == SMART_EVENT_GOSSIP_HELLO;
                         }))
        {
            continue;
        }

        // The talk often starts a list of actions, and the last of them counts for the quest.
        SmartAIEventList const own = events;
        for (SmartScriptHolder const& holder : own)
        {
            if (holder.action.type != SMART_ACTION_CALL_TIMED_ACTIONLIST)
            {
                continue;
            }

            SmartAIEventList const list =
                sSmartScriptMgr->GetScript(int32(holder.action.timedActionList.id), SMART_SCRIPT_TYPE_TIMED_ACTIONLIST);
            events.insert(events.end(), list.begin(), list.end());
        }

        for (SmartScriptHolder const& holder : events)
        {
            if (holder.action.type == SMART_ACTION_CALL_KILLEDMONSTER)
            {
                creatures.byCredit[holder.action.killedMonster.creature].push_back(entry);
            }
            else if (holder.action.type == SMART_ACTION_CALL_AREAEXPLOREDOREVENTHAPPENS ||
                     holder.action.type == SMART_ACTION_CALL_GROUPEVENTHAPPENS)
            {
                creatures.byQuest[holder.action.quest.quest].push_back(entry);
            }
        }
    }
    return creatures;
}

/// The creatures for which talking counts for a quest.
TalkCreatures const& GetTalkCreatures()
{
    static TalkCreatures const creatures = BuildTalkCreatures();
    return creatures;
}

/// Whether the click puts the player on a vehicle or a mount. A bot does not steer the vehicle of a quest.
bool IsRideSpell(SpellInfo const* spellInfo)
{
    for (SpellEffectInfo const& effect : spellInfo->Effects)
    {
        if (effect.ApplyAuraName == SPELL_AURA_CONTROL_VEHICLE || effect.ApplyAuraName == SPELL_AURA_MOUNTED)
        {
            return true;
        }

        if (effect.Effect == SPELL_EFFECT_SUMMON)
        {
            if (CreatureTemplate const* summon = sObjectMgr->GetCreatureTemplate(effect.MiscValue))
            {
                if (summon->VehicleId)
                {
                    return true;
                }
            }
        }
    }
    return false;
}

/// The creatures that a player clicks while the quest runs: the condition of the click asks for the quest.
std::unordered_map<uint32, std::vector<uint32>> BuildClickCreatures()
{
    std::unordered_map<uint32, std::vector<uint32>> creatures;
    for (auto const& [entry, creature] : *sObjectMgr->GetCreatureTemplates())
    {
        if (creature.VehicleId)
        {
            continue;
        }

        SpellClickInfoMapBounds const clicks = sObjectMgr->GetSpellClickInfoMapBounds(entry);
        for (auto itr = clicks.first; itr != clicks.second; ++itr)
        {
            SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(itr->second.spellId);
            if (!spellInfo || IsRideSpell(spellInfo))
            {
                continue;
            }

            for (Condition const* condition :
                 sConditionMgr->GetConditionsForSpellClickEvent(entry, itr->second.spellId))
            {
                if (condition->ConditionType != CONDITION_QUESTTAKEN || condition->NegativeCondition)
                {
                    continue;
                }

                std::vector<uint32>& entries = creatures[condition->ConditionValue1];
                if (std::find(entries.begin(), entries.end(), entry) == entries.end())
                {
                    entries.push_back(entry);
                }
            }
        }
    }
    return creatures;
}

/// Finds all objects that a quest wants to be used. Once, at the first question.
std::unordered_map<uint32, std::vector<uint32>> BuildUsedObjects()
{
    std::unordered_map<uint32, std::vector<uint32>> objects;
    for (auto const& [entry, object] : *sObjectMgr->GetGameObjectTemplates())
    {
        if (object.type == GAMEOBJECT_TYPE_GOOBER && object.goober.questId > 0)
        {
            objects[object.goober.questId].push_back(entry);
        }
    }

    return objects;
}

/// The quests for which a player steers a vehicle: the click on it asks for the quest.
std::unordered_set<uint32> BuildVehicleQuests()
{
    std::unordered_set<uint32> quests;
    for (auto const& [entry, creature] : *sObjectMgr->GetCreatureTemplates())
    {
        if (!creature.VehicleId)
        {
            continue;
        }

        SpellClickInfoMapBounds const clicks = sObjectMgr->GetSpellClickInfoMapBounds(entry);
        for (auto itr = clicks.first; itr != clicks.second; ++itr)
        {
            for (Condition const* condition :
                 sConditionMgr->GetConditionsForSpellClickEvent(entry, itr->second.spellId))
            {
                if (condition->ConditionType == CONDITION_QUESTTAKEN && !condition->NegativeCondition)
                {
                    quests.insert(condition->ConditionValue1);
                }
            }
        }
    }
    return quests;
}

/// A quest item for dead creatures, and which creatures.
struct CorpseItem
{
    uint32 item;
    std::vector<uint32> creatures;
};

/// The quests with an item for a corpse, and the creatures: the conditions of the spell name them.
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
            {
                continue;
            }

            CorpseItem corpseItem{entry, {}};
            for (Condition const* condition :
                 sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_SPELL, item->Spells[0].SpellId))
            {
                if (condition->ConditionType == CONDITION_OBJECT_ENTRY_GUID && !condition->NegativeCondition &&
                    condition->ConditionValue1 == TYPEID_UNIT)
                {
                    corpseItem.creatures.push_back(condition->ConditionValue2);
                }
            }

            items[questId].push_back(std::move(corpseItem));
        }
    }
    return items;
}

/// What belongs to this number, or an empty list.
template <typename Value>
std::vector<Value> const& FindOrEmpty(std::unordered_map<uint32, std::vector<Value>> const& map, uint32 key)
{
    static std::vector<Value> const none;
    auto const itr = map.find(key);
    return itr == map.end() ? none : itr->second;
}

/// Creatures with a script for the hit of a spell, by spell.
std::unordered_map<uint32, std::vector<uint32>> BuildSpellHitCreatures()
{
    std::unordered_map<uint32, std::vector<uint32>> creatures;
    for (auto const& [entry, creature] : *sObjectMgr->GetCreatureTemplates())
    {
        if (creature.AIName != "SmartAI")
        {
            continue;
        }

        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE))
        {
            if (holder.event.type == SMART_EVENT_SPELLHIT && holder.event.spellHit.spell)
            {
                creatures[holder.event.spellHit.spell].push_back(entry);
            }
        }
    }
    return creatures;
}

/// Does the bot have an item with it that it has to use for this quest?
bool HasItemToUse(Player* bot, Quest const* quest)
{
    auto const isUsable = [bot](uint32 itemId)
    {
        ItemTemplate const* item = itemId ? sObjectMgr->GetItemTemplate(itemId) : nullptr;
        return item && NewRpgHelpers::GetItemUseSpell(item) && bot->HasItemCount(itemId);
    };
    return isUsable(quest->GetSrcItemId()) || std::ranges::any_of(quest->ItemDrop, isUsable);
}

/// The spells of the items that a quest gives.
std::vector<SpellInfo const*> GetQuestItemSpells(Quest const* quest)
{
    std::vector<uint32> items(std::begin(quest->ItemDrop), std::end(quest->ItemDrop));
    items.push_back(quest->GetSrcItemId());
    std::vector<SpellInfo const*> spells;
    for (uint32 const itemId : items)
    {
        ItemTemplate const* item = itemId ? sObjectMgr->GetItemTemplate(itemId) : nullptr;
        if (SpellInfo const* spellInfo = item ? NewRpgHelpers::GetItemUseSpell(item) : nullptr)
        {
            spells.push_back(spellInfo);
        }
    }
    return spells;
}

/// Finds the creatures and objects on which an item of a quest works. Once, at the first question.
std::unordered_map<uint32, std::vector<int32>> BuildItemTargets()
{
    std::unordered_map<uint32, std::vector<int32>> targets;
    for (auto const& [questId, quest] : sObjectMgr->GetQuestTemplates())
    {
        for (SpellInfo const* spellInfo : GetQuestItemSpells(quest))
        {
            auto const addNamed = [&targets, id = questId](ConditionList const& conditions)
            {
                for (Condition const* condition : conditions)
                {
                    // Without an entry (0) it is any creature or object.
                    if (condition->ConditionType != CONDITION_OBJECT_ENTRY_GUID || condition->NegativeCondition ||
                        !condition->ConditionValue2)
                    {
                        continue;
                    }

                    if (condition->ConditionValue1 == TYPEID_UNIT)
                    {
                        targets[id].push_back(int32(condition->ConditionValue2));
                    }
                    else if (condition->ConditionValue1 == TYPEID_GAMEOBJECT)
                    {
                        targets[id].push_back(-int32(condition->ConditionValue2));
                    }
                }
            };

            addNamed(sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_SPELL, spellInfo->Id));
            for (SpellEffectInfo const& effect : spellInfo->Effects)
            {
                if (effect.ImplicitTargetConditions)
                {
                    addNamed(*effect.ImplicitTargetConditions);
                }
            }
        }
    }
    return targets;
}

/// Finds the places where an item of a quest works. Once, at the first question.
std::unordered_map<uint32, std::vector<int32>> BuildItemPlaces()
{
    std::unordered_map<uint32, std::vector<uint32>> objectsByFocus;
    for (auto const& [entry, object] : *sObjectMgr->GetGameObjectTemplates())
    {
        if (object.type == GAMEOBJECT_TYPE_SPELL_FOCUS)
        {
            objectsByFocus[object.spellFocus.focusId].push_back(entry);
        }
    }

    std::unordered_map<uint32, std::vector<int32>> places;
    for (auto const& [questId, quest] : sObjectMgr->GetQuestTemplates())
    {
        for (SpellInfo const* spellInfo : GetQuestItemSpells(quest))
        {
            if (spellInfo->RequiresSpellFocus)
            {
                for (uint32 const entry : FindOrEmpty(objectsByFocus, spellInfo->RequiresSpellFocus))
                {
                    places[questId].push_back(-int32(entry));
                }
            }

            for (uint32 const entry : NewRpgHelpers::GetSpellHitCreatures(spellInfo->Id))
            {
                places[questId].push_back(int32(entry));
            }
        }
    }
    return places;
}

// The straight lines over a town against the one without it: up to the first number for the middle way, and from there
// to the second one for the long way.
constexpr float ROUTE_MIDDLE_MAX = 1.3f;
constexpr float ROUTE_LONG_MAX = 1.6f;
// A town nearer to the start or the end than this part of the trip is not on the way.
constexpr float ROUTE_TOWN_MIN_PART = 0.1f;
// This near to the inn the bot is in the town, and goes on.
constexpr float ROUTE_TOWN_RANGE = 40.0f;

// The level of a whole zone is a mean, so a town in it can be easier than that.
constexpr int32 ROUTE_TOWN_LEVELS_ABOVE = 5;
}  // namespace

namespace NewRpgHelpers
{
uint32 GetQuestProgress(Player* bot, uint32 questId)
{
    auto const itr = bot->getQuestStatusMap().find(questId);
    if (itr == bot->getQuestStatusMap().end())
    {
        return 0;
    }

    QuestStatusData const& status = itr->second;
    return std::accumulate(std::begin(status.CreatureOrGOCount), std::end(status.CreatureOrGOCount), 0u) +
           std::accumulate(std::begin(status.ItemCount), std::end(status.ItemCount), 0u);
}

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
            {
                return false;
            }

            if (!bot->IsInWorld() || bot->IsDuringRemoveFromWorld())
            {
                return false;
            }

            if (bot->IsInFlight())
            {
                return false;
            }

            // exist (we need look pets also for some interaction (quest/etc)
            Creature* creature = ObjectAccessor::GetCreatureOrPetOrVehicle(*bot, guid);
            if (!creature)
            {
                return false;
            }

            // Deathstate checks
            if (!bot->IsAlive() &&
                !(creature->GetCreatureTemplate()->type_flags & CREATURE_TYPE_FLAG_VISIBLE_TO_GHOSTS))
            {
                return false;
            }

            // alive or spirit healer
            if (!creature->IsAlive() &&
                !(creature->GetCreatureTemplate()->type_flags & CREATURE_TYPE_FLAG_INTERACT_WHILE_DEAD))
            {
                return false;
            }

            // appropriate npc type
            if (!creature->HasNpcFlag(UNIT_NPC_FLAG_QUESTGIVER))
            {
                return false;
            }

            // not allow interaction under control, but allow with own pets
            if (creature->GetCharmerGUID())
            {
                return false;
            }

            // xinef: perform better check
            if (creature->GetReactionTo(bot) <= REP_UNFRIENDLY)
            {
                return false;
            }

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
                    {
                        return false;
                    }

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

bool IsHandOverQuest(Quest const* quest)
{
    // Quest::IsAutoComplete of cmangos. In our core that name stands for a flag with another meaning.
    return !quest->GetQuestMethod();
}

bool CanHandOver(Player* bot, Object const* object, Quest const* quest)
{
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    return IsHandOverQuest(quest) && object->hasInvolvedQuest(quest->GetQuestId()) && botAI &&
           !botAI->IsQuestBlocked(quest->GetQuestId()) && bot->CanTakeQuest(quest, false) &&
           bot->CanRewardQuest(quest, 0, false) && IsQuestWorthDoing(bot, quest);
}

bool WantsToHandOver(Player* bot, Object const* object, Quest const* quest)
{
    if (!CanHandOver(bot, object, quest))
    {
        return false;
    }

    bool const takesThings = quest->GetRewOrReqMoney() < 0 ||
                             std::ranges::any_of(quest->RequiredItemId, [](uint32 item) { return item != 0; });
    return !takesThings || (!GET_PLAYERBOT_AI(bot)->HasGameClientMaster() && !sRandomPlayerbotMgr.IsFreeAlt(bot));
}

bool HasQuestToAcceptOrReward(Player* bot, WorldObject* object)
{
    ObjectGuid guid = object->GetGUID();
    bot->PrepareQuestMenu(guid);
    QuestMenu const& menu = bot->PlayerTalkClass->GetQuestMenu();
    if (menu.Empty())
    {
        return false;
    }

    for (uint8 idx = 0; idx < menu.GetMenuItemCount(); idx++)
    {
        QuestMenuItem const& item = menu.GetItem(idx);
        Quest const* quest = sObjectMgr->GetQuestTemplate(item.QuestId);
        if (!quest)
        {
            continue;
        }
        QuestStatus const& status = bot->GetQuestStatus(item.QuestId);
        if (status == QUEST_STATUS_COMPLETE && bot->CanRewardQuest(quest, 0, false))
        {
            return true;
        }
        if (WantsToHandOver(bot, object, quest))
        {
            return true;
        }
    }
    for (uint8 idx = 0; idx < menu.GetMenuItemCount(); idx++)
    {
        QuestMenuItem const& item = menu.GetItem(idx);
        Quest const* quest = sObjectMgr->GetQuestTemplate(item.QuestId);
        if (!quest)
        {
            continue;
        }

        if (WantsQuest(bot, quest))
        {
            return true;
        }
    }
    return false;
}

bool WantsQuest(Player* bot, Quest const* quest)
{
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    uint32 const questId = quest->GetQuestId();
    if (!botAI || botAI->IsQuestBlocked(questId) || bot->GetQuestStatus(questId) != QUEST_STATUS_NONE ||
        IsHandOverQuest(quest) || !bot->CanTakeQuest(quest, false) || !bot->CanAddQuest(quest, false))
    {
        return false;
    }

    // What the player named it takes in any case, and nothing else.
    std::set<uint32> const& only = botAI->rpgInfo.onlyQuests;
    return only.empty() ? IsQuestWorthDoing(bot, quest) && IsQuestCapableDoing(bot, quest) : only.contains(questId);
}

bool EndListedQuest(PlayerbotAI* botAI, uint32 questId)
{
    std::set<uint32>& only = botAI->rpgInfo.onlyQuests;
    if (!only.erase(questId) || !only.empty())
    {
        return false;
    }

    botAI->TellMaster(PlayerbotTextMgr::instance().GetBotTextOrDefault(
        "rpg_only_quests_done", "I am done with the quests that you gave me.", {}));
    return true;
}

bool IsInReachOfPlayer(PlayerbotAI* botAI, WorldPosition const& place)
{
    Player const* player = botAI->GetMaster();
    return !botAI->rpgInfo.staysNearPlayer || !player ||
           (player->GetMapId() == place.GetMapId() &&
            player->GetExactDist2d(&place) <= botAI->GetRange("wandermax") - INTERACTION_DISTANCE);
}

bool IsRepeatQuest(Player* bot, Quest const* quest)
{
    // The core keeps the reward of a repeatable quest too, but Player::GetQuestRewardStatus does not tell it.
    return IsHandOverQuest(quest) || (quest->IsRepeatable() && bot->IsQuestRewarded(quest->GetQuestId()));
}

/// NeedQuestRewardValue of cmangos.
static bool HasUsefulReward(Player* bot, Quest const* quest)
{
    AiObjectContext* context = GET_PLAYERBOT_AI(bot)->GetAiObjectContext();
    for (uint32 i = 0; i < quest->GetRewChoiceItemsCount(); ++i)
    {
        std::string const item = std::to_string(quest->RewardChoiceItemId[i]);
        ItemUsage const usage = context->GetValue<ItemUsage>("item usage", item)->Get();
        if (usage == ITEM_USAGE_EQUIP || usage == ITEM_USAGE_REPLACE || usage == ITEM_USAGE_BAD_EQUIP)
        {
            return true;
        }
    }
    return false;
}

/// Is this quest so easy that it is grey for the bot?
static bool IsLowLevelQuest(Player* bot, Quest const* quest)
{
    int32 const lowLevelDiff = sWorld->getIntConfig(CONFIG_QUEST_LOW_LEVEL_HIDE_DIFF);
    return lowLevelDiff >= 0 && bot->GetLevel() > bot->GetQuestLevel(quest) + lowLevelDiff;
}

// RpgStartQuestTrigger and RpgRepeatQuestTrigger of cmangos.
bool IsQuestWorthDoing(Player* bot, Quest const* quest)
{
    constexpr uint32 REPEAT_FREE_SLOTS = 10;
    if (IsRepeatQuest(bot, quest))
    {
        uint32 freeSlots = 0;
        for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
        {
            if (!bot->GetQuestSlotQuestId(slot))
            {
                ++freeSlots;
            }
        }

        if (freeSlots < REPEAT_FREE_SLOTS)
        {
            return false;
        }
    }

    // With broken gear, or sick after a resurrection, a bot only takes easy quests.
    if (!GET_PLAYERBOT_AI(bot)->GetAiObjectContext()->GetValue<bool>("can fight equal")->Get())
    {
        return IsLowLevelQuest(bot, quest);
    }

    return !IsQuestTooEasy(bot, quest);
}

// From cmangos (QuestObjectiveTravelDestination).
bool IsTooWeakForQuest(PlayerbotAI* botAI, Quest const* quest)
{
    constexpr int32 EASY_QUEST_LEVELS = 5;
    // The bot rides a dragon there, and that one fights.
    constexpr uint32 QUEST_AN_END_TO_ALL_THINGS = 12779;
    Player* bot = botAI->GetBot();
    uint32 const questId = quest->GetQuestId();
    return bot->GetQuestLevel(quest) + EASY_QUEST_LEVELS > int32(bot->GetLevel()) &&
           questId != QUEST_AN_END_TO_ALL_THINGS && !botAI->rpgInfo.isOrder &&
           !botAI->rpgInfo.onlyQuests.contains(questId) &&
           !botAI->GetAiObjectContext()->GetValue<bool>("can fight equal")->Get();
}

bool IsQuestTooEasy(Player* bot, Quest const* quest)
{
    return IsLowLevelQuest(bot, quest) && !quest->GetRequiredClasses() && !HasUsefulReward(bot, quest);
}

bool IsQuestAhead(Player* bot, Quest const* quest)
{
    if (bot->IsQuestRewarded(quest->GetQuestId()) && !quest->IsRepeatable())
    {
        return false;
    }

    return bot->SatisfyQuestClass(quest, false) && bot->SatisfyQuestRace(quest, false) && !IsQuestTooEasy(bot, quest);
}

/// The quests that each item belongs to: they start with it, give it, or ask for it.
static std::unordered_map<uint32, std::vector<uint32>> const& GetQuestsOfItems()
{
    static std::unordered_map<uint32, std::vector<uint32>> const quests = []
    {
        std::unordered_map<uint32, std::vector<uint32>> result;
        for (auto const& [questId, quest] : sObjectMgr->GetQuestTemplates())
        {
            std::unordered_set<uint32> items(std::begin(quest->RequiredItemId), std::end(quest->RequiredItemId));
            items.insert(std::begin(quest->ItemDrop), std::end(quest->ItemDrop));
            items.insert(quest->GetSrcItemId());
            items.erase(0);
            for (uint32 const itemId : items)
            {
                result[itemId].push_back(questId);
            }
        }

        for (auto const& [itemId, proto] : *sObjectMgr->GetItemTemplateStore())
        {
            if (proto.StartQuest)
            {
                result[itemId].push_back(proto.StartQuest);
            }
        }

        return result;
    }();
    return quests;
}

std::unordered_map<uint32, uint32> GetMissingQuestItems(Player* bot)
{
    std::unordered_map<uint32, uint32> missing;
    for (Quest const* quest : GET_PLAYERBOT_AI(bot)->GetCurrentIncompleteQuests())
    {
        auto const status = bot->getQuestStatusMap().find(quest->GetQuestId());
        if (status == bot->getQuestStatusMap().end())
        {
            continue;
        }

        for (int i = 0; i < QUEST_ITEM_OBJECTIVES_COUNT; ++i)
        {
            if (quest->RequiredItemId[i] && status->second.ItemCount[i] < quest->RequiredItemCount[i])
            {
                missing[quest->RequiredItemId[i]] += quest->RequiredItemCount[i] - status->second.ItemCount[i];
            }
        }
    }

    return missing;
}

bool HasKnownQuest(uint32 itemId)
{
    return GetQuestsOfItems().contains(itemId);
}

bool IsNeededForQuest(Player* bot, ItemTemplate const* proto)
{
    if (auto const itr = GetQuestsOfItems().find(proto->ItemId); itr != GetQuestsOfItems().end())
    {
        for (uint32 const questId : itr->second)
        {
            Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
            if (quest && (bot->GetQuestStatus(questId) != QUEST_STATUS_NONE || IsQuestAhead(bot, quest)))
            {
                return true;
            }
        }
    }

    for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(bot->GetQuestSlotQuestId(slot));
        if (quest && (StringContainsStringI(quest->GetDetails(), proto->Name1) ||
                      StringContainsStringI(quest->GetObjectives(), proto->Name1)))
        {
            return true;
        }
    }

    return false;
}

bool IsQuestCapableDoing(Player* bot, Quest const* quest)
{
    bool highLevelQuest = bot->GetLevel() + QUEST_MAX_LEVELS_ABOVE_BOT < bot->GetQuestLevel(quest);
    if (highLevelQuest)
    {
        return false;
    }

    // From cmangos: a healthy group of bots also does the quests for a group.
    Group const* group = bot->GetGroup();
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    bool const isStrongGroup = group && botAI && !group->isRaidGroup() && !botAI->HasGameClientMaster() &&
                               botAI->GetAiObjectContext()->GetValue<bool>("can fight elite")->Get();
    if (quest->GetType() != 0 && !quest->IsPVPQuest() && !(isStrongGroup && quest->GetType() == QUEST_TYPE_ELITE))
    {
        return false;
    }

    if (quest->GetSuggestedPlayers() >= 2 &&
        !(isStrongGroup && quest->GetSuggestedPlayers() <= group->GetMembersCount() + 1))
    {
        return false;
    }

    // In a raid the core counts nothing for the other quests.
    bool const isRaidOfBots =
        group && group->isRaidGroup() && !bot->InBattleground() && botAI && !botAI->HasGameClientMaster();
    if (isRaidOfBots && !quest->IsAllowedInRaid(RAID_DIFFICULTY_10MAN_NORMAL) &&
        !sWorld->getBoolConfig(CONFIG_QUEST_IGNORE_RAID))
    {
        return false;
    }

    return !IsEscortQuest(quest) && !IsVehicleQuest(quest->GetQuestId()) && !IsPetInTheWay(bot, quest);
}

bool IsEscortQuest(Quest const* quest)
{
    if (!quest->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT) ||
        !quest->HasFlag(QUEST_FLAGS_PARTY_ACCEPT | QUEST_FLAGS_STAY_ALIVE))
    {
        return false;
    }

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
    {
        if (bot->HasItemCount(corpseItem.item))
        {
            creatures.insert(corpseItem.creatures.begin(), corpseItem.creatures.end());
        }
    }
}

bool IsCorpseNeeded(Player* bot, uint32 creatureEntry)
{
    std::unordered_set<uint32> creatures;
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        if (uint32 const questId = bot->GetQuestSlotQuestId(slot);
            questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
        {
            AddCorpseCreatures(bot, questId, creatures);
        }
    }

    return creatures.contains(creatureEntry);
}

bool IsVehicleQuest(uint32 questId)
{
    static std::unordered_set<uint32> const quests = BuildVehicleQuests();
    return quests.contains(questId);
}

bool IsWeak(Player const* bot, uint32 minMana)
{
    return bot->GetHealthPct() < sPlayerbotAIConfig.MediumHealth ||
           (bot->getPowerType() == POWER_MANA && bot->GetPowerPct(POWER_MANA) < minMana);
}

bool IsWeakSwimmer(Player const* bot)
{
    return bot->isSwimming() && !bot->IsUnderWater() && IsWeak(bot, sPlayerbotAIConfig.MediumMana);
}

bool IsWeakDiver(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    if (!bot->isSwimming() || !bot->IsUnderWater() || !IsWeak(bot, sPlayerbotAIConfig.MediumMana))
    {
        return false;
    }

    NewRpgInfo::DoQuest const* quest = std::get_if<NewRpgInfo::DoQuest>(&botAI->rpgInfo.data);
    return quest && quest->lastReachPOI &&
           bot->IsWithinLOS(bot->GetPositionX(), bot->GetPositionY(), bot->GetLiquidData().Level);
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
    {
        return quest->ItemDrop[marker - QUEST_MARKER_MATERIAL];
    }

    if (marker >= QUEST_MARKER_ITEM && marker < QUEST_MARKER_ITEM + QUEST_ITEM_OBJECTIVES_COUNT)
    {
        return quest->RequiredItemId[marker - QUEST_MARKER_ITEM];
    }

    return 0;
}

bool IsQuestMarkerOpen(Player* bot, Quest const* quest, int32 marker)
{
    auto const itr = bot->getQuestStatusMap().find(quest->GetQuestId());
    if (itr == bot->getQuestStatusMap().end() || itr->second.Status != QUEST_STATUS_INCOMPLETE)
    {
        return false;
    }

    QuestStatusData const& status = itr->second;
    if (marker >= 0 && marker < QUEST_OBJECTIVES_COUNT)
    {
        return quest->RequiredNpcOrGo[marker] && status.CreatureOrGOCount[marker] < quest->RequiredNpcOrGoCount[marker];
    }

    if (marker == QUEST_MARKER_EXPLORE)
    {
        uint32 const questId = quest->GetQuestId();
        return quest->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT) && !status.Explored &&
               (!GetExplorePlaces(questId).empty() || !GetTalkCreaturesForQuest(questId).empty() ||
                ((!GetItemTargetsForQuest(questId).empty() || !GetItemPlacesForQuest(questId).empty()) &&
                 HasItemToUse(bot, quest)));
    }

    uint32 const item = GetQuestMarkerItem(quest, marker);
    if (!item)
    {
        return false;
    }

    if (!IsMaterialMarker(marker))
    {
        return status.ItemCount[marker - QUEST_MARKER_ITEM] < quest->RequiredItemCount[marker - QUEST_MARKER_ITEM];
    }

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

bool CountsAs(uint32 creatureEntry, uint32 questEntry)
{
    if (creatureEntry == questEntry)
    {
        return true;
    }

    CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(creatureEntry);
    return creature && std::find(std::begin(creature->KillCredit), std::end(creature->KillCredit), questEntry) !=
                           std::end(creature->KillCredit);
}

/// Takes a quest out of the log. False when the core keeps it.
static bool DropQuest(PlayerbotAI* botAI, uint16 slot, Quest const* quest, QuestDropReason reason)
{
    Player* bot = botAI->GetBot();
    LOG_DEBUG("playerbots", "[New RPG] {} (level {}) drops quest {} (level {}): {}, {} of it done", bot->GetName(),
              bot->GetLevel(), quest->GetQuestId(), bot->GetQuestLevel(quest), QuestDropReasonName(reason),
              GetQuestProgress(bot, quest->GetQuestId()));
    WorldPacket packet(CMSG_QUESTLOG_REMOVE_QUEST);
    packet << (uint8)slot;
    WorldPackets::Quest::QuestLogRemoveQuest removeQuest(std::move(packet));
    removeQuest.Read();
    bot->GetSession()->HandleQuestLogRemoveQuest(removeQuest);
    if (bot->GetQuestSlotQuestId(slot))
    {
        return false;
    }

    botAI->RecordQuestDropped(quest->GetQuestId(), reason);
    // The one who gives it can stand next to the bot, and it would take and drop it in a loop. The bots of a player
    // take what the player wants.
    if (!botAI->HasGameClientMaster())
    {
        botAI->BlockQuest(quest->GetQuestId(), QUEST_BLOCK_NO_PROGRESS);
    }
    else
    {
        botAI->TellMasterNoFacing(PlayerbotTextMgr::instance().GetBotTextOrDefault(
            "new_rpg_quest_dropped", "Quest dropped %quest", {{"%quest", ChatHelper::FormatQuest(quest)}}));
    }

    return true;
}

// CleanQuestLogAction of cmangos: the fuller the log, the more goes. First grey quests and those far above the bot,
// then quests without progress, with progress, and at last finished ones. Of each kind first those without a place that
// we know, then the oldest. Never a class quest.
void CleanQuestLog(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    // The quests of a player are for the player to give up.
    if (sRandomPlayerbotMgr.IsFreeAlt(bot))
    {
        return;
    }

    constexpr int32 LEVELS_ABOVE = 5;
    bool const hasPlayer = botAI->HasGameClientMaster();
    GuildOrderPtr const order = botAI->GetAiObjectContext()->GetValue<GuildOrderPtr>("guild order")->Get();
    std::vector<uint16> slots;
    size_t remaining = 0;
    std::unordered_map<uint32, time_t>& since = botAI->questsSince;
    std::erase_if(since, [&](auto const& quest) { return bot->FindQuestSlot(quest.first) >= MAX_QUEST_LOG_SIZE; });
    for (uint16 i = 0; i < MAX_QUEST_LOG_SIZE; ++i)
    {
        if (uint32 const questId = bot->GetQuestSlotQuestId(i))
        {
            slots.push_back(i);
            since.try_emplace(questId, time(nullptr));
        }
    }

    // Until `limit` quests are left.
    auto const drop = [&](size_t limit, bool isNormalToo, bool hasProgressToo, bool isCompleteToo)
    {
        Acore::Containers::RandomShuffle(slots);
        // In cmangos only random, and then one in four goes within a minute after the bot took it. Those that it has
        // longest are often the ones that it cannot do. Before these go the quests that hardly any bot ever finishes,
        // but with a player it can work out.
        std::ranges::stable_sort(slots, {},
                                 [&](uint16 slot)
                                 {
                                     uint32 const questId = bot->GetQuestSlotQuestId(slot);
                                     bool const isDone = bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE;
                                     bool const isHopeful =
                                         hasPlayer || (HasTaker(questId) && (isDone || HasPlaceForEachPart(questId)));
                                     return std::pair(isHopeful, since[questId]);
                                 });
        std::erase_if(
            slots,
            [&](uint16 slot)
            {
                Quest const* quest = sObjectMgr->GetQuestTemplate(bot->GetQuestSlotQuestId(slot));
                QuestStatus const status = quest ? bot->GetQuestStatus(quest->GetQuestId()) : QUEST_STATUS_NONE;
                if (!quest || remaining <= limit || quest->GetRequiredClasses() ||
                    (order && order->questId == quest->GetQuestId()))
                {
                    return false;
                }

                int32 const level = bot->GetLevel();
                int32 const questLevel = bot->GetQuestLevel(quest);
                int32 const lowLevelDiff = sWorld->getIntConfig(CONFIG_QUEST_LOW_LEVEL_HIDE_DIFF);
                bool const isGrey = lowLevelDiff >= 0 && level > questLevel + lowLevelDiff;
                bool const isRed = questLevel >= level + LEVELS_ABOVE;
                if (isGrey ? isNormalToo : !isRed && !isNormalToo)
                {
                    return false;
                }

                if ((!isCompleteToo && status == QUEST_STATUS_COMPLETE) ||
                    (!hasProgressToo &&
                     (status == QUEST_STATUS_COMPLETE || GetQuestProgress(bot, quest->GetQuestId()))))
                {
                    return false;
                }

                if (!DropQuest(botAI, slot, quest, isGrey ? QuestDropReason::Trivial : QuestDropReason::LogFull))
                {
                    return false;
                }

                --remaining;
                return true;
            });
    };

    std::erase_if(slots,
                  [&](uint16 slot)
                  {
                      uint32 const questId = bot->GetQuestSlotQuestId(slot);
                      Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
                      return quest && bot->GetQuestStatus(questId) == QUEST_STATUS_FAILED &&
                             DropQuest(botAI, slot, quest, QuestDropReason::Failed);
                  });

    remaining = slots.size();
    if (MAX_QUEST_LOG_SIZE - remaining > 6)
    {
        return;
    }

    // A bot that cannot do quests of its level keeps the easy ones.
    if (botAI->GetAiObjectContext()->GetValue<bool>("can fight equal")->Get())
    {
        drop(MAX_QUEST_LOG_SIZE - 6, false, false, false);
        drop(MAX_QUEST_LOG_SIZE - 6, false, true, false);
        drop(MAX_QUEST_LOG_SIZE - 6, false, true, true);
    }

    if (MAX_QUEST_LOG_SIZE - remaining > 4)
    {
        return;
    }

    drop(MAX_QUEST_LOG_SIZE - 4, true, false, false);
    if (MAX_QUEST_LOG_SIZE - remaining > 2)
    {
        return;
    }

    drop(MAX_QUEST_LOG_SIZE - 2, true, true, false);
    if (MAX_QUEST_LOG_SIZE - remaining == 0)
    {
        drop(MAX_QUEST_LOG_SIZE - 1, true, true, true);
    }

    // Not in cmangos: a log never stays full, or the bot takes no quest any more. It can still be full of grey quests
    // when the bot cannot fight, and in theory of class quests.
    for (bool const isClassQuestToo : {false, true})
    {
        for (size_t i = 0; i < slots.size() && remaining >= MAX_QUEST_LOG_SIZE; ++i)
        {
            Quest const* quest = sObjectMgr->GetQuestTemplate(bot->GetQuestSlotQuestId(slots[i]));
            if (quest && (isClassQuestToo || !quest->GetRequiredClasses()) &&
                DropQuest(botAI, slots[i], quest, QuestDropReason::LogFull))
            {
                --remaining;
            }
        }
    }
}

std::vector<uint32> const& GetSpellHitCreatures(uint32 spellId)
{
    // Built on the first use. The scripts change only when a game master reloads them.
    static std::unordered_map<uint32, std::vector<uint32>> const creatures = BuildSpellHitCreatures();
    return FindOrEmpty(creatures, spellId);
}

std::vector<int32> const& GetItemTargetsForQuest(uint32 questId)
{
    static std::unordered_map<uint32, std::vector<int32>> const targets = BuildItemTargets();
    return FindOrEmpty(targets, questId);
}

std::vector<int32> const& GetItemPlacesForQuest(uint32 questId)
{
    static std::unordered_map<uint32, std::vector<int32>> const places = BuildItemPlaces();
    return FindOrEmpty(places, questId);
}

bool IsPetInTheWay(Player* bot, Quest const* quest)
{
    // The same pets as in the script of the core for the spell (spell_hun_tame_beast), also one that is away.
    PetStable const* stable = bot->GetPetStable();
    return stable && (stable->CurrentPet || stable->GetUnslottedHunterPet()) && bot->IsClass(CLASS_HUNTER) &&
           quest->GetRequiredClasses() &&
           std::ranges::any_of(GetQuestItemSpells(quest),
                               [](SpellInfo const* spellInfo) { return spellInfo->NeedsExplicitUnitTarget(); });
}

bool IsSightSpell(SpellInfo const* spellInfo)
{
    return spellInfo->HasAura(SPELL_AURA_MOD_INVISIBILITY_DETECT);
}

uint32 GetSightItemForQuest(Quest const* quest)
{
    // The drinks of a shaman are the reward of the quest before.
    constexpr uint32 QUEST_CALL_OF_FIRE = 1526;
    constexpr uint32 QUEST_CALL_OF_WATER = 63;
    constexpr uint32 ITEM_FIRE_SAPTA = 6636;
    constexpr uint32 ITEM_WATER_SAPTA = 6637;
    switch (quest->GetQuestId())
    {
        case QUEST_CALL_OF_FIRE:
            return ITEM_FIRE_SAPTA;
        case QUEST_CALL_OF_WATER:
            return ITEM_WATER_SAPTA;
        default:
            break;
    }

    std::vector<uint32> items(std::begin(quest->ItemDrop), std::end(quest->ItemDrop));
    items.push_back(quest->GetSrcItemId());
    for (uint32 const itemId : items)
    {
        ItemTemplate const* item = itemId ? sObjectMgr->GetItemTemplate(itemId) : nullptr;
        SpellInfo const* spellInfo = item ? GetItemUseSpell(item) : nullptr;
        if (spellInfo && IsSightSpell(spellInfo))
        {
            return itemId;
        }
    }

    return 0;
}

SpellInfo const* GetItemUseSpell(ItemTemplate const* proto)
{
    for (uint8 i = 0; i < MAX_ITEM_PROTO_SPELLS; ++i)
    {
        if (proto->Spells[i].SpellTrigger == ITEM_SPELLTRIGGER_ON_USE && proto->Spells[i].SpellId > 0)
        {
            return sSpellMgr->GetSpellInfo(proto->Spells[i].SpellId);
        }
    }

    return nullptr;
}

ObjectGuid FindQuestGiver(PlayerbotAI* botAI, float distanceLimit)
{
    Player* bot = botAI->GetBot();
    WorldObject* nearestObject = nullptr;

    for (char const* candidates : {"possible new rpg targets", "possible new rpg game objects"})
    {
        GuidVector const guids = botAI->GetAiObjectContext()->GetValue<GuidVector>(candidates)->Get();
        for (ObjectGuid const& guid : guids)
        {
            if (botAI->rpgInfo.IsQuestGiverIgnored(guid))
            {
                continue;
            }

            WorldObject* object = ObjectAccessor::GetWorldObject(*bot, guid);

            if (!object || !object->IsInWorld())
            {
                continue;
            }

            if (distanceLimit && bot->GetDistance(object) > distanceLimit)
            {
                continue;
            }

            if (CanInteractWithQuestGiver(bot, object) && HasQuestToAcceptOrReward(bot, object))
            {
                if (!nearestObject || bot->GetExactDist(nearestObject) > bot->GetExactDist(object))
                {
                    nearestObject = object;
                }
                break;
            }
        }
    }

    return nearestObject ? nearestObject->GetGUID() : ObjectGuid();
}

bool HasOrder(PlayerbotAI* botAI)
{
    NewRpgInfo const& info = botAI->rpgInfo;
    return info.isOrder || (!info.onlyQuests.empty() && !botAI->GetBot()->GetMap()->Instanceable());
}

bool FightsForWork(PlayerbotAI* botAI)
{
    return botAI->rpgInfo.staysNearPlayer || HasOrder(botAI);
}

bool IsLed(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    Player* master = botAI->GetMaster();
    if (!master || master == bot || HasOrder(botAI))
    {
        return false;
    }

    // The group of the bot: that of the player is another one while the player is in a battleground.
    Group const* group = bot->GetGroup();
    if (!group || !group->IsMember(master->GetGUID()))
    {
        return false;
    }

    // Only one of them is on at a time (MovementStrategyContext).
    for (char const* strategy : {"wander", "follow", "stay", "guard", "runaway"})
    {
        if (botAI->HasStrategy(strategy, BOT_STATE_NON_COMBAT))
        {
            return true;
        }
    }

    return false;
}

void StartOrder(PlayerbotAI* botAI)
{
    botAI->rpgInfo.isOrder = true;
    botAI->rpgInfo.staysNearPlayer = false;
    botAI->rpgInfo.activity = RPG_STATUS_END;
    SwitchOnRpg(botAI);
}

void SwitchOnRpg(PlayerbotAI* botAI)
{
    if (botAI->HasStrategy("rpg", BOT_STATE_NON_COMBAT))
    {
        return;
    }

    botAI->ChangeStrategy("+rpg", BOT_STATE_NON_COMBAT);
    botAI->TellMaster("For this I switch on my strategy rpg. Say 'nc -rpg' to switch it off");
}

bool IsLedByPlayer(PlayerbotAI* botAI)
{
    return botAI->HasGameClientMaster() && IsLed(botAI);
}

bool HasSomethingToMake(PlayerbotAI* botAI)
{
    // The materials of a player's bot are for the player.
    if (!sRandomPlayerbotMgr.IsRandomBot(botAI->GetBot()) || botAI->HasGameClientMaster())
    {
        return false;
    }

    // In percent. A bot that gets its potions for free leaves more room for loot.
    constexpr uint8 MAX_BAG_SPACE = 80;
    constexpr uint8 MAX_BAG_SPACE_WITH_CHEAT = 60;
    AiObjectContext* context = botAI->GetAiObjectContext();
    return AI_VALUE(uint8, "bag space") <=
               (botAI->HasCheat(BotCheatMask::item) ? MAX_BAG_SPACE_WITH_CHEAT : MAX_BAG_SPACE) &&
           AI_VALUE(uint32, "spell to craft");
}

bool CanVisitNearLeader(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    Player* player = botAI->GetMaster();
    // Without "rpg" nothing ends the visit.
    return botAI->HasStrategy("wander", BOT_STATE_NON_COMBAT) && botAI->HasStrategy("rpg", BOT_STATE_NON_COMBAT) &&
           IsLed(botAI) && botAI->IsSafe(player) && player->IsAlive() && !bot->GetMap()->Instanceable() &&
           bot->IsWithinDist(player, botAI->GetRange("wandermax"));
}

bool IsAreaExplored(Player* bot, uint32 areaId)
{
    constexpr uint32 BITS = 32;
    AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId);
    if (!area || area->exploreFlag / BITS >= PLAYER_EXPLORED_ZONES_SIZE)
    {
        return true;
    }

    uint32 const known = bot->GetUInt32Value(PLAYER_EXPLORED_ZONES_1 + area->exploreFlag / BITS);
    return known & (1u << (area->exploreFlag % BITS));
}

bool ChooseOtherFishSpot(PlayerbotAI* botAI)
{
    constexpr float OTHER_SPOT_RANGE = 150.0f;

    auto* fish = std::get_if<NewRpgInfo::GoFish>(&botAI->rpgInfo.data);
    if (!fish)
    {
        return false;
    }

    WorldPosition const other = sTravelMgr.GetFishingSpot(botAI->GetBot(), OTHER_SPOT_RANGE, fish->pos);
    if (other == WorldPosition())
    {
        return false;
    }

    fish->pos = other;
    fish->lastReach = 0;
    return true;
}

void LeaveFishSpot(PlayerbotAI* botAI)
{
    AiObjectContext* context = botAI->GetAiObjectContext();
    context->GetValue<WorldPosition>("fish spot with player")->Set(WorldPosition());
    context->GetValue<uint32>("fish spot failed")->Set(getMSTime());
    auto const* fish = std::get_if<NewRpgInfo::GoFish>(&botAI->rpgInfo.data);
    if (!fish)
    {
        return;
    }

    if (!ChooseOtherFishSpot(botAI))
    {
        botAI->rpgInfo.ChangeToIdle();
    }
}

namespace
{
/// The first objective of the quest that is not done, or the quest itself.
std::string DescribeQuestGoal(Player* bot, Quest const* quest)
{
    std::string const title = quest->GetTitle() + "(" + std::to_string(quest->GetQuestId()) + ")";
    if (bot->GetQuestStatus(quest->GetQuestId()) == QUEST_STATUS_COMPLETE)
    {
        return "turn-in:" + title;
    }

    // A quest that was rewarded or dropped a moment ago is not in the log any more.
    auto const status = bot->getQuestStatusMap().find(quest->GetQuestId());
    if (status == bot->getQuestStatusMap().end())
    {
        return "";
    }

    for (uint8 i = 0; i < QUEST_OBJECTIVES_COUNT; ++i)
    {
        int32 const entry = quest->RequiredNpcOrGo[i];
        if (entry && status->second.CreatureOrGOCount[i] < quest->RequiredNpcOrGoCount[i])
        {
            if (entry > 0)
            {
                if (CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(entry))
                {
                    return "mob:" + creature->Name;
                }
            }

            if (entry < 0)
            {
                if (GameObjectTemplate const* object = sObjectMgr->GetGameObjectTemplate(-entry))
                {
                    return "go:" + object->name;
                }
            }
        }

        uint32 const item = quest->RequiredItemId[i];
        if (item && bot->GetItemCount(item, true) < quest->RequiredItemCount[i])
        {
            if (ItemTemplate const* itemTemplate = sObjectMgr->GetItemTemplate(item))
            {
                return "item:" + itemTemplate->Name1;
            }
        }
    }

    return "quest:" + title;
}
}  // namespace

GoalText DescribeGoal(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    GoalText goal;
    std::visit(
        [&](auto const& data)
        {
            using T = std::decay_t<decltype(data)>;
            if constexpr (std::is_same_v<T, NewRpgInfo::DoQuest>)
            {
                goal.status = "do-quest";
                Quest const* quest = data.GetQuest();
                goal.name = quest ? DescribeQuestGoal(bot, quest) : "";
                goal.distance = bot->GetExactDist(&data.pos);
            }
            else if constexpr (std::is_same_v<T, NewRpgInfo::GoGrind>)
            {
                goal.status = goal.name = "go-grind";
                goal.distance = bot->GetExactDist(&data.pos);
            }
            else if constexpr (std::is_same_v<T, NewRpgInfo::GoInnOrVillage>)
            {
                goal.status = goal.name = "go-inn-or-village";
                goal.distance = bot->GetExactDist(&data.pos);
            }
            else if constexpr (std::is_same_v<T, NewRpgInfo::GoFish>)
            {
                goal.status = goal.name = "go-fish";
                goal.distance = bot->GetExactDist(&data.pos);
            }
            else if constexpr (std::is_same_v<T, NewRpgInfo::GoExplore>)
            {
                goal.status = goal.name = "go-explore";
                goal.distance = bot->GetExactDist(&data.pos);
            }
            else if constexpr (std::is_same_v<T, NewRpgInfo::DoWanderNpc>)
            {
                goal.status = "do-wander-npc";
                if (WorldObject* object = botAI->GetWorldObject(data.npcOrGo))
                {
                    goal.name = object->GetName();
                    goal.distance = bot->GetExactDist(object);
                }
            }
            else if constexpr (std::is_same_v<T, NewRpgInfo::GoTravelFlight>)
            {
                goal.status = "go-travel-flight";
                if (CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(data.flightMasterEntry))
                {
                    goal.name = "flightmaster:" + creature->Name;
                }
            }
            else if constexpr (std::is_same_v<T, NewRpgInfo::DoGather>)
            {
                goal.status = "gather";
            }
            else if constexpr (std::is_same_v<T, NewRpgInfo::GoCity>)
            {
                goal.status = "go-city";
            }
            else if constexpr (std::is_same_v<T, NewRpgInfo::DoGrindNear>)
            {
                goal.status = "do-grind-near";
            }
            else if constexpr (std::is_same_v<T, NewRpgInfo::DoRest>)
            {
                goal.status = "do-rest";
            }
            else if constexpr (std::is_same_v<T, NewRpgInfo::GoOutdoorPvp>)
            {
                goal.status = "go-outdoor-pvp";
            }
            else
            {
                goal.status = "idle";
            }
        },
        botAI->rpgInfo.data);

    return goal;
}

// The shortest way is the same for all bots, so they all walked one trail, and the towns beside it stayed empty. This
// choice is not in cmangos.
void ChooseRoute(PlayerbotAI* botAI, WorldPosition const& dest)
{
    Player* bot = botAI->GetBot();
    NewRpgInfo& info = botAI->rpgInfo;
    info.ClearRoute();
    if (bot->GetMapId() != dest.GetMapId())
    {
        return;
    }

    float const distance = bot->GetExactDist2d(&dest);
    if (distance < sPlayerbotAIConfig.RouteMinDistance)
    {
        return;
    }

    std::array<uint32, 4> const weights = {
        sPlayerbotAIConfig.RouteProbWeightShort, sPlayerbotAIConfig.RouteProbWeightMiddle,
        sPlayerbotAIConfig.RouteProbWeightLong, sPlayerbotAIConfig.RouteProbWeightFlight};
    uint32 const sum = std::accumulate(weights.begin(), weights.end(), 0u);
    if (!sum)
    {
        return;
    }

    std::size_t choice = 0;
    for (uint32 roll = urand(0, sum - 1); roll >= weights[choice]; ++choice)
    {
        roll -= weights[choice];
    }

    if (choice == 0)
    {
        return;
    }

    if (choice == 3)
    {
        info.prefersFlight = true;
        return;
    }

    float const shortest = choice == 1 ? 1.0f : ROUTE_MIDDLE_MAX;
    float const longest = choice == 1 ? ROUTE_MIDDLE_MAX : ROUTE_LONG_MAX;
    std::vector<WorldPosition> towns;
    for (TravelMgr::InnInfo const& inn : sTravelMgr.GetInns(bot->GetTeamId()))
    {
        if (inn.loc.GetMapId() != dest.GetMapId() ||
            sTravelMgr.GetAreaLevel(inn.zoneId) > int32(bot->GetLevel()) + ROUTE_TOWN_LEVELS_ABOVE ||
            !TravelMgr::IsThere(bot, inn.phase))
        {
            continue;
        }

        float const toTown = bot->GetExactDist2d(&inn.loc);
        float const fromTown = dest.GetExactDist2d(&inn.loc);
        float const length = toTown + fromTown;
        if (std::min(toTown, fromTown) >= distance * ROUTE_TOWN_MIN_PART && length >= distance * shortest &&
            length < distance * longest)
        {
            towns.emplace_back(inn.loc);
        }
    }

    if (towns.empty())
    {
        LOG_DEBUG("playerbots", "[New RPG] {} has no town for a {} way of {:.0f} yards on map {}", bot->GetName(),
                  choice == 1 ? "middle" : "long", distance, dest.GetMapId());
        return;
    }

    info.routeTown = towns[urand(0, towns.size() - 1)];
    LOG_DEBUG("playerbots",
              "[New RPG] {} takes a {} way over ({:.0f},{:.0f}) map {}: {:.0f} yards, straight {:.0f}, {} "
              "towns",
              bot->GetName(), choice == 1 ? "middle" : "long", info.routeTown.GetPositionX(),
              info.routeTown.GetPositionY(), dest.GetMapId(), info.GetTravelLeft(WorldPosition(bot)), distance,
              towns.size());
}

WorldPosition GetNextGoal(PlayerbotAI* botAI, WorldPosition const& dest)
{
    Player* bot = botAI->GetBot();
    NewRpgInfo& info = botAI->rpgInfo;
    if (info.routeTown == WorldPosition())
    {
        return dest;
    }

    // On a flying mount there is no trail to avoid.
    if (bot->GetMapId() != info.routeTown.GetMapId() || bot->IsFreeFlying() ||
        bot->GetExactDist(&info.routeTown) < ROUTE_TOWN_RANGE)
    {
        info.routeTown = WorldPosition();
        return dest;
    }

    return info.routeTown;
}
}  // namespace NewRpgHelpers
