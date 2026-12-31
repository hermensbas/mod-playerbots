/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICHUNTERSTRATEGY_H
#define PLAYERBOTS_GENERICHUNTERSTRATEGY_H

#include "CombatStrategy.h"
#include "Strategy.h"

class PlayerbotAI;

/// What all hunters do in a fight.
class GenericHunterStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    GenericHunterStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "hunter".
    std::string const getName() override { return "hunter"; }
    /// It fights from a distance and makes damage.
    uint32 GetType() const override { return CombatStrategy::GetType() | STRATEGY_TYPE_RANGED | STRATEGY_TYPE_DPS; }
};

/// A hunter against several enemies.
class AoEHunterStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    AoEHunterStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "aoe".
    std::string const getName() override { return "aoe"; }
};

/// A hunter takes enemies out of the fight.
class HunterCcStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    HunterCcStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "cc".
    std::string const getName() override { return "cc"; }
};

/// A hunter runs to its enemy to put a trap under it.
class HunterTrapWeaveStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    HunterTrapWeaveStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "trap weave".
    std::string const getName() override { return "trap weave"; }
};

#endif
