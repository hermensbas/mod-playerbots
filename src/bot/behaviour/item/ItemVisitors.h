/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ITEMVISITORS_H
#define PLAYERBOTS_ITEMVISITORS_H

#include "ChatHelper.h"
#include "Common.h"
#include "Item.h"
#include "ItemUsageValue.h"

class AiObjectContext;
class Player;

/// Finds a text in another one, in any case. nullptr when it is not there.
char* strstri(char const* str1, char const* str2);

enum IterateItemsMask : uint32
{
    ITERATE_ITEMS_IN_BAGS = 1,
    ITERATE_ITEMS_IN_EQUIP = 2,
    ITERATE_ITEMS_IN_BANK = 4,
    ITERATE_ALL_ITEMS = 255
};

/// The base for looking at each item of a bot, one after the other.
class IterateItemsVisitor
{
public:
    /// Nothing seen yet.
    IterateItemsVisitor() {}

    /// Looks at one item.
    /// @return false to stop
    virtual bool Visit(Item* item) = 0;
};

/// Collects the items that fit.
class FindItemVisitor : public IterateItemsVisitor
{
public:
    /// Nothing found yet.
    FindItemVisitor() : IterateItemsVisitor(), result() {}

    /// Keeps the item when it fits.
    bool Visit(Item* item) override
    {
        if (!Accept(item->GetTemplate()))
        {
            return true;
        }

        result.push_back(item);
        return true;
    }

    /// The items that it found.
    std::vector<Item*>& GetResult() { return result; }

protected:
    /// Does this item fit?
    virtual bool Accept(ItemTemplate const* proto) = 0;

private:
    std::vector<Item*> result;
};

/// Collects the items that fit, and that the bot can use.
class FindUsableItemVisitor : public FindItemVisitor
{
public:
    /// `bot`: who should use the items.
    FindUsableItemVisitor(Player* bot) : FindItemVisitor(), bot(bot) {}

    /// Keeps the item when it fits and the bot can use it.
    bool Visit(Item* item) override;

private:
    Player* bot;
};

/// Is there a relic of this kind?
class HasRelicBySubclassVisitor : public IterateItemsVisitor
{
public:
    /// `subClass`: the kind of relic.
    HasRelicBySubclassVisitor(uint32 subClass) : subClass(subClass) {}

    /// Looks whether this is one.
    bool Visit(Item* item) override
    {
        ItemTemplate const* proto = item->GetTemplate();
        if (proto && proto->InventoryType == INVTYPE_RELIC && proto->SubClass == subClass)
        {
            found = true;
            return false;
        }

        return true;
    }

    bool found = false;

private:
    uint32 subClass;
};

/// Collects items of this quality.
class FindItemsByQualityVisitor : public IterateItemsVisitor
{
public:
    /// `count`: not more than this many.
    FindItemsByQualityVisitor(uint32 quality, uint32 count) : IterateItemsVisitor(), quality(quality), count(count) {}

    /// Keeps the item when it has this quality.
    bool Visit(Item* item) override
    {
        if (item->GetTemplate()->Quality != quality)
        {
            return true;
        }

        if (result.size() >= (size_t)count)
        {
            return false;
        }

        result.push_back(item);
        return true;
    }

    /// The items that it found.
    std::vector<Item*>& GetResult() { return result; }

private:
    uint32 quality;
    uint32 count;
    std::vector<Item*> result;
};

/// Collects items of this quality that the bot can give away.
class FindItemsToTradeByQualityVisitor : public FindItemsByQualityVisitor
{
public:
    /// `count`: not more than this many.
    FindItemsToTradeByQualityVisitor(uint32 quality, uint32 count) : FindItemsByQualityVisitor(quality, count) {}

    /// Keeps the item when it has this quality and is not soulbound.
    bool Visit(Item* item) override
    {
        if (item->IsSoulBound())
        {
            return true;
        }

        return FindItemsByQualityVisitor::Visit(item);
    }
};

/// Collects items of this kind that the bot can give away.
class FindItemsToTradeByClassVisitor : public IterateItemsVisitor
{
public:
    /// `count`: not more than this many.
    FindItemsToTradeByClassVisitor(uint32 itemClass, uint32 itemSubClass, uint32 count)
        : IterateItemsVisitor(), itemClass(itemClass), itemSubClass(itemSubClass), count(count)
    {
    }  // reorder args - whipowill

    /// Keeps the item when it is of this kind and not soulbound.
    bool Visit(Item* item) override
    {
        if (item->IsSoulBound())
        {
            return true;
        }

        // Some gray junk (e.g. "NPC Equip", deprecated items) is flagged as trade goods in
        // Blizzard data; a category match should not pick it up. Use "gray" for those instead.
        if (item->GetTemplate()->Quality == ITEM_QUALITY_POOR)
        {
            return true;
        }

        if (item->GetTemplate()->Class != itemClass || item->GetTemplate()->SubClass != itemSubClass)
        {
            return true;
        }

        if (result.size() >= (size_t)count)
        {
            return false;
        }

        result.push_back(item);
        return true;
    }

    /// The items that it found.
    std::vector<Item*>& GetResult() { return result; }

private:
    uint32 itemClass;
    uint32 itemSubClass;
    uint32 count;
    std::vector<Item*> result;
};

/// "materials" aggregates the gatherable/craftable trade-goods subclasses that have dedicated
/// keywords (cloth, leather, metal/stone, meat, herb, elemental, enchanting). It deliberately
/// excludes parts/explosives/devices/jewelcrafting and enchant vellums, and skips gray junk,
/// so it maps to what a player means by "crafting materials".
class FindTradeMaterialsVisitor : public IterateItemsVisitor
{
public:
    /// `count`: not more than this many.
    FindTradeMaterialsVisitor(uint32 count) : IterateItemsVisitor(), count(count) {}

    /// Keeps the item when it is a material and not soulbound.
    bool Visit(Item* item) override
    {
        if (item->IsSoulBound())
        {
            return true;
        }

        ItemTemplate const* proto = item->GetTemplate();
        if (proto->Class != ITEM_CLASS_TRADE_GOODS || proto->Quality == ITEM_QUALITY_POOR)
        {
            return true;
        }

        switch (proto->SubClass)
        {
            case ITEM_SUBCLASS_CLOTH:
            case ITEM_SUBCLASS_LEATHER:
            case ITEM_SUBCLASS_METAL_STONE:
            case ITEM_SUBCLASS_MEAT:
            case ITEM_SUBCLASS_HERB:
            case ITEM_SUBCLASS_ELEMENTAL:
            case ITEM_SUBCLASS_ENCHANTING:
                break;
            default:
                return true;
        }

        if (result.size() >= (size_t)count)
        {
            return false;
        }

        result.push_back(item);
        return true;
    }

    /// The items that it found.
    std::vector<Item*>& GetResult() { return result; }

private:
    uint32 count;
    std::vector<Item*> result;
};

/// Counts one item.
class QueryItemCountVisitor : public IterateItemsVisitor
{
public:
    /// `itemId`: which item to count.
    QueryItemCountVisitor(uint32 itemId) : count(0), itemId(itemId) {}

    /// Adds the stack when it is this item.
    bool Visit(Item* item) override
    {
        if (item->GetTemplate()->ItemId == itemId)
        {
            count += item->GetCount();
        }

        return true;
    }

    /// How many there are.
    uint32 GetCount() { return count; }

protected:
    uint32 count;
    uint32 itemId;
};

/// Counts the items with this word in their name.
class QueryNamedItemCountVisitor : public QueryItemCountVisitor
{
public:
    /// The one with this name.
    QueryNamedItemCountVisitor(std::string const name) : QueryItemCountVisitor(0), name(name) {}

    /// Adds the stack when the word is in its name.
    bool Visit(Item* item) override
    {
        ItemTemplate const* proto = item->GetTemplate();
        if (proto && proto->Name1.c_str() && strstri(proto->Name1.c_str(), name.c_str()))
        {
            count += item->GetCount();
        }

        return true;
    }

private:
    std::string const name;
};

/// Collects the items with this word in their name.
class FindNamedItemVisitor : public FindItemVisitor
{
public:
    /// `name`: the word to look for.
    FindNamedItemVisitor([[maybe_unused]] Player* bot, std::string const name) : FindItemVisitor(), name(name) {}

    /// Is the word in its name?
    bool Accept(ItemTemplate const* proto) override
    {
        return proto && proto->Name1.c_str() && strstri(proto->Name1.c_str(), name.c_str());
    }

private:
    std::string const name;
};

/// Collects one item.
class FindItemByIdVisitor : public FindItemVisitor
{
public:
    /// `id`: the number of the item.
    FindItemByIdVisitor(uint32 id) : FindItemVisitor(), id(id) {}

    /// Is it this item?
    bool Accept(ItemTemplate const* proto) override { return proto->ItemId == id; }

private:
    uint32 id;
};

/// Collects these items.
class FindItemByIdsVisitor : public FindItemVisitor
{
public:
    /// `ids`: the numbers of the items.
    FindItemByIdsVisitor(ItemIds ids) : FindItemVisitor(), ids(ids) {}

    /// Is it one of these?
    bool Accept(ItemTemplate const* proto) override { return ids.find(proto->ItemId) != ids.end(); }

private:
    ItemIds ids;
};

/// Counts how many there are of each item.
class ListItemsVisitor : public IterateItemsVisitor
{
public:
    /// Nothing counted yet.
    ListItemsVisitor() : IterateItemsVisitor() {}

    std::map<uint32, uint32> items;

    /// Adds the stack.
    bool Visit(Item* item) override
    {
        uint32 id = item->GetTemplate()->ItemId;

        if (items.find(id) == items.end())
        {
            items[id] = 0;
        }

        items[id] += item->GetCount();
        return true;
    }
};

/// Collects all items.
class CollectItemsVisitor : public IterateItemsVisitor
{
public:
    /// Nothing collected yet.
    CollectItemsVisitor() : IterateItemsVisitor() {}

    std::vector<Item*> items;

    /// Keeps every item.
    bool Visit(Item* item) override
    {
        items.push_back(item);
        return true;
    }
};

/// Counts the items of each quality.
class ItemCountByQuality : public IterateItemsVisitor
{
public:
    /// Nothing counted yet.
    ItemCountByQuality() : IterateItemsVisitor()
    {
        for (uint32 i = 0; i < MAX_ITEM_QUALITY; ++i)
        {
            count[i] = 0;
        }
    }

    /// Counts the item.
    bool Visit(Item* item) override
    {
        ++count[item->GetTemplate()->Quality];
        return true;
    }

public:
    std::map<uint32, uint32> count;
};

/// Collects potions with this effect.
class FindPotionVisitor : public FindUsableItemVisitor
{
public:
    /// `effectId`: the effect of its spell, such as a heal.
    FindPotionVisitor(Player* bot, uint32 effectId) : FindUsableItemVisitor(bot), effectId(effectId) {}

    /// Is it a potion or a flask with this effect?
    bool Accept(ItemTemplate const* proto) override;

private:
    uint32 effectId;
};

/// Collects food or drinks.
class FindFoodVisitor : public FindUsableItemVisitor
{
public:
    /// `spellCategory`: 11 = food, 59 = drinks. `conjured`: only what a mage made.
    FindFoodVisitor(Player* bot, uint32 spellCategory, bool conjured = false)
        : FindUsableItemVisitor(bot), spellCategory(spellCategory), conjured(conjured)
    {
    }

    /// Is it food or a drink of this kind?
    bool Accept(ItemTemplate const* proto) override
    {
        return proto->Class == ITEM_CLASS_CONSUMABLE &&
               (proto->SubClass == ITEM_SUBCLASS_CONSUMABLE || proto->SubClass == ITEM_SUBCLASS_FOOD) &&
               proto->Spells[0].SpellCategory == spellCategory && (!conjured || proto->IsConjuredConsumable());
    }

private:
    uint32 spellCategory;
    bool conjured;
};

/// Collects mounts.
class FindMountVisitor : public FindUsableItemVisitor
{
public:
    /// `bot`: who should ride it.
    FindMountVisitor(Player* bot) : FindUsableItemVisitor(bot) {}

    /// Does it give a mount?
    bool Accept(ItemTemplate const* proto) override;
};

/// Collects small pets.
class FindPetVisitor : public FindUsableItemVisitor
{
public:
    /// `bot`: who should use it.
    FindPetVisitor(Player* bot) : FindUsableItemVisitor(bot) {}

    /// Does it call a small pet?
    bool Accept(ItemTemplate const* proto) override;
};

/// Collects ammunition for this weapon.
class FindAmmoVisitor : public FindUsableItemVisitor
{
public:
    /// `weaponType`: the kind of the weapon.
    FindAmmoVisitor(Player* bot, uint32 weaponType) : FindUsableItemVisitor(bot), weaponType(weaponType) {}

    /// Is it an arrow for a bow or a crossbow, or a bullet for a gun?
    bool Accept(ItemTemplate const* proto) override
    {
        if (proto->Class == ITEM_CLASS_PROJECTILE)
        {
            uint32 subClass = 0;
            switch (weaponType)
            {
                case ITEM_SUBCLASS_WEAPON_GUN:
                    subClass = ITEM_SUBCLASS_BULLET;
                    break;
                case ITEM_SUBCLASS_WEAPON_BOW:
                case ITEM_SUBCLASS_WEAPON_CROSSBOW:
                    subClass = ITEM_SUBCLASS_ARROW;
                    break;
            }

            if (!subClass)
            {
                return false;
            }

            if (proto->SubClass == subClass)
            {
                return true;
            }
        }

        return false;
    }

private:
    uint32 weaponType;
};

/// Collects items of quests.
class FindQuestItemVisitor : public FindUsableItemVisitor
{
public:
    /// `bot`: who should use the items.
    FindQuestItemVisitor(Player* bot) : FindUsableItemVisitor(bot) {}

    /// Is it for a quest?
    bool Accept(ItemTemplate const* proto) override
    {
        if (proto->Class == ITEM_CLASS_QUEST)
        {
            return true;
        }
        return false;
    }
};

/// Quest-starting items are not always ITEM_CLASS_QUEST (misc, consumable, armor, ... items
/// carry StartQuest too), so match on the field itself instead of on the class.
class FindStartQuestItemVisitor : public FindUsableItemVisitor
{
public:
    /// `bot`: who should use the items.
    FindStartQuestItemVisitor(Player* bot) : FindUsableItemVisitor(bot) {}

    /// Runs on every item the bot receives: the cheap StartQuest check comes before CanUseItem.
    bool Visit(Item* item) override;
    /// Does it start a quest?
    bool Accept(ItemTemplate const* proto) override { return proto->StartQuest != 0; }
};

/// Collects recipes for this profession.
class FindRecipeVisitor : public FindUsableItemVisitor
{
public:
    /// `skill`: only for this profession, SKILL_NONE = for all.
    FindRecipeVisitor(Player* bot, SkillType skill = SKILL_NONE) : FindUsableItemVisitor(bot), skill(skill) {};

    /// Is it a recipe for this profession?
    bool Accept(ItemTemplate const* proto) override
    {
        if (proto->Class == ITEM_CLASS_RECIPE)
        {
            if (skill == SKILL_NONE)
            {
                return true;
            }

            switch (proto->SubClass)
            {
                case ITEM_SUBCLASS_LEATHERWORKING_PATTERN:
                    return skill == SKILL_LEATHERWORKING;
                case ITEM_SUBCLASS_TAILORING_PATTERN:
                    return skill == SKILL_TAILORING;
                case ITEM_SUBCLASS_ENGINEERING_SCHEMATIC:
                    return skill == SKILL_ENGINEERING;
                case ITEM_SUBCLASS_BLACKSMITHING:
                    return skill == SKILL_BLACKSMITHING;
                case ITEM_SUBCLASS_COOKING_RECIPE:
                    return skill == SKILL_COOKING;
                case ITEM_SUBCLASS_ALCHEMY_RECIPE:
                    return skill == SKILL_ALCHEMY;
                case ITEM_SUBCLASS_FIRST_AID_MANUAL:
                    return skill == SKILL_FIRST_AID;
                case ITEM_SUBCLASS_ENCHANTING_FORMULA:
                    return skill == SKILL_ENCHANTING;
                case ITEM_SUBCLASS_FISHING_MANUAL:
                    return skill == SKILL_FISHING;
            }
        }

        return false;
    }

private:
    SkillType skill;
};

/// Matches any recipe in the bags regardless of whether the bot can learn it.
/// FindRecipeVisitor filters through CanUseItem (FindUsableItemVisitor), so it only
/// returns recipes for the bot's own professions/skill level. This variant matches
/// every recipe, which is what "recipe" trades/deposits are expected to move.
class FindAnyRecipeVisitor : public FindItemVisitor
{
public:
    /// Nothing found yet.
    FindAnyRecipeVisitor() : FindItemVisitor() {}

    /// Is it a recipe?
    bool Accept(ItemTemplate const* proto) override { return proto->Class == ITEM_CLASS_RECIPE; }
};

/// Also what the bot cannot use itself: it sells that, or keeps it in its bank.
class FindItemUsageVisitor : public FindItemVisitor
{
public:
    /// `usage`: what the item must be good for.
    FindItemUsageVisitor(Player* bot, ItemUsage usage = ITEM_USAGE_NONE);

    /// With the stats of its suffix, "of the Bear".
    bool Visit(Item* item) override;
    /// Is it good for that?
    bool Accept(ItemTemplate const* proto) override;

private:
    AiObjectContext* context;
    ItemUsage usage;
};

/// Collects the items with this word in their name that the bot can use.
class FindUsableNamedItemVisitor : public FindUsableItemVisitor
{
public:
    /// `name`: the word to look for.
    FindUsableNamedItemVisitor(Player* bot, std::string name) : FindUsableItemVisitor(bot), name(name) {}

    /// Is the word in its name?
    bool Accept(ItemTemplate const* proto) override;

private:
    std::string name;
};
#endif
