/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FROSTDKSTRATEGY_H
#define PLAYERBOTS_FROSTDKSTRATEGY_H

#include "GenericDKStrategy.h"

class PlayerbotAI;

/// A frost death knight: damage near the enemy.
class FrostDKStrategy : public GenericDKStrategy
{
public:
    /// The strategy of a bot.
    FrostDKStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "frost".
    std::string const getName() override { return "frost"; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
    /// What it is for: damage, melee combat.
    uint32 GetType() const override { return STRATEGY_TYPE_DPS | STRATEGY_TYPE_MELEE; }
};

/// A frost death knight against several enemies.
class FrostDKAoeStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    FrostDKAoeStrategy(PlayerbotAI* botAI) : CombatStrategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "frost aoe".
    std::string const getName() override { return "frost aoe"; }
};

#endif
