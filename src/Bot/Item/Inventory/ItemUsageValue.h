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
    ItemUsageValue(PlayerbotAI* botAI, std::string const name = "item usage") : CalculatedValue<ItemUsage>(botAI, name)
    {
    }

    ItemUsage Calculate() override;

protected:
    ItemUsage QueryItemUsageForEquip(ItemTemplate const* proto, int32 randomPropertyId = 0);
    ItemUsage QueryItemUsageForAmmo(ItemTemplate const* proto);
    ItemUsage QueryItemUsageForQuiver(ItemTemplate const* proto);
    ParsedItemUsage GetItemIdFromQualifier();

private:
    uint32 GetSmallestBagSize();
    bool IsItemUsefulForQuest(Player* player, ItemTemplate const* proto);
    bool IsStartQuestItemUsefulFor(Player* player, ItemTemplate const* proto);
    bool IsItemNeededForSkill(ItemTemplate const* proto);
    bool IsItemUsefulForSkill(ItemTemplate const* proto);
    /** True for herbs that the bot can mill, and for ore that it can prospect. */
    bool IsToMillOrProspect(ItemTemplate const* proto) const;
    bool IsItemNeededForClassSpell(ItemTemplate const* proto);
    /** True for temporary weapon enhancements (stones, oils, poisons). */
    bool IsTemporaryWeaponEnchantment(ItemTemplate const* proto);
    ItemOrder GetOrder(uint32 itemId);
    /** EQUIP for a mount that is faster than those of the bot. */
    ItemUsage QueryItemUsageForMount(ItemTemplate const* proto);
    /** For what the bot does not need: the auction house, a vendor, or nothing. */
    ItemUsage QueryItemUsageForSale(ItemTemplate const* proto);
    /** True if this kind of item is worth more than what a vendor pays. */
    static bool IsKindForAuction(ItemTemplate const* proto);
    bool IsItemUsefulForFutureEquip(ItemTemplate const* proto);
    bool IsItemUsefulForFutureCraft(ItemTemplate const* proto);
    bool HasItemsNeededForSpell(uint32 spellId, ItemTemplate const* proto);
    Item* CurrentItem(ItemTemplate const* proto);
    float CurrentStacks(ItemTemplate const* proto);
    float BetterStacks(ItemTemplate const* proto, std::string const usageType = "");

public:
    bool IsItemNeededForUsefullSpell(ItemTemplate const* proto, bool checkAllReagents = false);
    /** True if this poison is the highest item level of its family (use-spell SpellFamilyFlags). */
    bool IsBestPoison(ItemTemplate const* proto);

    static Bag* GetEquippedQuiver(Player* bot);
    static std::vector<uint32> SpellsUsingItem(uint32 itemId, Player* bot);
    /** True for any spell with a spell family, and one without (Inferno) in the skill line of a class. */
    static bool IsClassSpell(SpellInfo const* spellInfo);
    static bool SpellGivesSkillUp(uint32 spellId, Player* bot);
    /**
     * As in cmangos: with the cheat "item" a random bot does not buy potions, food, ammo, reagents and materials. It
     * gets them at a refresh, or does not need them. Recipes it still buys.
     */
    static bool IsFreeSupply(PlayerbotAI* botAI, ItemTemplate const* proto, ItemUsage usage);
    // The spell that a recipe teaches, or 0.
    static uint32 GetRecipeSpell(ItemTemplate const* proto);

    /** What a bot asks a player for one piece, in copper. */
    static double GetSellPrice(Player* bot, ItemTemplate const* proto);
    /** What a bot pays a player for one piece. Never so much that somebody can earn money with things of a vendor or of
     * the auction house. */
    static double GetBuyPrice(Player* bot, ItemTemplate const* proto);
    // What a bot pays a player for an item with this use. What a random bot only sells again is worth no more to it
    // than a vendor pays.
    static double GetOffer(Player* bot, ItemTemplate const* proto, ItemUsage usage);

    /** The spell of the mount that the item teaches, or nullptr. */
    static SpellInfo const* GetMountSpell(ItemTemplate const* proto);

    static std::string const GetConsumableType(ItemTemplate const* proto, bool hasMana);
};

/// Whether an item is better than what the bot wears.
class ItemUpgradeValue : public ItemUsageValue
{
public:
    ItemUpgradeValue(PlayerbotAI* botAI, std::string const name = "item upgrade") : ItemUsageValue(botAI, name) {}

    ItemUsage Calculate() override;
};

#endif
