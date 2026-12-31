/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ITEMSOURCEMGR_H
#define PLAYERBOTS_ITEMSOURCEMGR_H

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "Define.h"

class Player;
class SpellEffectInfo;

/// What drops an item.
struct DropSource
{
    // A creature (entry) or a gameobject (-entry).
    int32 entry;
    // The skill to get it from the vein, the herb or the corpse, or 0 for normal loot.
    uint32 skillId;
};

/// How a profession makes an item.
struct ItemRecipe
{
    uint32 count{1};
    std::vector<std::pair<uint32, uint32>> materials;  // item and count
};

/// Where items come from: drops, vendors, recipes and quests (the static maps of ItemUsageValue of cmangos).
/// Weapons, armor and recipes only from vendors. Built once at the start of the server, immutable afterwards.
class ItemSourceMgr
{
public:
    /// The only one, for the whole server.
    static ItemSourceMgr& instance()
    {
        static ItemSourceMgr instance;
        return instance;
    }

    /// Builds the lists.
    void Load();

    /// The whole name of an item or a part of it, in any case. 0 when there is none.
    [[nodiscard]] uint32 FindItem(std::string const& name) const;
    /// Only drops with a chance above 5%, from what is somewhere on a continent.
    [[nodiscard]] std::vector<DropSource> const& GetDrops(uint32 itemId) const;
    /// The creatures that always have it, for gold.
    [[nodiscard]] std::vector<uint32> const& GetVendors(uint32 itemId) const;
    /// Whether a vendor has a few of it, for gold.
    [[nodiscard]] bool IsInSmallStock(uint32 itemId) const { return _smallStocks.contains(itemId); }
    /// Two effects make an item. Most cut gems of Northrend and the tarot cards use the second one.
    [[nodiscard]] static bool MakesItem(SpellEffectInfo const& effect);
    /// nullptr when no profession makes it.
    [[nodiscard]] ItemRecipe const* GetRecipe(uint32 itemId) const;
    /// Is this a material for this profession?
    [[nodiscard]] bool IsMaterialOf(uint32 itemId, uint32 skillId) const;
    /// Is this a material for any profession?
    [[nodiscard]] bool IsMaterial(uint32 itemId) const;
    /// Of any profession that the bot has.
    [[nodiscard]] bool IsMaterialForSkillOf(Player const* bot, uint32 itemId) const;
    /// The repeatable quests that give it.
    [[nodiscard]] std::vector<uint32> const& GetRewardQuests(uint32 itemId) const;

private:
    /// Begins empty.
    ItemSourceMgr() = default;

    /// Remembers each item by its name.
    void LoadNames();
    /// Finds the recipe of each item, and the materials of each profession.
    void LoadRecipes();
    /// Finds out who sells what, and what they have only a few of.
    void LoadVendors();
    /// Finds out which creatures and objects drop what, when the chance is not too small.
    void LoadDrops();
    /// Finds out which quests give what.
    void LoadQuests();

    std::unordered_map<std::string, uint32> _items;  // by the name in lower case
    std::unordered_map<uint32, std::vector<DropSource>> _drops;
    std::unordered_map<uint32, std::vector<uint32>> _vendors;
    std::unordered_set<uint32> _smallStocks;
    std::unordered_map<uint32, ItemRecipe> _recipes;
    std::unordered_map<uint32, std::unordered_set<uint32>> _materialsOfSkill;
    std::unordered_map<uint32, std::vector<uint32>> _rewardQuests;
};

#define sItemSourceMgr ItemSourceMgr::instance()

#endif
