/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_AUCTIONBUYACTION_H
#define PLAYERBOTS_AUCTIONBUYACTION_H

#include <unordered_map>
#include <vector>

#include "Action.h"
#include "AhBot.h"
#include "ItemUsageValue.h"

class Creature;
class Item;
class PlayerbotAI;
struct AuctionEntry;

/// What a bot needs to buy something from the auctioneer next to it.
class AuctioneerAction : public Action
{
protected:
    /// `name`: the name of the action.
    AuctioneerAction(PlayerbotAI* botAI, std::string const& name) : Action(botAI, name) {}

    /// An auctioneer to whom the bot can speak, or nullptr.
    Creature* FindAuctioneer();
    /// World thread only. The item belongs to the auction house after this.
    void PostItem(Creature* auctioneer, Item const* item, uint32 price);
    /// World thread only. A price as high as the buyout ends the auction.
    void PlaceBid(Creature* auctioneer, AuctionEntry const* auction, uint32 price);
};

/// From cmangos (AhBidAction): a bot that visits an auctioneer buys what it can use.
class AuctionBuyAction : public AuctioneerAction
{
public:
    /// The action "auction buy" of a bot.
    AuctionBuyAction(PlayerbotAI* botAI) : AuctioneerAction(botAI, "auction buy") {}

    /// Yes next to an auctioneer, with money that it does not need for something else.
    bool isUseful() override;
    /// Looks at some of the auctions, and buys what is of use.
    bool Execute(Event event) override;

    /// The items that a quest needs, the bot has no other way to, and somebody offers for a price that it can pay.
    static bool IsSomethingForQuest(PlayerbotAI* botAI, std::unordered_map<uint32, uint32> const& items);

private:
    /// An auction that the bot could buy, and how much it wants it.
    struct Pick
    {
        uint32 auctionId;
        ItemUsage usage;
        double worth;  // more is better
        bool isNeeded{false};
    };

    /// In the thread of the bot, with a list of the auctions that can be old.
    std::vector<Pick> ChooseFrom(AuctionOffers const& offers, uint32 count);
    /// What the quests of the bot need, and its glyphs.
    std::unordered_map<uint32, uint32> GetNeededItems();
    /// All offers of that. In a sample it would hardly ever see one.
    void AddNeeded(AuctionOffers const& offers, std::vector<Pick>& picks);
    /// In the world thread, with the auctions themselves.
    void Buy(std::vector<Pick> picks);
};

#endif
