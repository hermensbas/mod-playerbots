/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICDRUIDSTRATEGY_H
#define PLAYERBOTS_GENERICDRUIDSTRATEGY_H

#include "CombatStrategy.h"

class PlayerbotAI;

/// What all druids do in a fight.
class GenericDruidStrategy : public CombatStrategy
{
protected:
    /// The strategy of a bot.
    GenericDruidStrategy(PlayerbotAI* botAI);

public:
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// A druid takes poison and curses away.
class DruidCureStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    DruidCureStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "cure".
    std::string const getName() override { return "cure"; }
};

/// A druid uses its strong spells in hard fights.
class DruidBoostStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    DruidBoostStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "boost".
    std::string const getName() override { return "boost"; }
};

/// A druid takes enemies out of the fight.
class DruidCcStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    DruidCcStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "cc".
    std::string const getName() override { return "cc"; }
};

/// A healing druid also fights when nobody needs it.
class DruidHealerDpsStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    DruidHealerDpsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "healer dps".
    std::string const getName() override { return "healer dps"; }
};

/// A druid against several enemies.
class DruidAoeStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    DruidAoeStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "aoe".
    std::string const getName() override { return "aoe"; }
};

#endif
