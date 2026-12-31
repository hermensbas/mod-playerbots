/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BUYACTION_H
#define PLAYERBOTS_BUYACTION_H

#include "InventoryAction.h"

class FindItemVisitor;
class ObjectGuid;
class Item;
class Player;
class PlayerbotAI;

struct ItemTemplate;
struct VendorItem;
struct VendorItemData;
class Creature;

/// The order "b": the bot buys from a vendor.
class BuyAction : public InventoryAction
{
public:
    /// The action "buy" of a bot.
    BuyAction(PlayerbotAI* botAI) : InventoryAction(botAI, "buy") {}

    /// Buys what the player says, or all that the bot needs.
    bool Execute(Event event) override;

private:
    /// Buys one item, or a stack of it.
    bool BuyItem(VendorItemData const* tItems, ObjectGuid vendorguid, ItemTemplate const* proto);
    /// Buys what the bot still needs to make something for its guild.
    void BuyForGuild(Creature* vendor);
    /** True if the vendor has stock and the bot can pay the extended cost; gold is checked by the core. */
    bool CanAfford(VendorItem const* tItem, ItemTemplate const* proto, Creature* vendor) const;
    /// Puts the items that the visitor finds in the trade.
    bool TradeItem(FindItemVisitor* visitor, int8 slot);
    /// Puts this item in the trade.
    bool TradeItem(Item const* item, int8 slot);
};

#endif
