/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ItemSourceMgr.h"

#include <algorithm>
#include <cctype>

#include "DBCStores.h"
#include "GatherNodeMgr.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "LootValues.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "SpawnEntries.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"

namespace
{
/// As in cmangos, nobody farms equipment for the guild.
bool IsGood(ItemTemplate const* proto)
{
    return proto && proto->Class != ITEM_CLASS_WEAPON && proto->Class != ITEM_CLASS_ARMOR &&
           proto->Class != ITEM_CLASS_RECIPE;
}

/// The text in small letters.
std::string ToLower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return text;
}

/// What the map has for this item, or something empty.
template <typename Map>
typename Map::mapped_type const& FindOrEmpty(Map const& map, uint32 itemId)
{
    static typename Map::mapped_type const none;
    auto const itr = map.find(itemId);
    return itr != map.end() ? itr->second : none;
}
}  // namespace

void ItemSourceMgr::Load()
{
    uint32 const start = getMSTime();
    LoadNames();
    LoadRecipes();
    LoadVendors();
    LoadDrops();
    LoadQuests();
    LOG_INFO("playerbots",
             ">> Loaded the sources of items in {} ms: {} recipes, {} at vendors, {} drops, {} from "
             "quests",
             GetMSTimeDiffToNow(start), _recipes.size(), _vendors.size(), _drops.size(), _rewardQuests.size());
}

uint32 ItemSourceMgr::FindItem(std::string const& name) const
{
    std::string const lowerName = ToLower(name);
    if (lowerName.empty())
    {
        return 0;
    }

    if (auto const itr = _items.find(lowerName); itr != _items.end())
    {
        return itr->second;
    }

    uint32 found = 0;
    for (auto const& [other, itemId] : _items)
    {
        if ((!found || itemId < found) && other.find(lowerName) != std::string::npos)
        {
            found = itemId;
        }
    }

    return found;
}

std::vector<DropSource> const& ItemSourceMgr::GetDrops(uint32 itemId) const
{
    return FindOrEmpty(_drops, itemId);
}

std::vector<uint32> const& ItemSourceMgr::GetVendors(uint32 itemId) const
{
    return FindOrEmpty(_vendors, itemId);
}

bool ItemSourceMgr::MakesItem(SpellEffectInfo const& effect)
{
    return effect.ItemType &&
           (effect.Effect == SPELL_EFFECT_CREATE_ITEM || effect.Effect == SPELL_EFFECT_CREATE_ITEM_2);
}

ItemRecipe const* ItemSourceMgr::GetRecipe(uint32 itemId) const
{
    auto const itr = _recipes.find(itemId);
    return itr != _recipes.end() ? &itr->second : nullptr;
}

bool ItemSourceMgr::IsMaterialOf(uint32 itemId, uint32 skillId) const
{
    return FindOrEmpty(_materialsOfSkill, skillId).contains(itemId);
}

bool ItemSourceMgr::IsMaterial(uint32 itemId) const
{
    return std::ranges::any_of(_materialsOfSkill,
                               [itemId](auto const& skill) { return skill.second.contains(itemId); });
}

bool ItemSourceMgr::IsMaterialForSkillOf(Player const* bot, uint32 itemId) const
{
    return std::ranges::any_of(_materialsOfSkill, [bot, itemId](auto const& skill)
                               { return skill.second.contains(itemId) && bot->HasSkill(skill.first); });
}

std::vector<uint32> const& ItemSourceMgr::GetRewardQuests(uint32 itemId) const
{
    return FindOrEmpty(_rewardQuests, itemId);
}

void ItemSourceMgr::LoadNames()
{
    _items.clear();
    for (auto const& [itemId, proto] : *sObjectMgr->GetItemTemplateStore())
    {
        if (!IsGood(&proto) || proto.Name1.empty())
        {
            continue;
        }

        // Several items can have the same name: the first one, as in cmangos.
        uint32& found = _items[ToLower(proto.Name1)];
        if (!found || itemId < found)
        {
            found = itemId;
        }
    }
}

// cmangos adds the materials of all recipes for an item together. Here it is one recipe: the bot needs only one.
void ItemSourceMgr::LoadRecipes()
{
    _recipes.clear();
    _materialsOfSkill.clear();
    for (SkillLineAbilityEntry const* ability : sSkillLineAbilityStore)
    {
        SpellInfo const* spellInfo = ability ? sSpellMgr->GetSpellInfo(ability->Spell) : nullptr;
        if (!spellInfo || !IsProfessionSkill(ability->SkillLine))
        {
            continue;
        }

        ItemRecipe recipe;
        for (uint8 i = 0; i < MAX_SPELL_REAGENTS; ++i)
        {
            if (spellInfo->Reagent[i] > 0 && spellInfo->ReagentCount[i] &&
                sObjectMgr->GetItemTemplate(spellInfo->Reagent[i]))
            {
                recipe.materials.push_back({uint32(spellInfo->Reagent[i]), spellInfo->ReagentCount[i]});
                _materialsOfSkill[ability->SkillLine].insert(spellInfo->Reagent[i]);
            }
        }

        if (recipe.materials.empty())
        {
            continue;
        }

        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (MakesItem(effect))
            {
                recipe.count = std::max(1, effect.CalcValue());
                _recipes.try_emplace(effect.ItemType, recipe);
            }
        }
    }
}

void ItemSourceMgr::LoadVendors()
{
    _vendors.clear();
    _smallStocks.clear();
    for (auto const& [entry, creature] : *sObjectMgr->GetCreatureTemplates())
    {
        VendorItemData const* sold = sObjectMgr->GetNpcVendorItemList(entry);
        if (!sold)
        {
            continue;
        }

        for (VendorItem const* item : sold->m_items)
        {
            if (item->ExtendedCost || !sObjectMgr->GetItemTemplate(item->item))
            {
                continue;
            }

            if (item->maxcount)
            {
                _smallStocks.insert(item->item);
            }
            else
            {
                _vendors[item->item].push_back(entry);
            }
        }
    }
}

void ItemSourceMgr::LoadDrops()
{
    constexpr float MIN_CHANCE = 5.0f;
    _drops.clear();

    // Most entries are in dungeons or nowhere. A list of cloth would have all of them.
    auto const isOutside = [](SpawnData const& spawn)
    {
        MapEntry const* map = sMapStore.LookupEntry(spawn.mapid);
        return map && map->IsContinent();
    };
    std::unordered_set<uint32> creatures;
    for (auto const& [spawnId, spawn] : sObjectMgr->GetAllCreatureData())
    {
        if (isOutside(spawn))
        {
            std::vector<uint32> const entries = GetPossibleSpawnEntries(spawn);
            creatures.insert(entries.begin(), entries.end());
        }
    }

    std::unordered_set<uint32> objects;
    for (auto const& [spawnId, spawn] : sObjectMgr->GetAllGOData())
    {
        if (isOutside(spawn))
        {
            objects.insert(spawn.id);
        }
    }

    auto const add = [this](ObjectGuid guid, int32 entry, LootType type, uint32 skillId)
    {
        ForEachLoot(guid, type,
                    [&](uint32 itemId, float chance)
                    {
                        ItemTemplate const* proto = chance > MIN_CHANCE ? sObjectMgr->GetItemTemplate(itemId) : nullptr;
                        // An item of a quest only drops for who has the quest.
                        if (IsGood(proto) && proto->Class != ITEM_CLASS_QUEST)
                        {
                            _drops[itemId].push_back({entry, skillId});
                        }
                    });
    };

    for (uint32 const entry : creatures)
    {
        CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(entry);
        if (!creature)
        {
            continue;
        }

        ObjectGuid const guid = ObjectGuid::Create<HighGuid::Unit>(entry, uint32(1));
        add(guid, int32(entry), LOOT_CORPSE, 0);
        if (creature->SkinLootId)
        {
            add(guid, int32(entry), LOOT_SKINNING, creature->GetRequiredLootSkill());
        }
    }

    for (uint32 const entry : objects)
    {
        uint32 skillId = 0;
        uint32 skillValue = 0;
        GatherNodeMgr::GetGatherSkill(sObjectMgr->GetGameObjectTemplate(entry), skillId, skillValue);
        add(ObjectGuid::Create<HighGuid::GameObject>(entry, uint32(1)), -int32(entry), LOOT_CORPSE, skillId);
    }
}

void ItemSourceMgr::LoadQuests()
{
    _rewardQuests.clear();
    for (auto const& [questId, quest] : sObjectMgr->GetQuestTemplates())
    {
        if (!quest->IsRepeatable())
        {
            continue;
        }

        std::unordered_set<uint32> rewards;
        for (uint32 i = 0; i < quest->GetRewChoiceItemsCount(); ++i)
        {
            rewards.insert(quest->RewardChoiceItemId[i]);
        }

        for (uint32 i = 0; i < quest->GetRewItemsCount(); ++i)
        {
            rewards.insert(quest->RewardItemId[i]);
        }

        for (uint32 const itemId : rewards)
        {
            if (IsGood(sObjectMgr->GetItemTemplate(itemId)))
            {
                _rewardQuests[itemId].push_back(questId);
            }
        }
    }
}
