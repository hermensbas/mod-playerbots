/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DISCPRIESTSTRATEGY_H
#define PLAYERBOTS_DISCPRIESTSTRATEGY_H

#include "GenericPriestStrategy.h"

class PlayerbotAI;

/// A discipline priest: the healer with shields.
class DiscPriestStrategy : public GenericPriestStrategy
{
public:
    /// The strategy of a bot.
    DiscPriestStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// What it does when nothing else is needed: "shoot".
    std::vector<NextAction> getDefaultActions() override;
    /// Its name: "disc".
    std::string const getName() override { return "disc"; }
    /// What it is for: healing, ranged combat.
    uint32 GetType() const override { return STRATEGY_TYPE_HEAL | STRATEGY_TYPE_RANGED; }
};

#endif
