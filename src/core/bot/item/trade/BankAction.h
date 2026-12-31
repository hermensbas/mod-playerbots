/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BANKACTION_H
#define PLAYERBOTS_BANKACTION_H

#include "InventoryAction.h"
#include "ItemUsageValue.h"

class Item;
class PlayerbotAI;

/// The order "bank": the bot puts items into its bank, or takes them out.
class BankAction : public InventoryAction
{
public:
    /// The action "bank" of a bot.
    BankAction(PlayerbotAI* botAI) : InventoryAction(botAI, "bank") {}

    /// Reads the order. It needs a banker near it.
    bool Execute(Event event) override;
    /**
     * What a bot does at a banker by itself, as in cmangos: it puts away what it needs later (ITEM_USAGE_BANK), and
     * takes back everything else.
     */
    void Visit();
    /// Whether something in the bank is of use now, or of no use any more.
    bool HasSomethingToTake();

private:
    /// Brings everything there that it does not need now.
    void AutoDeposit();
    /// Takes everything out that it needs now.
    /// @return true when there was something
    bool AutoWithdraw();
    /// What this item is good for, looked at again.
    ItemUsage GetUsage(Item const* item);
    /// These two end as the packet handlers of the core, also for the quests that need the item.
    InventoryResult MoveToBank(Item* item);
    /// Moves an item from the bank into the bags.
    InventoryResult MoveToBags(Item* item);
    /// Shows, takes out or puts in what the text says.
    bool ExecuteBank(std::string const text, Unit* bank);
    /// Shows what is in the bank.
    void ListItems();
    /// Takes this item out, and tells it.
    bool Withdraw(uint32 itemid);
    /// Puts this item in, and tells it.
    bool Deposit(Item* pItem);
    /// This item in the bank, or nullptr.
    Item* FindItemInBank(uint32 ItemId);
};

#endif
