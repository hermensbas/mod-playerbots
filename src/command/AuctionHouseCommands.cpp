/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AhBot.h"
#include "Chat.h"
#include "ItemTemplate.h"
#include "PlayerbotCommandHelp.h"
#include "PlayerbotCommands.h"

using namespace Acore::ChatCommands;

namespace
{
/// Shows the help of `.playerbots ah`.
bool HandleAuctionHouseHelpCommand(ChatHandler* handler, char const* /*args*/)
{
    PlayerbotCommandHelp::Send(handler, "ah", "the auctions of the bots", PlayerbotCommandHelp::AUCTION_HOUSE);
    return true;
}

/// Is the auction house of the bots switched on? If not, it says how.
bool IsAuctionHouseBotEnabled(ChatHandler* handler)
{
    if (sAhBot.IsEnabled())
    {
        return true;
    }

    handler->SendErrorMessage("Set Playerbots.AH.Enabled = 1 in playerbots.conf first");
    return false;
}

/// `.playerbots ah stats`: how many auctions there are, and what the bots do.
bool HandleAuctionHouseStatsCommand(ChatHandler* handler)
{
    if (!IsAuctionHouseBotEnabled(handler))
    {
        return false;
    }

    for (std::string const& line : sAhBot.GetStats())
    {
        handler->SendSysMessage(line);
    }

    return true;
}

/// `.playerbots ah price <item>`: what bots ask and pay for this item.
bool HandleAuctionHousePriceCommand(ChatHandler* handler, ItemTemplate const* item)
{
    if (!IsAuctionHouseBotEnabled(handler))
    {
        return false;
    }

    std::vector<std::string> const prices = sAhBot.GetPrices(item);
    if (prices.empty())
    {
        handler->PSendSysMessage("Bots do not trade {}", item->Name1);
    }

    for (std::string const& line : prices)
    {
        handler->SendSysMessage(line);
    }

    return true;
}

/// `.playerbots ah update`: the bots look at the auction houses now, and do not wait for their next turn.
bool HandleAuctionHouseUpdateCommand(ChatHandler* handler)
{
    if (!IsAuctionHouseBotEnabled(handler))
    {
        return false;
    }

    sAhBot.StartPass();
    handler->PSendSysMessage("The bots check the auction houses now");
    return true;
}

/// For new prices and amounts after a change of the configuration.
bool HandleAuctionHouseClearCommand(ChatHandler* handler)
{
    if (!IsAuctionHouseBotEnabled(handler))
    {
        return false;
    }

    handler->PSendSysMessage("{} auctions of bots without a bid end within a minute", sAhBot.EndAuctions());
    return true;
}
}  // namespace

ChatCommandTable const& PlayerbotCommands::GetAuctionHouseTable()
{
    static ChatCommandTable const table = {
        {"", HandleAuctionHouseHelpCommand, SEC_GAMEMASTER, Console::Yes},
        {"stats", HandleAuctionHouseStatsCommand, SEC_GAMEMASTER, Console::Yes},
        {"price", HandleAuctionHousePriceCommand, SEC_GAMEMASTER, Console::Yes},
        {"update", HandleAuctionHouseUpdateCommand, SEC_GAMEMASTER, Console::Yes},
        {"clear", HandleAuctionHouseClearCommand, SEC_GAMEMASTER, Console::Yes},
    };

    return table;
}
