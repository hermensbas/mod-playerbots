/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_AUCTIONCOMMANDACTION_H
#define PLAYERBOTS_AUCTIONCOMMANDACTION_H

#include "AuctionBuyAction.h"

/// From cmangos: "auction" lists what the bot sells, "auction add [item] 5g", "auction remove [item]" and
/// "auction bid [item] 5g". Only for the character of a player: a random bot would sell its things for any price.
class AuctionCommandAction : public AuctioneerAction
{
public:
    /// The action "auction" of a bot.
    AuctionCommandAction(PlayerbotAI* botAI) : AuctioneerAction(botAI, "auction") {}

    /// Reads the order and does it.
    bool Execute(Event event) override;

private:
    /// Shows what the bot sells.
    void ListAuctions();
    /// The price that stands behind the item, in copper.
    uint32 ParsePrice(std::string const& text);
    /// Puts items up for this price.
    void Add(Creature* auctioneer, std::string const& text);
    /// Takes an auction back.
    void Remove(Creature* auctioneer, std::string const& text);
    /// Bids on the cheapest one, or buys it.
    void Bid(Creature* auctioneer, std::string const& text);
};

#endif
