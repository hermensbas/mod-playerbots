/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ITEMUSAGEVALUE_H
#define PLAYERBOTS_ITEMUSAGEVALUE_H

#include <map>

#include "NamedObjectContext.h"
#include "Value.h"

class Bag;
class Item;
class Player;
class PlayerbotAI;
class SpellInfo;

struct ItemTemplate;
/// An item, and its suffix such as "of the Bear".
struct ParsedItemUsage
{
    uint32 itemId = 0;
    int32 randomPropertyId = 0;
};
enum ItemUsage : uint32
{
    ITEM_USAGE_NONE = 0,
    ITEM_USAGE_EQUIP = 1,
    ITEM_USAGE_REPLACE = 2,
    ITEM_USAGE_BAD_EQUIP = 3,
    ITEM_USAGE_BROKEN_EQUIP = 4,
    ITEM_USAGE_QUEST = 5,
    ITEM_USAGE_SKILL = 6,
    ITEM_USAGE_USE = 7,
    // For the auction house, after a repair
    ITEM_USAGE_BROKEN_AH = 8,
    ITEM_USAGE_DISENCHANT = 9,
    ITEM_USAGE_AH = 10,
    ITEM_USAGE_KEEP = 11,
    ITEM_USAGE_VENDOR = 12,
    ITEM_USAGE_AMMO = 13,
    // The player said so ("keep need", "keep greed")
    ITEM_USAGE_FORCE_NEED = 14,
    ITEM_USAGE_FORCE_GREED = 15,
    // Of no use now, but later: gear of a higher level, and materials of a profession. It goes to the bank.
    ITEM_USAGE_BANK = 16
};

// What the player wants the bot to do with an item (ForceItemUsage of cmangos).
enum class ItemOrder : uint32
{
    None = 0,
    // Never sell or destroy it. It can still wear it.
    Keep = 1,
    // Wear it, also when something else is better.
    Equip = 2,
    Greed = 3,
    Need = 4,
    // Never sell, destroy or wear it.
    Bag = 5
};
using ItemOrders = std::map<uint32, ItemOrder>;

/// What an item is good for: to wear, to use, for a quest, to sell.
class ItemUsageValue : public CalculatedValue<ItemUsage>, public Qualified
{
public:
    /// Its name is "item usage", unless a class that builds on it gives another one.
    ItemUsageValue(PlayerbotAI* botAI, std::string const name = "item usage") : CalculatedValue<ItemUsage>(botAI, name)
    {
    }

    /// Asks one question after the other: a quest, to wear, to use, a material, to sell.
    ItemUsage Calculate() override;

protected:
    /// Is it better than what the bot wears? The answer says how much.
    ItemUsage QueryItemUsageForEquip(ItemTemplate const* proto, int32 randomPropertyId = 0);
    /// Is this ammunition that the bot needs?
    ItemUsage QueryItemUsageForAmmo(ItemTemplate const* proto);
    /// Is this a better quiver or pouch for the weapon of a hunter?
    ItemUsage QueryItemUsageForQuiver(ItemTemplate const* proto);
    /// Reads "item" or "item,random property".
    ParsedItemUsage GetItemIdFromQualifier();

private:
    /// How many slots its smallest bag has, 0 = there is a free place for a bag.
    uint32 GetSmallestBagSize();
    /// Does a quest in the log of this player need this item?
    bool IsItemUsefulForQuest(Player* player, ItemTemplate const* proto);
    /// Does the item start a quest that this player can still do?
    bool IsStartQuestItemUsefulFor(Player* player, ItemTemplate const* proto);
    /// Is this a tool that a profession of the bot needs?
    bool IsItemNeededForSkill(ItemTemplate const* proto);
    /// Can the bot use this for one of its professions?
    bool IsItemUsefulForSkill(ItemTemplate const* proto);
    /** True for herbs that the bot can mill, and for ore that it can prospect. */
    bool IsToMillOrProspect(ItemTemplate const* proto) const;
    /// Does a spell of its class use this up?
    bool IsItemNeededForClassSpell(ItemTemplate const* proto);
    /** True for temporary weapon enhancements (stones, oils, poisons). */
    bool IsTemporaryWeaponEnchantment(ItemTemplate const* proto);
    /// What the player ordered for this item, or none.
    ItemOrder GetOrder(uint32 itemId);
    /** EQUIP for a mount that is faster than those of the bot. */
    ItemUsage QueryItemUsageForMount(ItemTemplate const* proto);
    /** For what the bot does not need: the auction house, a vendor, or nothing. */
    ItemUsage QueryItemUsageForSale(ItemTemplate const* proto);
    /** True if this kind of item is worth more than what a vendor pays. */
    static bool IsKindForAuction(ItemTemplate const* proto);
    /// Is this something good to wear in the next levels?
    bool IsItemUsefulForFutureEquip(ItemTemplate const* proto);
    /// Is this a material that one of its professions needs later?
    bool IsItemUsefulForFutureCraft(ItemTemplate const* proto);
    /// Has the bot all other things that this spell uses up?
    bool HasItemsNeededForSpell(uint32 spellId, ItemTemplate const* proto);
    /// The item of this kind that is nearly used up, or nullptr.
    Item* CurrentItem(ItemTemplate const* proto);
    /// How many stacks of this item the bot has.
    float CurrentStacks(ItemTemplate const* proto);
    /// How many stacks the bot has of better items of this kind.
    float BetterStacks(ItemTemplate const* proto, std::string const usageType = "");

public:
    /// Does the bot need this for a spell that is of use to it now?
    bool IsItemNeededForUsefullSpell(ItemTemplate const* proto, bool checkAllReagents = false);
    /** True if this poison is the highest item level of its family (use-spell SpellFamilyFlags). */
    bool IsBestPoison(ItemTemplate const* proto);

    /// The quiver or pouch that it wears, or nullptr.
    static Bag* GetEquippedQuiver(Player* bot);
    /// The spells of this bot that use this item up.
    static std::vector<uint32> SpellsUsingItem(uint32 itemId, Player* bot);
    /** True for any spell with a spell family, and one without (Inferno) in the skill line of a class. */
    static bool IsClassSpell(SpellInfo const* spellInfo);
    /// Does the skill still go up with this spell?
    static bool SpellGivesSkillUp(uint32 spellId, Player* bot);
    /**
     * As in cmangos: with the cheat "item" a random bot does not buy potions, food, ammo, reagents and materials. It
     * gets them at a refresh, or does not need them. Recipes it still buys.
     */
    static bool IsFreeSupply(PlayerbotAI* botAI, ItemTemplate const* proto, ItemUsage usage);
    /// The spell that a recipe teaches, or 0.
    static uint32 GetRecipeSpell(ItemTemplate const* proto);

    /** What a bot asks a player for one piece, in copper. */
    static double GetSellPrice(Player* bot, ItemTemplate const* proto);
    /** What a bot pays a player for one piece. Never so much that somebody can earn money with things of a vendor or of
     * the auction house. */
    static double GetBuyPrice(Player* bot, ItemTemplate const* proto);
    /// What a bot pays a player for an item with this use. What a random bot only sells again is worth no more to it
    /// than a vendor pays.
    static double GetOffer(Player* bot, ItemTemplate const* proto, ItemUsage usage);

    /** The spell of the mount that the item teaches, or nullptr. */
    static SpellInfo const* GetMountSpell(ItemTemplate const* proto);

    /// The kind of a consumable, such as "food" or "healing potion". Empty when it is another one.
    static std::string const GetConsumableType(ItemTemplate const* proto, bool hasMana);
};

/// Whether an item is better than what the bot wears.
class ItemUpgradeValue : public ItemUsageValue
{
public:
    /// Its name is "item upgrade", unless a class that builds on it gives another one.
    ItemUpgradeValue(PlayerbotAI* botAI, std::string const name = "item upgrade") : ItemUsageValue(botAI, name) {}

    /// Only looks whether it is better to wear.
    ItemUsage Calculate() override;
};

#endif
