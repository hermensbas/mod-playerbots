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
    AuctionCommandAction(PlayerbotAI* botAI) : AuctioneerAction(botAI, "auction") {}

    bool Execute(Event event) override;

private:
    void ListAuctions();
    uint32 ParsePrice(std::string const& text);
    void Add(Creature* auctioneer, std::string const& text);
    void Remove(Creature* auctioneer, std::string const& text);
    void Bid(Creature* auctioneer, std::string const& text);
};

#endif
