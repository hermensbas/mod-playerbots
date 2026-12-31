/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TRADESTATUSACTION_H
#define PLAYERBOTS_TRADESTATUSACTION_H

#include "QueryItemUsageAction.h"

class Player;
class PlayerbotAI;

/// The bot checks a trade, and accepts or refuses it.
class TradeStatusAction : public QueryItemUsageAction
{
public:
    /// The action "accept trade" of a bot.
    TradeStatusAction(PlayerbotAI* botAI) : QueryItemUsageAction(botAI, "accept trade") {}

    /// Reads the packet: the trade begins, ends, or somebody accepts.
    bool Execute(Event event) override;

private:
    /// Shows what the bot has to trade.
    void BeginTrade();
    /// Ends the trade.
    void CancelTrade();
    /// Is the trade fair for the bot? The bot of a player gives everything to its player.
    bool CheckTrade();
    /// Tells its player or whispers to somebody else.
    void Tell(Player* trader, std::string const& text);
    /// What one side of the trade is worth. `sell`: with the price for which a bot sells.
    int32 CalculateCost(Player* player, bool sell);
};

#endif
