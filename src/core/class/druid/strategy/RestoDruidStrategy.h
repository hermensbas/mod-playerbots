/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RESTODRUIDSTRATEGY_H
#define PLAYERBOTS_RESTODRUIDSTRATEGY_H

#include "GenericDruidStrategy.h"
#include "Strategy.h"

class PlayerbotAI;

/// A restoration druid: the healer.
class RestoDruidStrategy : public GenericDruidStrategy
{
public:
    /// The strategy of a bot.
    RestoDruidStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "resto".
    std::string const getName() override { return "resto"; }
    /// What it is for: ranged combat, healing.
    uint32 GetType() const override { return STRATEGY_TYPE_RANGED | STRATEGY_TYPE_HEAL; }
};

/// A healing druid puts heals over time on the whole raid.
class DruidBlanketStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    DruidBlanketStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "blanketing".
    std::string const getName() override { return "blanketing"; }
};

/// A healing druid uses Tranquility when many are hurt.
class DruidTranquilityStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    DruidTranquilityStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "tranquility".
    std::string const getName() override { return "tranquility"; }
};

#endif
