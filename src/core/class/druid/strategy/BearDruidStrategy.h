/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BEARDRUIDSTRATEGY_H
#define PLAYERBOTS_BEARDRUIDSTRATEGY_H

#include "FeralDruidStrategy.h"

class PlayerbotAI;

/// A bear: the tank.
class BearDruidStrategy : public FeralDruidStrategy
{
public:
    /// The strategy of a bot.
    BearDruidStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "bear".
    std::string const getName() override { return "bear"; }
    /// What it does when nothing else is needed: "maul", "enrage" and "melee".
    std::vector<NextAction> getDefaultActions() override;
    /// What it is for: tanks, melee combat.
    uint32 GetType() const override { return STRATEGY_TYPE_TANK | STRATEGY_TYPE_MELEE; }
};

#endif
