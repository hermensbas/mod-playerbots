/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SELLACTION_H
#define PLAYERBOTS_SELLACTION_H

#include "InventoryAction.h"

class FindItemVisitor;
class Item;
class PlayerbotAI;

/// The order "s": the bot sells to a vendor.
class SellAction : public InventoryAction
{
public:
    /// Its name is "sell", unless a class that builds on it gives another one.
    SellAction(PlayerbotAI* botAI, std::string const name = "sell") : InventoryAction(botAI, name) {}

    /// Reads the order: a word such as "gray" or "vendor", or items.
    bool Execute(Event event) override;
    /// Sells the items that the visitor finds.
    void Sell(FindItemVisitor* visitor);
    /// Sells this item. `force`: also when a quest needs it.
    void Sell(Item* item, bool force = false);
    /// By order of the player ("keep").
    bool IsKept(uint32 itemId);

private:
    /// How many of this item its quests need at most.
    uint32 GetQuestItemRequirement(uint32 itemId);
};

#endif
