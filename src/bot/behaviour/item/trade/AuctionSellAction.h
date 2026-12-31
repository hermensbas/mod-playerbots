/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_AUCTIONSELLACTION_H
#define PLAYERBOTS_AUCTIONSELLACTION_H

#include "AuctionBuyAction.h"

class Item;

/// From cmangos (AhAction, "ah vendor"): a bot that visits an auctioneer puts up what it does not need. The money, or
/// what nobody bought, comes by mail.
class AuctionSellAction : public AuctioneerAction
{
public:
    /// The action "auction sell" of a bot.
    AuctionSellAction(PlayerbotAI* botAI) : AuctioneerAction(botAI, "auction sell") {}

    /// Yes next to an auctioneer, when it has something to sell there.
    bool isUseful() override;
    /// Puts it up.
    bool Execute(Event event) override;

private:
    /// World thread only: the auctions are shared with players on other maps.
    void Sell();
    /// False when the bot cannot pay the deposit.
    bool PutUp(Creature* auctioneer, Item* item, uint32 price);
};

#endif
