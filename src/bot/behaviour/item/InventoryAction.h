/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_INVENTORYACTION_H
#define PLAYERBOTS_INVENTORYACTION_H

#include "Action.h"
#include "ItemVisitors.h"

class PlayerbotAI;

struct ItemTemplate;

/// The base for actions that search the bags.
class InventoryAction : public Action
{
public:
    /// The action with this name.
    InventoryAction(PlayerbotAI* botAI, std::string const name) : Action(botAI, name) {}

protected:
    /// Shows each item to the visitor. `mask`: in the bags, on the body, in the bank.
    void IterateItems(IterateItemsVisitor* visitor, IterateItemsMask mask = ITERATE_ITEMS_IN_BAGS);
    /// Tells a list of items, sorted by kind. The same items on one line.
    void TellItems(std::vector<Item*> const& items);
    /// Tells one item, and how many there are.
    void TellItem(Item const* item, uint32 count);
    /// The items that a text means: links, names, or a kind such as "food" or "blue".
    std::vector<Item*> parseItems(std::string const text, IterateItemsMask mask = ITERATE_ALL_ITEMS);
    /// How many items the visitor finds, with their stacks.
    uint32 GetItemCount(FindItemVisitor* visitor, IterateItemsMask mask = ITERATE_ITEMS_IN_BAGS);
    /// The name of a set of gear: what stands before "=".
    std::string const parseOutfitName(std::string const outfit);
    /// The items of a set of gear: what stands behind "=".
    ItemIds parseOutfitItems(std::string const outfit);
    /// The items of the set with this name.
    ItemIds FindOutfitItems(std::string const name);

private:
    /// Shows each item in the bags to the visitor, until it says no.
    void IterateItemsInBags(IterateItemsVisitor* visitor);
    /// Shows each item on the body to the visitor, until it says no.
    void IterateItemsInEquip(IterateItemsVisitor* visitor);
    /// Shows each item in the bank to the visitor, until it says no.
    void IterateItemsInBank(IterateItemsVisitor* visitor);
};

#endif
