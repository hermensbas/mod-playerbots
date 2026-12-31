/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_EQUIPACTION_H
#define PLAYERBOTS_EQUIPACTION_H

#include "ChatHelper.h"
#include "InventoryAction.h"
#include "Item.h"

class FindItemVisitor;
class Item;
class PlayerbotAI;

/// The order "e": the bot puts something on.
class EquipAction : public InventoryAction
{
public:
    EquipAction(PlayerbotAI* botAI, std::string const name = "equip") : InventoryAction(botAI, name) {}

    bool Execute(Event event) override;
    // `isOrder`: also what is not better than what the bot wears.
    void EquipItems(ItemIds ids, bool isOrder = false);
    ItemIds SelectInventoryItemsToEquip();

private:
    void TellItems();
    // Items by a part of their name: the best ones, one for each place.
    void EquipByName(std::string const& name, uint8 slot);
    void EquipInSlot(Item* item, uint8 slot);
    uint8 GetSmallestBagSlot();
    // `ordered`: what the bot has to wear now, or nullptr when it takes only what is better.
    void EquipItem(FindItemVisitor* visitor, ItemIds const* ordered);
    void EquipItem(Item* item, ItemIds const* ordered);
    // The place for an ordered item. Of two places the empty one, then the one without an ordered item, then the worse.
    uint8 ChooseSlot(Item* item, ItemIds const& ordered);
    // 0 for an empty place and for a broken item.
    float GetWornScore(uint8 slot);
};

/// The bot puts on what it has just got, when that is better.
class EquipUpgradesPacketAction : public EquipAction
{
public:
    explicit EquipUpgradesPacketAction(PlayerbotAI* botAI, std::string const name = "equip upgrades packet action")
        : EquipAction(botAI, name)
    {
    }

    bool Execute(Event event) override;
};

/// The bot puts on everything in its bags that is better.
class EquipUpgradeAction : public EquipAction
{
public:
    explicit EquipUpgradeAction(PlayerbotAI* botAI, std::string const name = "equip upgrade") : EquipAction(botAI, name)
    {
    }

    bool Execute(Event event) override;
};

/// Takes the best ammunition of the bags that fits the weapon. With the cheat "item" a hunter gets some if it has none.
class EquipAmmoAction : public InventoryAction
{
public:
    explicit EquipAmmoAction(PlayerbotAI* botAI) : InventoryAction(botAI, "equip ammo") {}
    bool Execute(Event event) override;
};

#endif
