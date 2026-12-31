/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CATDRUIDSTRATEGY_H
#define PLAYERBOTS_CATDRUIDSTRATEGY_H

#include "FeralDruidStrategy.h"

class PlayerbotAI;

/// A cat: damage near the enemy.
class CatDruidStrategy : public FeralDruidStrategy
{
public:
    /// The strategy of a bot.
    CatDruidStrategy(PlayerbotAI* botAI);

public:
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "cat".
    std::string const getName() override { return "cat"; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
    /// What it is for: damage, melee combat.
    uint32 GetType() const override { return STRATEGY_TYPE_DPS | STRATEGY_TYPE_MELEE; }
};

/// Optional additive strategy. Layers emergency heals on top of the "cat" strategy.
/// Enable : co +offheal
/// Disable: co -offheal
class CatOffhealStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    CatOffhealStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "offheal".
    std::string const getName() override { return "offheal"; }
};

#endif
