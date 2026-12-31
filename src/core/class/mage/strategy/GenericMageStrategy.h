/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICMAGESTRATEGY_H
#define PLAYERBOTS_GENERICMAGESTRATEGY_H

#include "CombatStrategy.h"
#include "RangedCombatStrategy.h"

class PlayerbotAI;

/// What all mages do in a fight.
class GenericMageStrategy : public RangedCombatStrategy
{
public:
    /// The strategy of a bot.
    GenericMageStrategy(PlayerbotAI* botAI);

    /// Its name: "mage".
    std::string const getName() override { return "mage"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Adds its multipliers.
    void InitMultipliers(std::vector<Multiplier*>& multipliers) override;
    /// It fights from a distance and makes damage.
    uint32 GetType() const override
    {
        return RangedCombatStrategy::GetType() | STRATEGY_TYPE_RANGED | STRATEGY_TYPE_DPS;
    }
};

/// A mage takes curses away.
class MageCureStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    MageCureStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "cure".
    std::string const getName() override { return "cure"; }
};

/// A mage uses its strong spells in hard fights.
class MageBoostStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    MageBoostStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "boost".
    std::string const getName() override { return "boost"; }
};

/// A mage takes enemies out of the fight.
class MageCcStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    MageCcStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "cc".
    std::string const getName() override { return "cc"; }
};

/// A mage against several enemies.
class MageAoeStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    MageAoeStrategy(PlayerbotAI* botAI) : CombatStrategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "aoe".
    std::string const getName() override { return "aoe"; }
};

#endif
