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
    BankAction(PlayerbotAI* botAI) : InventoryAction(botAI, "bank") {}

    bool Execute(Event event) override;
    /**
     * What a bot does at a banker by itself, as in cmangos: it puts away what it needs later (ITEM_USAGE_BANK), and
     * takes back everything else.
     */
    void Visit();
    // Whether something in the bank is of use now, or of no use any more.
    bool HasSomethingToTake();

private:
    void AutoDeposit();
    bool AutoWithdraw();
    ItemUsage GetUsage(Item const* item);
    // These two end as the packet handlers of the core, also for the quests that need the item.
    InventoryResult MoveToBank(Item* item);
    InventoryResult MoveToBags(Item* item);
    bool ExecuteBank(std::string const text, Unit* bank);
    void ListItems();
    bool Withdraw(uint32 itemid);
    bool Deposit(Item* pItem);
    Item* FindItemInBank(uint32 ItemId);
};

#endif
