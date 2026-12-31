/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "LootStrategyValue.h"

#include <algorithm>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include "AiObjectContext.h"
#include "ItemUsageValue.h"
#include "LootObjectStack.h"
#include "Playerbots.h"
#include <typeinfo>

/// Takes what the bot can use, needs or can sell.
class NormalLootStrategy : public LootStrategy
{
public:
    /// Yes for everything with a use. All out of its own boxes.
    bool CanLoot(ItemTemplate const* proto, AiObjectContext* context) override
    {
        // Identify the source of loot, loot it if the source is an item in the bots inventory
        LootObject lootObject = AI_VALUE(LootObject, "loot target");
        ObjectGuid lootGuid = lootObject.guid;
        if (lootGuid.IsItem())
        {
            return true;
        }

        // Otherwise, continue with the normal loot logic
        std::ostringstream out;
        out << proto->ItemId;
        ItemUsage usage = AI_VALUE2(ItemUsage, "item usage", out.str());
        return usage != ITEM_USAGE_NONE;
    }

    /// Its name: "normal".
    std::string const GetName() override { return "normal"; }
};

/// Takes the same as "normal", and gray items.
class GrayLootStrategy : public NormalLootStrategy
{
public:
    /// Yes for everything with a use, and for gray items.
    bool CanLoot(ItemTemplate const* proto, AiObjectContext* context) override
    {
        return NormalLootStrategy::CanLoot(proto, context) || proto->Quality == ITEM_QUALITY_POOR;
    }

    /// Its name: "gray".
    std::string const GetName() override { return "gray"; }
};

/// Takes the same as "normal", and what can be disenchanted.
class DisenchantLootStrategy : public NormalLootStrategy
{
public:
    /// Yes for everything with a use, and for green or better gear.
    bool CanLoot(ItemTemplate const* proto, AiObjectContext* context) override
    {
        return NormalLootStrategy::CanLoot(proto, context) ||
               (proto->Quality >= ITEM_QUALITY_UNCOMMON && proto->Bonding != BIND_WHEN_PICKED_UP &&
                (proto->Class == ITEM_CLASS_ARMOR || proto->Class == ITEM_CLASS_WEAPON));
    }

    /// Its name: "disenchant".
    std::string const GetName() override { return "disenchant"; }
};

/// From cmangos: "ll equip,quest,skill,disenchant,use,vendor,trash", in any mix.
class CustomLootStrategy : public LootStrategy
{
public:
    /// `kinds`: the kinds that the player chose.
    explicit CustomLootStrategy(std::set<std::string> kinds) : _kinds(std::move(kinds)) {}

    /// The kinds that this strategy takes.
    static std::set<std::string> GetKinds(LootStrategy* strategy)
    {
        if (CustomLootStrategy* custom = dynamic_cast<CustomLootStrategy*>(strategy))
        {
            return custom->_kinds;
        }

        std::set<std::string> kinds(std::begin(KINDS), std::end(KINDS));
        // "normal" is the first one, and the others take more than that.
        if (typeid(*strategy) == typeid(NormalLootStrategy))
        {
            kinds.erase("trash");
        }

        return kinds;
    }

    /// nullptr when a word is unknown. "+trash" and "-vendor" only change that kind of the strategy that the bot has.
    static LootStrategy* Get(std::string const& text, LootStrategy* current = nullptr)
    {
        std::set<std::string> kinds;
        bool const isChange = current && (text.starts_with('+') || text.starts_with('-'));
        if (isChange)
        {
            kinds = GetKinds(current);
        }

        for (std::string kind : split(text, ','))
        {
            std::erase(kind, ' ');
            bool const isRemoved = isChange && kind.starts_with('-');
            if (isChange && (isRemoved || kind.starts_with('+')))
            {
                kind.erase(0, 1);
            }

            if (std::ranges::find(KINDS, kind) == std::end(KINDS))
            {
                return nullptr;
            }

            if (isRemoved)
            {
                kinds.erase(kind);
            }
            else
            {
                kinds.insert(kind);
            }
        }

        if (kinds.empty())
        {
            return nullptr;
        }

        // Bots on several maps can ask at the same time. There are not many mixes, and they stay.
        static std::mutex lock;
        static std::map<std::set<std::string>, std::unique_ptr<CustomLootStrategy>> strategies;
        std::lock_guard<std::mutex> guard(lock);
        std::unique_ptr<CustomLootStrategy>& strategy = strategies[kinds];
        if (!strategy)
        {
            strategy = std::make_unique<CustomLootStrategy>(kinds);
        }

        return strategy.get();
    }

    /// Yes for these kinds, and for what the player ordered. All out of its own boxes.
    bool CanLoot(ItemTemplate const* proto, AiObjectContext* context) override
    {
        if (AI_VALUE(LootObject, "loot target").guid.IsItem())
        {
            return true;
        }

        ItemUsage const usage = AI_VALUE2(ItemUsage, "item usage", std::to_string(proto->ItemId));
        return usage == ITEM_USAGE_AMMO || usage == ITEM_USAGE_FORCE_NEED || usage == ITEM_USAGE_FORCE_GREED ||
               _kinds.contains(GetKind(usage));
    }

    /// The kinds, with commas between them.
    std::string const GetName() override
    {
        std::string name;
        for (std::string const& kind : _kinds)
        {
            name += (name.empty() ? "" : ",") + kind;
        }

        return name;
    }

private:
    static constexpr char const* KINDS[] = {"equip", "quest", "skill", "disenchant", "use", "vendor", "trash"};

    /// The kind of an item, by what it is good for.
    static char const* GetKind(ItemUsage usage)
    {
        switch (usage)
        {
            case ITEM_USAGE_EQUIP:
            case ITEM_USAGE_REPLACE:
            case ITEM_USAGE_BROKEN_EQUIP:
                return "equip";
            case ITEM_USAGE_QUEST:
                return "quest";
            case ITEM_USAGE_SKILL:
                return "skill";
            case ITEM_USAGE_DISENCHANT:
                return "disenchant";
            case ITEM_USAGE_USE:
            case ITEM_USAGE_KEEP:
                return "use";
            case ITEM_USAGE_BAD_EQUIP:
            case ITEM_USAGE_VENDOR:
            case ITEM_USAGE_AH:
            case ITEM_USAGE_BROKEN_AH:
            case ITEM_USAGE_BANK:
                return "vendor";
            default:
                return "trash";
        }
    }

    std::set<std::string> _kinds;
};

/// Takes everything.
class AllLootStrategy : public LootStrategy
{
public:
    /// Yes.
    bool CanLoot(ItemTemplate const* /*proto*/, AiObjectContext* /*context*/) override { return true; }

    /// Its name: "all".
    std::string const GetName() override { return "all"; }
};

LootStrategyValue::~LootStrategyValue()
{
    // delete defaultValue;
}

LootStrategy* LootStrategyValue::normal = new NormalLootStrategy();
LootStrategy* LootStrategyValue::gray = new GrayLootStrategy();
LootStrategy* LootStrategyValue::disenchant = new DisenchantLootStrategy();
LootStrategy* LootStrategyValue::all = new AllLootStrategy();

LootStrategy* LootStrategyValue::instance(std::string const strategy)
{
    if (strategy == "*" || strategy == "all")
    {
        return all;
    }

    if (strategy == "g" || strategy == "gray")
    {
        return gray;
    }

    if (strategy == "d" || strategy == "e" || strategy == "disenchant" || strategy == "enchant")
    {
        return disenchant;
    }

    LootStrategy* custom = CustomLootStrategy::Get(strategy);
    return custom ? custom : normal;
}

LootStrategy* LootStrategyValue::Change(LootStrategy* current, std::string const& text)
{
    return CustomLootStrategy::Get(text, current);
}

std::string const LootStrategyValue::Save()
{
    return value ? value->GetName() : "?";
}

bool LootStrategyValue::Load(std::string const text)
{
    value = LootStrategyValue::instance(text);
    return true;
}
