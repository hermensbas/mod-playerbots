/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "BuyFailedAction.h"
#include "Event.h"
#include "Item.h"
#include "Playerbots.h"

bool BuyFailedAction::Execute(Event event)
{
    if (!botAI->GetMaster())
    {
        return false;
    }

    // The core leaves out the number of items when it is 0.
    constexpr size_t SIZE_WITH_COUNT = 8 + 4 + 4 + 1;

    WorldPacket packet(event.getPacket());
    packet.rpos(0);
    ObjectGuid vendor;
    uint32 item;
    uint8 reason;
    packet >> vendor >> item;
    if (packet.size() >= SIZE_WITH_COUNT)
    {
        packet.read_skip<uint32>();
    }
    packet >> reason;

    char const* text = nullptr;
    switch (reason)
    {
        case BUY_ERR_ITEM_ALREADY_SOLD:
        case BUY_ERR_ITEM_SOLD_OUT:
            text = "It is sold out";
            break;
        case BUY_ERR_NOT_ENOUGHT_MONEY:
            text = "I do not have enough money";
            break;
        case BUY_ERR_SELLER_DONT_LIKE_YOU:
            text = "The vendor does not like me";
            break;
        case BUY_ERR_DISTANCE_TOO_FAR:
            text = "The vendor is too far away";
            break;
        case BUY_ERR_CANT_CARRY_MORE:
            text = "I can not carry more of it";
            break;
        case BUY_ERR_RANK_REQUIRE:
            text = "My rank is too low for it";
            break;
        case BUY_ERR_REPUTATION_REQUIRE:
            text = "My reputation is too low for it";
            break;
        default:
            return false;
    }

    botAI->TellError(text);
    return true;
}
