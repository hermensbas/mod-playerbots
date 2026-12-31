/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "BuyBackAction.h"

#include "Event.h"
#include "ItemPackets.h"
#include "Playerbots.h"

bool BuyBackAction::Execute(Event event)
{
    Creature* vendor = nullptr;
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest npcs"))
    {
        if (!vendor)
        {
            vendor = bot->GetNPCIfCanInteractWith(guid, UNIT_NPC_FLAG_VENDOR);
        }
    }

    if (!vendor)
    {
        botAI->TellError("There are no vendors nearby");
        return false;
    }

    ItemIds const itemIds = chat->parseItems(event.getParam());
    std::vector<std::pair<uint32, uint32>> found;  // time and slot
    for (uint32 slot = BUYBACK_SLOT_START; slot < BUYBACK_SLOT_END; ++slot)
    {
        if (Item const* item = bot->GetItemFromBuyBackSlot(slot);
            item && (itemIds.empty() || itemIds.contains(item->GetEntry())))
        {
            found.push_back({bot->GetUInt32Value(PLAYER_FIELD_BUYBACK_TIMESTAMP_1 + slot - BUYBACK_SLOT_START), slot});
        }
    }

    if (found.empty())
    {
        botAI->TellError("I sold no such thing");
        return false;
    }

    // Without a name only the last one.
    std::ranges::sort(found, std::greater{});
    if (itemIds.empty())
    {
        found.resize(1);
    }

    bool hasBought = false;
    for (auto const& [time, slot] : found)
    {
        Item const* item = bot->GetItemFromBuyBackSlot(slot);
        std::string const link = chat->FormatItem(item->GetTemplate(), item->GetCount());
        WorldPackets::Item::BuybackItem packet = WorldPacket(CMSG_BUYBACK_ITEM);
        packet.VendorGuid = vendor->GetGUID();
        packet.Slot = slot;
        bot->GetSession()->HandleBuybackItem(packet);
        bool const isBack = !bot->GetItemFromBuyBackSlot(slot);
        hasBought = hasBought || isBack;
        if (isBack)
        {
            botAI->TellMaster("I bought back " + link);
        }
        else
        {
            botAI->TellError("I cannot buy back " + link + ": no money or no room");
        }
    }

    return hasBought;
}
