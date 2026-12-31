/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "BankAction.h"

#include <algorithm>

#include "Event.h"
#include "ItemCountValue.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"

bool BankAction::Execute(Event event)
{
    std::string const text = event.getParam();

    GuidVector npcs = AI_VALUE(GuidVector, "nearest npcs");
    for (GuidVector::iterator i = npcs.begin(); i != npcs.end(); i++)
    {
        Unit* npc = botAI->GetUnit(*i);
        if (!npc || !npc->HasNpcFlag(UNIT_NPC_FLAG_BANKER))
        {
            continue;
        }

        return ExecuteBank(text, npc);
    }

    botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault("bank_no_banker_nearby_error",
                                                                      "Cannot find banker nearby", {}));
    return false;
}

bool BankAction::ExecuteBank(std::string const text, Unit* /*bank*/)
{
    if (text.empty() || text == "?")
    {
        ListItems();
        return true;
    }

    bool result = false;
    if (text[0] == '-')
    {
        // A withdrawal can free a later entry, so read every id first.
        std::vector<uint32> itemIds;
        for (Item* item : parseItems(text.substr(1), ITERATE_ITEMS_IN_BANK))
        {
            itemIds.push_back(item->GetEntry());
        }

        for (uint32 const itemId : itemIds)
        {
            result |= Withdraw(itemId);
        }
    }
    else
    {
        std::vector<Item*> found = parseItems(text, ITERATE_ITEMS_IN_BAGS);
        if (found.empty())
        {
            return false;
        }

        for (std::vector<Item*>::iterator i = found.begin(); i != found.end(); i++)
        {
            Item* item = *i;
            if (!item)
            {
                continue;
            }

            result |= Deposit(item);
        }
    }

    return result;
}

bool BankAction::Withdraw(uint32 itemid)
{
    Item* pItem = FindItemInBank(itemid);
    if (!pItem)
    {
        return false;
    }

    std::ostringstream out;
    out << "got " << chat->FormatItem(pItem, pItem->GetCount()) << " from bank";

    if (InventoryResult const msg = MoveToBags(pItem); msg != EQUIP_ERR_OK)
    {
        bot->SendEquipError(msg, pItem, nullptr);
        return false;
    }

    botAI->TellMaster(out.str());
    return true;
}

bool BankAction::Deposit(Item* pItem)
{
    std::ostringstream out;
    out << "put " << chat->FormatItem(pItem, pItem->GetCount()) << " to bank";

    if (InventoryResult const msg = MoveToBank(pItem); msg != EQUIP_ERR_OK)
    {
        bot->SendEquipError(msg, pItem, nullptr);
        return false;
    }

    botAI->TellMaster(out.str());
    return true;
}

InventoryResult BankAction::MoveToBank(Item* item)
{
    ItemPosCountVec dest;
    if (InventoryResult const msg = bot->CanBankItem(NULL_BAG, NULL_SLOT, dest, item, false); msg != EQUIP_ERR_OK)
    {
        return msg;
    }

    bot->RemoveItem(item->GetBagSlot(), item->GetSlot(), true);
    bot->ItemRemovedQuestCheck(item->GetEntry(), item->GetCount());
    bot->BankItem(dest, item, true);
    bot->UpdateTitansGrip();
    return EQUIP_ERR_OK;
}

InventoryResult BankAction::MoveToBags(Item* item)
{
    ItemPosCountVec dest;
    if (InventoryResult const msg = bot->CanStoreItem(NULL_BAG, NULL_SLOT, dest, item, false); msg != EQUIP_ERR_OK)
    {
        return msg;
    }

    bot->RemoveItem(item->GetBagSlot(), item->GetSlot(), true);
    if (Item const* stored = bot->StoreItem(dest, item, true))
    {
        bot->ItemAddedQuestCheck(stored->GetEntry(), stored->GetCount());
    }

    return EQUIP_ERR_OK;
}

void BankAction::Visit()
{
    if (AI_VALUE(bool, "should bank deposit"))
    {
        AutoDeposit();
    }

    if (AI_VALUE(bool, "should bank withdraw") && AutoWithdraw())
    {
        botAI->DoSpecificAction("equip upgrades packet action", Event(), true);
    }
}

ItemUsage BankAction::GetUsage(Item const* item)
{
    std::string const itemKey = std::to_string(item->GetEntry());
    // The stack before this one can have changed it.
    RESET_AI_VALUE2(ItemUsage, "item usage", itemKey);
    return AI_VALUE2(ItemUsage, "item usage", itemKey);
}

bool BankAction::HasSomethingToTake()
{
    CollectItemsVisitor visitor;
    IterateItems(&visitor, ITERATE_ITEMS_IN_BANK);
    return std::ranges::any_of(visitor.items, [this](Item const* item) { return GetUsage(item) != ITEM_USAGE_BANK; });
}

void BankAction::AutoDeposit()
{
    for (Item* item : botAI->GetInventoryItems())
    {
        // The stack can become a part of another one.
        ItemTemplate const* proto = item->GetTemplate();
        uint32 const count = item->GetCount();
        if (GetUsage(item) == ITEM_USAGE_BANK && MoveToBank(item) == EQUIP_ERR_OK)
        {
            LOG_DEBUG("playerbots", "[Bank] {} puts away {} {}", bot->GetName(), count, proto->Name1);
        }
    }
}

bool BankAction::AutoWithdraw()
{
    CollectItemsVisitor visitor;
    IterateItems(&visitor, ITERATE_ITEMS_IN_BANK);

    bool isTaken = false;
    for (Item* item : visitor.items)
    {
        ItemTemplate const* proto = item->GetTemplate();
        uint32 const count = item->GetCount();
        ItemUsage const usage = GetUsage(item);
        if (usage == ITEM_USAGE_BANK || MoveToBags(item) != EQUIP_ERR_OK)
        {
            continue;
        }

        LOG_DEBUG("playerbots", "[Bank] {} takes back {} {}, usage {}", bot->GetName(), count, proto->Name1,
                  uint32(usage));
        isTaken = true;
    }

    return isTaken;
}

void BankAction::ListItems()
{
    botAI->TellMaster("=== Bank ===");

    CollectItemsVisitor visitor;
    IterateItems(&visitor, ITERATE_ITEMS_IN_BANK);
    TellItems(visitor.items);
}

Item* BankAction::FindItemInBank(uint32 ItemId)
{
    for (uint8 slot = BANK_SLOT_ITEM_START; slot < BANK_SLOT_ITEM_END; slot++)
    {
        if (Item* const pItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            ItemTemplate const* const pItemProto = pItem->GetTemplate();
            if (!pItemProto)
            {
                continue;
            }

            if (pItemProto->ItemId == ItemId)  // have required item
            {
                return pItem;
            }
        }
    }

    for (uint8 bag = BANK_SLOT_BAG_START; bag < BANK_SLOT_BAG_END; ++bag)
    {
        Bag const* const pBag = (Bag*)bot->GetItemByPos(INVENTORY_SLOT_BAG_0, bag);
        if (pBag)
        {
            for (uint8 slot = 0; slot < pBag->GetBagSize(); ++slot)
            {
                Item* const pItem = bot->GetItemByPos(bag, slot);
                if (pItem)
                {
                    ItemTemplate const* const pItemProto = pItem->GetTemplate();
                    if (!pItemProto)
                    {
                        continue;
                    }

                    if (pItemProto->ItemId == ItemId)
                    {
                        return pItem;
                    }
                }
            }
        }
    }

    return nullptr;
}
