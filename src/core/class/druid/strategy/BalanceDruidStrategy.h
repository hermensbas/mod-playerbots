/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BALANCEDRUIDSTRATEGY_H
#define PLAYERBOTS_BALANCEDRUIDSTRATEGY_H

#include "GenericDruidStrategy.h"

class PlayerbotAI;

/// A balance druid: spells from a distance.
class BalanceDruidStrategy : public GenericDruidStrategy
{
public:
    /// The strategy of a bot.
    BalanceDruidStrategy(PlayerbotAI* botAI);

public:
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "balance".
    std::string const getName() override { return "balance"; }
    /// What it does when nothing else is needed: "starfire" and "wrath".
    std::vector<NextAction> getDefaultActions() override;
    /// What it is for: damage, ranged combat.
    uint32 GetType() const override { return STRATEGY_TYPE_DPS | STRATEGY_TYPE_RANGED; }
};

#endif
