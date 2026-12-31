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
    GenericDruidStrategy(PlayerbotAI* botAI);

public:
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// A druid takes poison and curses away.
class DruidCureStrategy : public Strategy
{
public:
    DruidCureStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "cure"; }
};

/// A druid uses its strong spells in hard fights.
class DruidBoostStrategy : public Strategy
{
public:
    DruidBoostStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "boost"; }
};

/// A druid takes enemies out of the fight.
class DruidCcStrategy : public Strategy
{
public:
    DruidCcStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "cc"; }
};

/// A healing druid also fights when nobody needs it.
class DruidHealerDpsStrategy : public Strategy
{
public:
    DruidHealerDpsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "healer dps"; }
};

/// A druid against several enemies.
class DruidAoeStrategy : public Strategy
{
public:
    DruidAoeStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "aoe"; }
};

#endif
