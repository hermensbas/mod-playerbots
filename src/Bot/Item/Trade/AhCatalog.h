/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOT_AHCATALOG_H
#define PLAYERBOT_AHCATALOG_H

#include <deque>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "Define.h"

struct ItemTemplate;
class SpellInfo;

/// Items of one kind and one quality, such as "trade.mining.white", with their settings.
struct AhCategory
{
    std::string name;
    std::vector<uint32> items;
    uint32 maxAuctions{0};
    uint32 maxPerItem{0};
    float sellMultiplier{1.0f};
    float buyMultiplier{1.0f};
    double demand{1.0};
    bool buyOnlyRare{false};
};

/// What can be on sale in an auction house, and what it costs (from cmangos ahbot).
class AhCatalog
{
public:
    using Categories = std::vector<AhCategory*>;

    void LoadConfig();
    // Reads all items once. The settings can change later.
    void Load();

    // The demand changes every few days, so that a kind of item is worth more in one week than in another.
    void UpdateDemand();

    [[nodiscard]] std::deque<AhCategory>& GetCategories() { return _categories; }
    // Empty for an item that nobody can sell or that a vendor always has.
    [[nodiscard]] Categories const& GetCategoriesOf(uint32 itemId) const;

    // Prices of one piece in copper. A bot asks more than it pays.
    [[nodiscard]] double GetSellPrice(ItemTemplate const* proto, AhCategory const& category) const;
    [[nodiscard]] double GetBuyPrice(ItemTemplate const* proto, AhCategory const& category) const;
    [[nodiscard]] double GetRarityMultiplier(uint32 itemId) const;
    [[nodiscard]] uint32 GetMaxStack(ItemTemplate const* proto) const;

    static uint32 RoundPrice(double price);

private:
    /// A profession: what it gathers, what it needs and what it makes.
    struct TradeSkill
    {
        uint32 skill;
        char const* name;
        int32 gatheredSubClass;  // trade goods that this skill gathers, or -1
        std::unordered_set<uint32> reagents;
        std::unordered_set<uint32> products;
    };

    /// What an item is made of.
    struct Recipe
    {
        std::vector<std::pair<uint32, uint32>> reagents;  // item and count
        uint32 count;
    };

    void LoadCategoryConfig(AhCategory& category) const;
    void LoadTradeSkills();
    void AddTradeSpell(TradeSkill& tradeSkill, SpellInfo const* spellInfo);
    void LoadItemSources();
    [[nodiscard]] bool IsForSale(ItemTemplate const* proto) const;
    [[nodiscard]] std::vector<std::string> GetKinds(ItemTemplate const* proto) const;
    [[nodiscard]] double GetBasePrice(ItemTemplate const* proto) const;
    // For cloth, leather, ore, herbs, meat and elementals, 0 for any other item.
    [[nodiscard]] double GetRawMaterialPrice(ItemTemplate const* proto) const;
    [[nodiscard]] double GetPrice(ItemTemplate const* proto, double multiplier) const;
    void CalculateMaterialCosts();
    // What somebody pays to get one piece: at a vendor, or for the materials. With the demand of today it is the price
    // in the auction house.
    [[nodiscard]] double GetCost(uint32 itemId, uint32 depth, bool withDemand) const;
    [[nodiscard]] double GetPriceWithDemand(ItemTemplate const* proto, AhCategory const& category) const;
    [[nodiscard]] static double GetDemand(std::string const& category, uint64 period);

    std::deque<AhCategory> _categories;  // a deque keeps the addresses
    std::unordered_map<uint32, Categories> _categoriesOfItem;
    std::vector<TradeSkill> _tradeSkills;
    std::unordered_set<uint32> _obtainable;
    std::unordered_set<uint32> _soldByVendor;
    std::unordered_map<uint32, std::vector<Recipe>> _recipes;
    std::unordered_map<uint32, double> _materialCosts;
    std::unordered_map<uint32, double> _materialCostsWithDemand;
    uint64 _demandPeriod{0};
    std::unordered_map<uint32, uint32> _questItemLevels;

    uint32 _maxItemLevel{0};
    uint32 _maxRequiredLevel{0};
    uint32 _defaultMinPrice{0};
    float _priceMultiplier{1.0f};
    float _priceQualityMultiplier{1.0f};
    float _amountMultiplier{1.0f};
    std::unordered_set<uint32> _ignoredItems;
    std::unordered_set<uint32> _alsoSoldByBots;
};

#endif
