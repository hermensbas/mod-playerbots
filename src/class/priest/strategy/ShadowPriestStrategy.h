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
    ShadowPriestStrategy(PlayerbotAI* botAI);

    std::vector<NextAction> getDefaultActions() override;
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "shadow"; }
    uint32 GetType() const override { return STRATEGY_TYPE_DPS | STRATEGY_TYPE_RANGED; }
};

/// A shadow priest against several enemies.
class ShadowPriestAoeStrategy : public CombatStrategy
{
public:
    ShadowPriestAoeStrategy(PlayerbotAI* botAI) : CombatStrategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "shadow aoe"; }
};

/// A shadow priest keeps its debuffs on the enemy.
class ShadowPriestDebuffStrategy : public CombatStrategy
{
public:
    ShadowPriestDebuffStrategy(PlayerbotAI* botAI) : CombatStrategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "shadow debuff"; }
};

#endif
