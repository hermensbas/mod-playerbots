/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_MOVEFROMGROUPSTRATEGY_H
#define PLAYERBOTS_MOVEFROMGROUPSTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// The bot keeps away from its group and does not fight.
class MoveFromGroupStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    MoveFromGroupStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "move from group".
    std::string const getName() override { return "move from group"; }
    /// What it does when nothing else is needed: "move from group".
    std::vector<NextAction> getDefaultActions() override;
    /// Adds its multipliers.
    void InitMultipliers(std::vector<Multiplier*>& multipliers) override;
};

#endif
