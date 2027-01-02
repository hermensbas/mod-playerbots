/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AhCatalog.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <sstream>

#include "Config.h"
#include "DBCStores.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "ItemSourceMgr.h"
#include "ItemTemplate.h"
#include "ObjectMgr.h"
#include "QuestDef.h"
#include "RandomItemMgr.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "WorldConfig.h"

namespace
{
std::string const CONFIG_PREFIX = "Playerbots.AH.";

constexpr std::array<std::pair<uint32, char const*>, 4> QUALITIES = {{
    {ITEM_QUALITY_NORMAL, "white"},
    {ITEM_QUALITY_UNCOMMON, "green"},
    {ITEM_QUALITY_RARE, "blue"},
    {ITEM_QUALITY_EPIC, "epic"},
}};

/// Reads a list of items from the settings.
std::unordered_set<uint32> LoadItemList(std::string const& key)
{
    std::istringstream list(sConfigMgr->GetOption<std::string>(CONFIG_PREFIX + key, ""));
    std::unordered_set<uint32> items;
    uint32 item = 0;
    for (char comma; list >> item; list >> comma)
    {
        items.insert(item);
    }

    return items;
}

/// "trade.mining.white" takes the value of "trade.mining" or "trade" when it has none of its own.
template <typename T>
T GetCategoryOption(std::string const& option, std::string category, T defaultValue)
{
    T const unset = T(-1);
    while (true)
    {
        T const value = sConfigMgr->GetOption<T>(CONFIG_PREFIX + option + "." + category, unset, false);
        if (value != unset)
        {
            return value;
        }

        std::size_t const dot = category.rfind('.');
        if (dot == std::string::npos)
        {
            return defaultValue;
        }

        category.erase(dot);
    }
}
}

void AhCatalog::LoadConfig()
{
    _maxItemLevel = sConfigMgr->GetOption<uint32>(CONFIG_PREFIX + "MaxItemLevel", 500);
    _maxRequiredLevel = sConfigMgr->GetOption<uint32>(CONFIG_PREFIX + "MaxRequiredLevel", 80);
    _defaultMinPrice = sConfigMgr->GetOption<uint32>(CONFIG_PREFIX + "DefaultMinPrice", 20);
    _priceMultiplier = sConfigMgr->GetOption<float>(CONFIG_PREFIX + "PriceMultiplier", 0.35f);
    _priceQualityMultiplier = sConfigMgr->GetOption<float>(CONFIG_PREFIX + "PriceQualityMultiplier", 1.0f);
    _amountMultiplier = sConfigMgr->GetOption<float>(CONFIG_PREFIX + "AmountMultiplier", 1.0f);
    _ignoredItems = LoadItemList("IgnoreItemIds");
    _alsoSoldByBots = LoadItemList("IgnoreVendorItemIds");

    for (AhCategory& category : _categories)
    {
        LoadCategoryConfig(category);
    }

    _demandPeriod = 0;
    UpdateDemand();
}

void AhCatalog::LoadCategoryConfig(AhCategory& category) const
{
    int32 const maxAuctions = GetCategoryOption<int32>("MaxAuctionCount", category.name, 5);
    category.maxAuctions = uint32(std::lround(std::max(0, maxAuctions) * std::max(0.0f, _amountMultiplier)));
    category.maxPerItem = std::max(1, GetCategoryOption<int32>("MaxItemTypeCount", category.name, 1));
    category.sellMultiplier = GetCategoryOption<float>("PriceMultiplier.Sell", category.name, 1.0f);
    // Not more than what the bots ask, or players sell them their own things again.
    category.buyMultiplier =
        std::min(GetCategoryOption<float>("PriceMultiplier.Buy", category.name, 1.0f), category.sellMultiplier);
    category.buyOnlyRare = GetCategoryOption<int32>("BuyOnlyRare", category.name, 0) != 0;
}

void AhCatalog::Load()
{
    if (!_categories.empty())
    {
        return;
    }

    LoadTradeSkills();
    LoadItemSources();

    std::unordered_map<std::string, AhCategory*> byName;
    for (auto const& [itemId, proto] : *sObjectMgr->GetItemTemplateStore())
    {
        if (!IsForSale(&proto))
        {
            continue;
        }

        auto const quality = std::find_if(QUALITIES.begin(), QUALITIES.end(),
                                          [&proto](auto const& entry) { return entry.first == proto.Quality; });
        if (quality == QUALITIES.end())
        {
            continue;
        }

        for (std::string const& kind : GetKinds(&proto))
        {
            std::string const name = kind + "." + quality->second;
            AhCategory*& category = byName[name];
            if (!category)
            {
                category = &_categories.emplace_back();
                category->name = name;
                LoadCategoryConfig(*category);
            }

            category->items.push_back(itemId);
            _categoriesOfItem[itemId].push_back(category);
        }
    }

    // Only needed to sort the items.
    _tradeSkills.clear();
    _obtainable.clear();

    _demandPeriod = 0;
    UpdateDemand();
}

void AhCatalog::LoadTradeSkills()
{
    _tradeSkills = {
        {SKILL_TAILORING, "tailoring", ITEM_SUBCLASS_CLOTH, {}, {}},
        {SKILL_LEATHERWORKING, "leatherworking", -1, {}, {}},
        {SKILL_ENGINEERING, "engineering", -1, {}, {}},
        {SKILL_BLACKSMITHING, "blacksmithing", -1, {}, {}},
        {SKILL_ALCHEMY, "alchemy", -1, {}, {}},
        {SKILL_ENCHANTING, "enchanting", ITEM_SUBCLASS_ENCHANTING, {}, {}},
        {SKILL_JEWELCRAFTING, "jewelcrafting", -1, {}, {}},
        {SKILL_INSCRIPTION, "inscription", -1, {}, {}},
        {SKILL_FISHING, "fishing", -1, {}, {}},
        {SKILL_FIRST_AID, "firstaid", -1, {}, {}},
        {SKILL_COOKING, "cooking", ITEM_SUBCLASS_MEAT, {}, {}},
        {SKILL_MINING, "mining", ITEM_SUBCLASS_METAL_STONE, {}, {}},
        {SKILL_HERBALISM, "herbalism", ITEM_SUBCLASS_HERB, {}, {}},
        {SKILL_SKINNING, "skinning", ITEM_SUBCLASS_LEATHER, {}, {}},
    };

    for (SkillLineAbilityEntry const* ability : sSkillLineAbilityStore)
    {
        auto const tradeSkill =
            std::find_if(_tradeSkills.begin(), _tradeSkills.end(),
                         [ability](TradeSkill const& entry) { return entry.skill == ability->SkillLine; });
        if (tradeSkill == _tradeSkills.end())
        {
            continue;
        }

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(ability->Spell);
        if (!spellInfo)
        {
            continue;
        }

        AddTradeSpell(*tradeSkill, spellInfo);
        for (SpellEffectInfo const& effect : spellInfo->Effects)
        {
            if (SpellInfo const* triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell))
            {
                AddTradeSpell(*tradeSkill, triggered);
            }
        }
    }
}

void AhCatalog::AddTradeSpell(TradeSkill& tradeSkill, SpellInfo const* spellInfo)
{
    Recipe recipe{{}, 1};
    for (uint32 i = 0; i < MAX_SPELL_REAGENTS; ++i)
    {
        if (spellInfo->Reagent[i] > 0)
        {
            tradeSkill.reagents.insert(uint32(spellInfo->Reagent[i]));
            recipe.reagents.emplace_back(uint32(spellInfo->Reagent[i]), spellInfo->ReagentCount[i]);
        }
    }

    // An enchant names the scroll that it makes.
    for (SpellEffectInfo const& effect : spellInfo->Effects)
    {
        if (bool const isMade = ItemSourceMgr::MakesItem(effect);
            isMade || (effect.ItemType && effect.Effect == SPELL_EFFECT_ENCHANT_ITEM))
        {
            tradeSkill.products.insert(effect.ItemType);
            _obtainable.insert(effect.ItemType);
            recipe.count = isMade ? std::max(1, effect.CalcValue()) : 1;
            if (!recipe.reagents.empty())
            {
                _recipes[effect.ItemType].push_back(recipe);
            }
        }
    }
}

// An auction house has only what somebody could really have found, made or got as a reward.
void AhCatalog::LoadItemSources()
{
    static std::array<char const*, 12> const lootTables = {"creature",      "gameobject",  "reference", "item",
                                                           "pickpocketing", "skinning",    "fishing",   "disenchant",
                                                           "milling",       "prospecting", "mail",      "spell"};

    std::string query;
    for (char const* table : lootTables)
    {
        if (!query.empty())
        {
            query += " UNION ";
        }

        query += std::string("SELECT Item FROM ") + table + "_loot_template WHERE Reference = 0";
    }

    if (QueryResult result = WorldDatabase.Query(query))
    {
        do
        {
            _obtainable.insert(result->Fetch()[0].Get<uint32>());
        } while (result->NextRow());
    }

    // A negative entry points to another list, and an item for tokens is still worth gold.
    if (QueryResult result = WorldDatabase.Query("SELECT item, maxcount, ExtendedCost FROM npc_vendor WHERE item > 0"))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 const itemId = uint32(fields[0].Get<int32>());
            _obtainable.insert(itemId);
            if (!fields[1].Get<uint32>() && !fields[2].Get<uint32>())
            {
                _soldByVendor.insert(itemId);
            }
        } while (result->NextRow());
    }

    for (auto const& [questId, quest] : sObjectMgr->GetQuestTemplates())
    {
        for (uint32 itemId : quest->RewardItemId)
        {
            _obtainable.insert(itemId);
        }

        for (uint32 itemId : quest->RewardChoiceItemId)
        {
            _obtainable.insert(itemId);
        }

        uint32 const level = std::max<int32>({quest->GetQuestLevel(), int32(quest->GetMinLevel()), 1});
        for (uint32 itemId : quest->RequiredItemId)
        {
            if (itemId)
            {
                _questItemLevels[itemId] = std::max(_questItemLevels[itemId], level);
            }
        }
    }
}

bool AhCatalog::IsForSale(ItemTemplate const* proto) const
{
    if (proto->Bonding == BIND_WHEN_PICKED_UP || proto->Bonding == BIND_QUEST_ITEM ||
        proto->Bonding == BIND_QUEST_ITEM1 || proto->HasFlag(ITEM_FLAG_CONJURED) ||
        proto->HasFlag(ITEM_FLAG_IS_BOUND_TO_ACCOUNT))
    {
        return false;
    }

    if (proto->RequiredLevel > _maxRequiredLevel || proto->ItemLevel > _maxItemLevel ||
        _ignoredItems.contains(proto->ItemId) || !RandomItemMgr::IsValidItem(proto))
    {
        return false;
    }

    if (_soldByVendor.contains(proto->ItemId) && !_alsoSoldByBots.contains(proto->ItemId))
    {
        return false;
    }

    return _obtainable.contains(proto->ItemId);
}

std::vector<std::string> AhCatalog::GetKinds(ItemTemplate const* proto) const
{
    switch (proto->Class)
    {
        case ITEM_CLASS_WEAPON:
        case ITEM_CLASS_ARMOR:
            return proto->ItemLevel > 1 ? std::vector<std::string>{"equip"} : std::vector<std::string>{};
        case ITEM_CLASS_QUIVER:
            return {"quiver"};
        case ITEM_CLASS_CONTAINER:
            return {"container"};
        case ITEM_CLASS_PROJECTILE:
            return {"projectile"};
        case ITEM_CLASS_RECIPE:
            return {"recipe"};
        case ITEM_CLASS_QUEST:
            return {"quest"};
        case ITEM_CLASS_GLYPH:
            return {"glyph"};
        case ITEM_CLASS_CONSUMABLE:
            switch (proto->SubClass)
            {
                case ITEM_SUBCLASS_POTION:
                case ITEM_SUBCLASS_ELIXIR:
                case ITEM_SUBCLASS_FLASK:
                    return {"consumables.alchemy"};
                case ITEM_SUBCLASS_SCROLL:
                case ITEM_SUBCLASS_ITEM_ENHANCEMENT:
                    return {"consumables.scroll"};
                case ITEM_SUBCLASS_FOOD:
                    return {"consumables.food"};
                case ITEM_SUBCLASS_BANDAGE:
                    return {"consumables.bandage"};
                case ITEM_SUBCLASS_CONSUMABLE_OTHER:
                    return {"consumables.enchant"};
                default:
                    return {};
            }
        case ITEM_CLASS_TRADE_GOODS:
        case ITEM_CLASS_GEM:
        case ITEM_CLASS_REAGENT:
        case ITEM_CLASS_MISC:
            break;
        default:
            return {};
    }

    std::vector<std::string> kinds;
    if (proto->Class == ITEM_CLASS_REAGENT)
    {
        kinds.push_back("reagent");
    }

    if (proto->Class == ITEM_CLASS_MISC && proto->SubClass == ITEM_SUBCLASS_JUNK_PET)
    {
        kinds.push_back("misc.pet");
    }

    // Not the boxes without a lock: a bag of gems is worth much more than its vendor price.
    if (proto->Class == ITEM_CLASS_MISC && proto->LockID && proto->HasFlag(ITEM_FLAG_HAS_LOOT))
    {
        kinds.push_back("misc.lockbox");
    }

    if (proto->Class == ITEM_CLASS_TRADE_GOODS &&
        (proto->SubClass == ITEM_SUBCLASS_PARTS || proto->SubClass == ITEM_SUBCLASS_DEVICES ||
         proto->SubClass == ITEM_SUBCLASS_EXPLOSIVES))
    {
        kinds.push_back("devices");
    }

    for (TradeSkill const& tradeSkill : _tradeSkills)
    {
        std::string const kind = std::string("trade.") + tradeSkill.name;
        if (tradeSkill.reagents.contains(proto->ItemId) ||
            (proto->Class == ITEM_CLASS_TRADE_GOODS && int32(proto->SubClass) == tradeSkill.gatheredSubClass))
        {
            kinds.push_back(kind);
        }
        else if (tradeSkill.products.contains(proto->ItemId))
        {
            kinds.push_back(kind + ".craft");
        }
    }

    return kinds;
}

AhCatalog::Categories const& AhCatalog::GetCategoriesOf(uint32 itemId) const
{
    static Categories const none;
    auto const itr = _categoriesOfItem.find(itemId);
    return itr != _categoriesOfItem.end() ? itr->second : none;
}

double AhCatalog::GetBasePrice(ItemTemplate const* proto) const
{
    // Some pets have no vendor price at all. The usual one is 25 silver, and how rare it is makes the difference.
    constexpr double PET_PRICE = 5000;
    if (proto->Class == ITEM_CLASS_MISC && proto->SubClass == ITEM_SUBCLASS_JUNK_PET)
    {
        return PET_PRICE;
    }

    // A vendor asks the price for a whole pack, such as 200 arrows.
    double const vendorPrice = double(proto->BuyPrice) / std::max(1u, proto->BuyCount);
    if (double const price = std::max<double>(proto->SellPrice, vendorPrice / 4); price > 0)
    {
        return price * 2;
    }

    uint32 level = std::max(proto->ItemLevel, proto->RequiredLevel);
    if (proto->Class == ITEM_CLASS_QUEST)
    {
        auto const itr = _questItemLevels.find(proto->ItemId);
        if (itr != _questItemLevels.end())
        {
            level = itr->second;
        }
    }

    return std::max(1.0, double(_defaultMinPrice) * level * level / 40);
}

// What players ask for one piece, by item level. The curves are from mod-ah-bot-plus (AdvancedPricing).
double AhCatalog::GetRawMaterialPrice(ItemTemplate const* proto) const
{
    constexpr uint32 BASE_PRICE = 850;
    constexpr std::array<double, 5> QUALITY_MULTIPLIERS = {0.8, 0.8, 2.16, 2.28, 1.89};
    if (proto->Class != ITEM_CLASS_TRADE_GOODS || proto->Quality >= QUALITY_MULTIPLIERS.size())
    {
        return 0;
    }

    // Not for a bar or a bolt of cloth: a vendor pays much more for it than for the ore or the cloth, so the curve
    // would make it several times as expensive as its materials. Alchemists change elementals into each other.
    if (proto->SubClass != ITEM_SUBCLASS_ELEMENTAL && _recipes.contains(proto->ItemId))
    {
        return 0;
    }

    auto const grow = [proto](double factor) { return std::log(1.0 + factor * proto->ItemLevel); };
    double curve = 0;
    switch (proto->SubClass)
    {
        case ITEM_SUBCLASS_CLOTH:
        {
            double const x = grow(1.0);
            curve = std::pow(x, 2.0) / (1.0 + 0.8 * x) + 0.001 * std::pow(x, 3.5) - 0.3;
            break;
        }
        case ITEM_SUBCLASS_HERB:
        {
            double const x = grow(5.0);
            curve = std::pow(x, 3.0) / (1.0 + 1.8 * x) - 4.2;
            break;
        }
        case ITEM_SUBCLASS_METAL_STONE:
        {
            double const x = grow(75.0);
            curve = std::pow(x, 3.0) / (1.0 + 7.0 * x) + 0.001 * std::pow(x, 3.5) - 5.2;
            break;
        }
        case ITEM_SUBCLASS_LEATHER:
        {
            double const x = grow(0.25);
            curve = std::pow(x, 0.15) / (1.0 + 2.0 * x) + 0.4 * std::pow(x, 3.0) - 0.2;
            break;
        }
        case ITEM_SUBCLASS_MEAT:
        {
            double const x = grow(0.5);
            curve = std::pow(x, 3.2) / (1.0 + 2.0 * x) + 0.05 * std::pow(x, 3.2) - 0.1;
            break;
        }
        case ITEM_SUBCLASS_ELEMENTAL:
            curve = 85.0 - proto->ItemLevel / 0.97;
            break;
        default:
            return 0;
    }

    return std::max(proto->SellPrice, BASE_PRICE) * QUALITY_MULTIPLIERS[proto->Quality] * (curve > 0 ? curve : 1.0);
}

double AhCatalog::GetPrice(ItemTemplate const* proto, double multiplier) const
{
    double price = GetRawMaterialPrice(proto);
    if (!price)
    {
        // The item level of gear goes up to 284, and this curve is made for levels up to 80.
        uint32 const level = proto->RequiredLevel ? proto->RequiredLevel : proto->ItemLevel;
        double const levelMultiplier = 0.5 + std::exp((0.1 + level) / 60) / 2;
        double const qualityMultiplier = std::sqrt(double(proto->Quality)) * _priceQualityMultiplier;
        price = GetBasePrice(proto) * GetRarityMultiplier(proto->ItemId) * levelMultiplier * qualityMultiplier;
    }

    price *= _priceMultiplier * multiplier;

    // Nobody sells for less than what a vendor pays, or than the materials cost.
    auto const materials = _materialCosts.find(proto->ItemId);
    return std::max({price, double(proto->SellPrice), materials != _materialCosts.end() ? materials->second : 0.0});
}

void AhCatalog::UpdateDemand()
{
    constexpr uint32 DEMAND_TIME = 5 * DAY;
    uint64 const period = GameTime::GetGameTime().count() / DEMAND_TIME;
    if (period == _demandPeriod)
    {
        return;
    }

    _demandPeriod = period;
    for (AhCategory& category : _categories)
    {
        category.demand = GetDemand(category.name, period);
    }

    CalculateMaterialCosts();
}

void AhCatalog::CalculateMaterialCosts()
{
    std::unordered_map<uint32, double> costs;
    std::unordered_map<uint32, double> costsWithDemand;
    _materialCosts.clear();
    _materialCostsWithDemand.clear();
    for (auto const& [itemId, recipes] : _recipes)
    {
        costs[itemId] = GetCost(itemId, 0, false);
        costsWithDemand[itemId] = GetCost(itemId, 0, true);
    }

    _materialCosts = std::move(costs);
    _materialCostsWithDemand = std::move(costsWithDemand);
}

double AhCatalog::GetCost(uint32 itemId, uint32 depth, bool withDemand) const
{
    constexpr uint32 MAX_DEPTH = 4;  // some items can be changed into each other

    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
    if (!proto)
    {
        return 0;
    }

    if (_soldByVendor.contains(itemId))
    {
        return double(proto->BuyPrice) / std::max(1u, proto->BuyCount);
    }

    // The cheapest one, for an item of more than one kind.
    double price = 0;
    if (withDemand)
    {
        for (AhCategory const* category : GetCategoriesOf(itemId))
        {
            double const categoryPrice = GetPriceWithDemand(proto, *category);
            if (!price || categoryPrice < price)
            {
                price = categoryPrice;
            }
        }
    }

    if (!price)
    {
        price = GetPrice(proto, 1);
    }

    auto const itr = _recipes.find(itemId);
    if (itr == _recipes.end() || depth >= MAX_DEPTH)
    {
        return price;
    }

    double cheapest = 0;
    for (Recipe const& recipe : itr->second)
    {
        double cost = 0;
        for (auto const& [reagent, count] : recipe.reagents)
        {
            cost += GetCost(reagent, depth + 1, withDemand) * count;
        }

        cost /= recipe.count;
        if (!cheapest || cost < cheapest)
        {
            cheapest = cost;
        }
    }

    return std::max(price, cheapest);
}

double AhCatalog::GetBuyPrice(ItemTemplate const* proto, AhCategory const& category) const
{
    return GetPrice(proto, category.buyMultiplier);
}

double AhCatalog::GetSellPrice(ItemTemplate const* proto, AhCategory const& category) const
{
    // Nobody makes something for less than what its materials cost today.
    auto const materials = _materialCostsWithDemand.find(proto->ItemId);
    return std::max(GetPriceWithDemand(proto, category),
                    materials != _materialCostsWithDemand.end() ? materials->second : 0.0);
}

double AhCatalog::GetPriceWithDemand(ItemTemplate const* proto, AhCategory const& category) const
{
    return GetPrice(proto, category.sellMultiplier * category.demand * 4 / 3);
}

double AhCatalog::GetRarityMultiplier(uint32 itemId) const
{
    double const chance = sRandomItemMgr.GetItemRarity(itemId);
    return chance < 0.001 ? 1.0 : 0.75 + std::exp((140 - chance) / 50) / 6;
}

double AhCatalog::GetDemand(std::string const& category, uint64 period)
{
    std::size_t const seed = std::hash<std::string>{}(category + std::to_string(period));
    uint32 const chance = seed % 100;
    double const demand = 1.0 + (seed / 100 % 101) / 100.0;  // 1 to 2
    if (chance < 50)
    {
        return demand;
    }

    return demand + (chance < 80 ? 1 : chance < 90 ? 2 : 3);
}

uint32 AhCatalog::GetMaxStack(ItemTemplate const* proto) const
{
    if (proto->Quality > ITEM_QUALITY_UNCOMMON)
    {
        return 1;
    }

    if (proto->Class == ITEM_CLASS_PROJECTILE)
    {
        return proto->GetMaxStackSize();
    }

    return std::max<uint32>(1, uint32(proto->GetMaxStackSize() / GetRarityMultiplier(proto->ItemId)));
}

uint32 AhCatalog::RoundPrice(double price)
{
    uint32 const copper = uint32(std::clamp<double>(price, 1, MAX_MONEY_AMOUNT));
    uint32 const step = copper < 100 ? 1 : copper < 10000 ? 100 : copper < 100000 ? 1000 : 10000;
    return copper / step * step;
}
