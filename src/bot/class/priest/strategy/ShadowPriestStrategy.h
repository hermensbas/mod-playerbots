/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SHADOWPRIESTSTRATEGY_H
#define PLAYERBOTS_SHADOWPRIESTSTRATEGY_H

#include "GenericPriestStrategy.h"

class PlayerbotAI;

/// A shadow priest: spells from a distance.
class ShadowPriestStrategy : public GenericPriestStrategy
{
public:
    /// The strategy of a bot.
    ShadowPriestStrategy(PlayerbotAI* botAI);

    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "shadow".
    std::string const getName() override { return "shadow"; }
    /// What it is for: damage, ranged combat.
    uint32 GetType() const override { return STRATEGY_TYPE_DPS | STRATEGY_TYPE_RANGED; }
};

/// A shadow priest against several enemies.
class ShadowPriestAoeStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    ShadowPriestAoeStrategy(PlayerbotAI* botAI) : CombatStrategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "shadow aoe".
    std::string const getName() override { return "shadow aoe"; }
};

/// A shadow priest keeps its debuffs on the enemy.
class ShadowPriestDebuffStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    ShadowPriestDebuffStrategy(PlayerbotAI* botAI) : CombatStrategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "shadow debuff".
    std::string const getName() override { return "shadow debuff"; }
};

#endif
