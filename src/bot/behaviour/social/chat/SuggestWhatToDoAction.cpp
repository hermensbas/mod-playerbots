/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SuggestWhatToDoAction.h"
#include "AiFactory.h"
#include "BroadcastHelper.h"
#include "ChatHelper.h"
#include "DBCStores.h"
#include "Event.h"
#include "ItemVisitors.h"
#include "Playerbots.h"
#include "ServerFacade.h"
#include "SpellMgr.h"
#include <functional>
#include <utility>

namespace
{
// The names, and the level from which a bot talks about them.
using LevelsByName = std::vector<std::pair<std::string, uint8>>;

LevelsByName const FACTIONS = {
    {"Argent Dawn", 60},
    {"Bloodsail Buccaneers", 40},
    {"Brood of Nozdormu", 60},
    {"Cenarion Circle", 55},
    {"Darkmoon Faire", 20},
    {"Hydraxian Waterlords", 60},
    {"Ravenholdt", 20},
    {"Thorium Brotherhood", 40},
    {"Timbermaw Hold", 50},
    {"Wintersaber Trainers", 50},
    {"Booty Bay", 30},
    {"Everlook", 40},
    {"Gadgetzan", 50},
    {"Ratchet", 20},
    {"Ashtongue Deathsworn", 70},
    {"Cenarion Expedition", 62},
    {"The Consortium", 65},
    {"Honor Hold", 66},
    {"Keepers of Time", 68},
    {"Netherwing", 65},
    {"Ogri'la", 65},
    {"The Scale of the Sands", 65},
    {"Sporeggar", 65},
    {"Tranquillien", 10},
    {"The Violet Eye", 70},
    {"Argent Crusade", 75},
    {"Ashen Verdict", 75},
    {"The Kalu'ak", 72},
    {"Kirin Tor", 75},
    {"Knights of the Ebon Blade", 77},
    {"The Sons of Hodir", 78},
    {"The Wyrmrest Accord", 77},
};

LevelsByName const INSTANCES = {
    {"Ragefire Chasm", 15},
    {"Deadmines", 18},
    {"Wailing Caverns", 18},
    {"Shadowfang Keep", 25},
    {"Blackfathom Deeps", 20},
    {"Stockade", 20},
    {"Gnomeregan", 35},
    {"Razorfen Kraul", 35},
    {"Maraudon", 50},
    {"Scarlet Monastery", 40},
    {"Uldaman", 45},
    {"Dire Maul", 58},
    {"Scholomance", 59},
    {"Razorfen Downs", 40},
    {"Stratholme", 59},
    {"Zul'Farrak", 45},
    {"Blackrock Depths", 55},
    {"Temple of Atal'Hakkar", 55},
    {"Lower Blackrock Spire", 57},
    {"Hellfire Citadel", 65},
    {"Coilfang Reservoir", 65},
    {"Auchindoun", 65},
    {"Caverns of Time", 68},
    {"Tempest Keep", 69},
    {"Magister's Terrace", 70},
    {"Utgarde Keep", 75},
    {"The Nexus", 75},
    {"Ahn'kahet: The Old Kingdom", 75},
    {"Azjol-Nerub", 75},
    {"Drak'Tharon Keep", 75},
    {"Violet Hold", 80},
    {"Gundrak", 77},
    {"Halls of Stone", 77},
    {"Halls of Lightning", 77},
    {"Oculus", 77},
    {"Utgarde Pinnacle", 77},
    {"Trial of the Champion", 80},
    {"Forge of Souls", 80},
    {"Pit of Saron", 80},
    {"Halls of Reflection", 80},
};

/// The names that fit to this level.
std::vector<std::string> GetNamesForLevel(LevelsByName const& levels, uint8 level)
{
    std::vector<std::string> names;
    for (auto const& [name, minLevel] : levels)
    {
        if (level >= minLevel)
        {
            names.push_back(name);
        }
    }

    return names;
}

/// What the recipes of all professions need. What more recipes need is more often in it.
std::vector<uint32> const& GetCraftingReagents()
{
    static std::vector<uint32> const reagents = []
    {
        std::vector<uint32> items;
        for (SkillLineAbilityEntry const* ability : sSkillLineAbilityStore)
        {
            SkillLineEntry const* skill = sSkillLineStore.LookupEntry(ability->SkillLine);
            if (!skill ||
                (skill->categoryId != SKILL_CATEGORY_PROFESSION && skill->categoryId != SKILL_CATEGORY_SECONDARY))
            {
                continue;
            }

            SpellInfo const* spell = sSpellMgr->GetSpellInfo(ability->Spell);
            if (!spell)
            {
                continue;
            }

            for (uint8 i = 0; i < MAX_SPELL_REAGENTS; ++i)
            {
                if (spell->Reagent[i] > 0 && spell->ReagentCount[i])
                {
                    items.push_back(spell->Reagent[i]);
                }
            }
        }

        return items;
    }();

    return reagents;
}
}  // namespace

SuggestWhatToDoAction::SuggestWhatToDoAction(PlayerbotAI* botAI, std::string const name) : InventoryAction{botAI, name}
{
    suggestions.push_back(std::bind(&SuggestWhatToDoAction::specificQuest, this));
    suggestions.push_back(std::bind(&SuggestWhatToDoAction::grindReputation, this));
    suggestions.push_back(std::bind(&SuggestWhatToDoAction::something, this));
    suggestions.push_back(std::bind(&SuggestWhatToDoAction::grindMaterials, this));
    suggestions.push_back(std::bind(&SuggestWhatToDoAction::somethingToxic, this));
    suggestions.push_back(std::bind(&SuggestWhatToDoAction::toxicLinks, this));
    suggestions.push_back(std::bind(&SuggestWhatToDoAction::thunderfury, this));
}

bool SuggestWhatToDoAction::isUseful()
{
    if (!sRandomPlayerbotMgr.IsRandomBot(bot) || bot->GetGroup() || bot->GetInstanceId() || bot->GetBattleground())
    {
        return false;
    }

    std::string qualifier = "suggest what to do";
    time_t lastSaid = AI_VALUE2(time_t, "last said", qualifier);
    return (time(0) - lastSaid) > 30;
}

bool SuggestWhatToDoAction::Execute(Event /*event*/)
{
    uint32 index = rand() % suggestions.size();
    auto fnct_ptr = suggestions[index];
    fnct_ptr();

    std::string const qualifier = "suggest what to do";
    botAI->GetAiObjectContext()->GetValue<time_t>("last said", qualifier)->Set(time(nullptr) + urand(1, 60));

    return true;
}

std::vector<uint32> SuggestWhatToDoAction::GetIncompletedQuests()
{
    std::vector<uint32> result;

    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 questId = bot->GetQuestSlotQuestId(slot);
        if (!questId)
        {
            continue;
        }

        QuestStatus status = bot->GetQuestStatus(questId);
        if ((status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_NONE) && sObjectMgr->GetQuestTemplate(questId))
        {
            result.push_back(questId);
        }
    }

    return result;
}

void SuggestWhatToDoAction::specificQuest()
{
    std::vector<uint32> quests = GetIncompletedQuests();
    if (quests.empty())
    {
        return;
    }

    BroadcastHelper::BroadcastSuggestQuest(botAI, quests, bot);
}

void SuggestWhatToDoAction::grindMaterials()
{
    if (bot->GetLevel() <= 5 || GetCraftingReagents().empty())
    {
        return;
    }

    uint32 const itemId = Acore::Containers::SelectRandomContainerElement(GetCraftingReagents());
    if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId))
    {
        BroadcastHelper::BroadcastSuggestGrindMaterials(botAI, ChatHelper::FormatItem(proto), bot);
    }
}

void SuggestWhatToDoAction::grindReputation()
{
    std::vector<std::string> const factions = GetNamesForLevel(FACTIONS, bot->GetLevel());
    if (!factions.empty())
    {
        BroadcastHelper::BroadcastSuggestGrindReputation(botAI, {"honored", "revered", "exalted"}, factions, bot);
    }
}

void SuggestWhatToDoAction::something()
{
    BroadcastHelper::BroadcastSuggestSomething(botAI, bot);
}

void SuggestWhatToDoAction::somethingToxic()
{
    BroadcastHelper::BroadcastSuggestSomethingToxic(botAI, bot);
}

void SuggestWhatToDoAction::toxicLinks()
{
    BroadcastHelper::BroadcastSuggestToxicLinks(botAI, bot);
}

void SuggestWhatToDoAction::thunderfury()
{
    BroadcastHelper::BroadcastSuggestThunderfury(botAI, bot);
}

/// Finds trade goods of one quality that the bot could sell.
class FindTradeItemsVisitor : public IterateItemsVisitor
{
public:
    /// `quality`: only of this quality.
    FindTradeItemsVisitor(uint32 quality) : IterateItemsVisitor(), quality(quality) {}

    /// Counts the item when it fits.
    bool Visit(Item* item) override
    {
        ItemTemplate const* proto = item->GetTemplate();
        if (proto->Quality != quality)
        {
            return true;
        }

        if (proto->Class == ITEM_CLASS_TRADE_GOODS && proto->Bonding == NO_BIND)
        {
            if (proto->Quality == ITEM_QUALITY_NORMAL && item->GetCount() > 1 &&
                item->GetCount() == item->GetMaxStackCount())
            {
                stacks.push_back(proto->ItemId);
            }

            items.push_back(proto->ItemId);
            count[proto->ItemId] += item->GetCount();
        }

        return true;
    }

    std::map<uint32, uint32> count;
    std::vector<uint32> stacks;
    std::vector<uint32> items;

private:
    uint32 quality;
};

SuggestDungeonAction::SuggestDungeonAction(PlayerbotAI* botAI) : SuggestWhatToDoAction(botAI, "suggest dungeon") {}

bool SuggestDungeonAction::Execute(Event /*event*/)
{
    if (!sPlayerbotAIConfig.RandomBotSuggestDungeons || bot->GetGroup())
    {
        return false;
    }

    std::vector<std::string> allowedInstances = GetNamesForLevel(INSTANCES, bot->GetLevel());
    if (allowedInstances.empty())
    {
        return false;
    }

    BroadcastHelper::BroadcastSuggestInstance(botAI, allowedInstances, bot);
    return true;
}

SuggestTradeAction::SuggestTradeAction(PlayerbotAI* botAI) : SuggestWhatToDoAction(botAI, "suggest trade") {}

bool SuggestTradeAction::isUseful()
{
    return sRandomPlayerbotMgr.IsRandomBot(bot) && !bot->GetGroup() && !bot->GetInstanceId();
}

bool SuggestTradeAction::Execute(Event /*event*/)
{
    uint32 quality = urand(0, 100);
    if (quality > 95)
    {
        quality = ITEM_QUALITY_LEGENDARY;
    }
    else if (quality > 90)
    {
        quality = ITEM_QUALITY_EPIC;
    }
    else if (quality > 75)
    {
        quality = ITEM_QUALITY_RARE;
    }
    else if (quality > 50)
    {
        quality = ITEM_QUALITY_UNCOMMON;
    }
    else
    {
        quality = ITEM_QUALITY_NORMAL;
    }

    uint32 item = 0, count = 0;
    while (quality-- > ITEM_QUALITY_POOR)
    {
        FindTradeItemsVisitor visitor(quality);
        IterateItems(&visitor);
        if (!visitor.stacks.empty())
        {
            uint32 index = urand(0, visitor.stacks.size() - 1);
            item = visitor.stacks[index];
        }

        if (!item)
        {
            if (!visitor.items.empty())
            {
                uint32 index = urand(0, visitor.items.size() - 1);
                item = visitor.items[index];
            }
        }

        if (item)
        {
            count = visitor.count[item];
            break;
        }
    }

    if (!item || !count)
    {
        return false;
    }

    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(item);
    if (!proto)
    {
        return false;
    }

    uint32 price = proto->SellPrice ? ItemUsageValue::GetSellPrice(bot, proto) * count : 0;
    if (!price)
    {
        return false;
    }

    BroadcastHelper::BroadcastSuggestSell(botAI, proto, count, price, bot);
    return true;
}
