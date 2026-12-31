/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AuctionCommandAction.h"

#include <algorithm>

#include "AuctionHouseMgr.h"
#include "Event.h"
#include "GameTime.h"
#include "InventoryAction.h"
#include "Playerbots.h"
#include "Util.h"

bool AuctionCommandAction::Execute(Event event)
{
    if (sPlayerbotAIConfig.IsInRandomAccountList(bot->GetSession()->GetAccountId()))
    {
        botAI->TellError("I sell and buy on my own");
        return false;
    }

    // The auctions are shared with players on other maps.
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return true;
    }

    std::string const text = event.getParam();
    std::string const command = text.substr(0, text.find(' '));
    std::string const rest = command.size() < text.size() ? text.substr(command.size() + 1) : "";
    if (text.empty() || command == "list")
    {
        ListAuctions();
        return true;
    }

    if (rest.empty() || (command != "add" && command != "remove" && command != "bid"))
    {
        botAI->TellError("Say: auction, auction add [item] 5g, auction bid [item] 5g, or auction remove [item]");
        return false;
    }

    Creature* auctioneer = FindAuctioneer();
    if (!auctioneer)
    {
        botAI->TellError("There is no auctioneer nearby");
        return false;
    }

    if (command == "add")
    {
        Add(auctioneer, rest);
    }
    else if (command == "remove")
    {
        Remove(auctioneer, rest);
    }
    else
    {
        Bid(auctioneer, rest);
    }

    return true;
}

void AuctionCommandAction::ListAuctions()
{
    constexpr uint32 MAX_LINES = 15;
    uint32 count = 0;
    for (AuctionHouseId const house : AhBot::GetHouses())
    {
        for (auto const& [id, auction] : sAuctionMgr->GetAuctionsMapByHouseId(house)->GetAuctions())
        {
            ItemTemplate const* proto =
                auction->owner == bot->GetGUID() ? sObjectMgr->GetItemTemplate(auction->item_template) : nullptr;
            if (!proto || ++count > MAX_LINES)
            {
                continue;
            }

            time_t const left = std::max<time_t>(0, auction->expire_time - GameTime::GetGameTime().count());
            botAI->TellMasterNoFacing(Acore::StringFormat(
                "{}: {} {}, buyout {}, {} left", chat->FormatItem(proto, auction->itemCount),
                auction->bid ? "bid" : "starts at", chat->formatMoney(auction->bid ? auction->bid : auction->startbid),
                chat->formatMoney(auction->buyout), secsToTimeString(left)));
        }
    }

    if (count > MAX_LINES)
    {
        botAI->TellMasterNoFacing(Acore::StringFormat("... and {} more", count - MAX_LINES));
    }

    if (!count)
    {
        botAI->TellMaster("I have no auctions");
    }
}

// The money stands behind the link of the item: "[item] 5g".
uint32 AuctionCommandAction::ParsePrice(std::string const& text)
{
    std::size_t const end = text.rfind("|r");
    return chat->parseMoney(Acore::String::Trim(end == std::string::npos ? text : text.substr(end + 2)));
}

void AuctionCommandAction::Add(Creature* auctioneer, std::string const& text)
{
    ItemIds const itemIds = chat->parseItems(text);
    uint32 price = ParsePrice(text);
    std::vector<Item*> items = botAI->GetInventoryItems();
    std::erase_if(items,
                  [&itemIds](Item const* item) { return !itemIds.contains(item->GetEntry()) || !item->CanBeTraded(); });
    if (items.empty())
    {
        botAI->TellError("I have no such item that I can sell");
        return;
    }

    Item const* item = items.front();
    ItemTemplate const* proto = item->GetTemplate();
    uint32 const count = item->GetCount();
    if (!price)
    {
        price = AhCatalog::RoundPrice(sAhBot.GetUsualPrice(proto) * count);
    }

    ObjectGuid const guid = item->GetGUID();
    PostItem(auctioneer, item, price);
    if (bot->GetItemByGuid(guid))
    {
        botAI->TellError("The auctioneer does not take " + chat->FormatItem(proto, count) +
                         ". Do I have the money for the deposit?");
    }
    else
    {
        botAI->TellMaster(chat->FormatItem(proto, count) + " is for sale, for " + chat->formatMoney(price));
    }
}

void AuctionCommandAction::Remove(Creature* auctioneer, std::string const& text)
{
    ItemIds const itemIds = chat->parseItems(text);
    AuctionHouseObject* house = sAuctionMgr->GetAuctionsMap(auctioneer->GetFaction());
    std::vector<AuctionEntry const*> auctions;
    for (auto const& [id, auction] : house->GetAuctions())
    {
        if (auction->owner == bot->GetGUID() && itemIds.contains(auction->item_template))
        {
            auctions.push_back(auction);
        }
    }

    if (auctions.empty())
    {
        botAI->TellError("I do not sell that here");
    }

    for (AuctionEntry const* auction : auctions)
    {
        std::string const link =
            chat->FormatItem(sObjectMgr->GetItemTemplate(auction->item_template), auction->itemCount);
        if (auction->bidder)
        {
            botAI->TellError("There is a bid on " + link + " already");
            continue;
        }

        WorldPacket packet(CMSG_AUCTION_REMOVE_ITEM);
        packet << auctioneer->GetGUID() << auction->Id;
        bot->GetSession()->HandleAuctionRemoveItem(packet);
        botAI->TellMaster(link + " comes back by mail");
    }
}

void AuctionCommandAction::Bid(Creature* auctioneer, std::string const& text)
{
    ItemIds const itemIds = chat->parseItems(text);
    uint32 const price = ParsePrice(text);
    if (!price)
    {
        botAI->TellError("Say how much I may pay: auction bid [item] 5g");
        return;
    }

    uint32 const limit = std::min(bot->GetMoney(), price);
    AuctionHouseObject* house = sAuctionMgr->GetAuctionsMap(auctioneer->GetFaction());

    // The cheapest piece. Bought at once when the money is enough for that.
    AuctionEntry const* best = nullptr;
    uint32 bestPrice = 0;
    for (auto const& [id, auction] : house->GetAuctions())
    {
        if (!itemIds.contains(auction->item_template) || !auction->itemCount || auction->owner == bot->GetGUID() ||
            auction->bidder == bot->GetGUID())
        {
            continue;
        }

        uint32 const nextBid = auction->bid ? auction->bid + auction->GetAuctionOutBid() : auction->startbid;
        uint32 const cost = auction->buyout && auction->buyout <= limit ? auction->buyout : nextBid;
        if (cost && cost <= limit && (!best || uint64(cost) * best->itemCount < uint64(bestPrice) * auction->itemCount))
        {
            best = auction;
            bestPrice = cost;
        }
    }

    if (!best)
    {
        botAI->TellError("Nobody sells that for " + chat->formatMoney(limit));
        return;
    }

    bool const isBuyout = best->buyout == bestPrice;
    std::string const link = chat->FormatItem(sObjectMgr->GetItemTemplate(best->item_template), best->itemCount);
    uint32 const auctionId = best->Id;
    PlaceBid(auctioneer, best, bestPrice);
    // The core takes no bid on the auction of another character of the same account. After a buyout it is gone.
    if (AuctionEntry const* auction = house->GetAuction(auctionId); auction && auction->bidder != bot->GetGUID())
    {
        botAI->TellError("The auctioneer does not take my bid on " + link);
        return;
    }

    botAI->TellMaster((isBuyout ? "I buy " : "I bid on ") + link + ", " + chat->formatMoney(bestPrice));
}
