/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_UNEQUIPACTION_H
#define PLAYERBOTS_UNEQUIPACTION_H

#include "InventoryAction.h"

class FindItemVisitor;
class Item;
class PlayerbotAI;

/// The order "ue": the bot takes something off.
class UnequipAction : public InventoryAction
{
public:
    /// The action "unequip" of a bot.
    UnequipAction(PlayerbotAI* botAI) : InventoryAction(botAI, "unequip") {}

    /// Reads the order and does it.
    bool Execute(Event event) override;

private:
    /// Takes this item off.
    void UnequipItem(Item* item);
    /// Takes the items off that the visitor finds.
    void UnequipItem(FindItemVisitor* visitor);
};

#endif
