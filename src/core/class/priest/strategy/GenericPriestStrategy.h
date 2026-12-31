/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICPRIESTSTRATEGY_H
#define PLAYERBOTS_GENERICPRIESTSTRATEGY_H

#include "CombatStrategy.h"
#include "RangedCombatStrategy.h"

class PlayerbotAI;

/// What all priests do in a fight.
class GenericPriestStrategy : public RangedCombatStrategy
{
public:
    /// The strategy of a bot.
    GenericPriestStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// A priest takes diseases and magic away.
class PriestCureStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PriestCureStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "cure".
    std::string const getName() override { return "cure"; }
};

/// A priest uses its strong spells in hard fights.
class PriestBoostStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PriestBoostStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "boost".
    std::string const getName() override { return "boost"; }
};

/// A priest takes undead out of the fight.
class PriestCcStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PriestCcStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "cc".
    std::string const getName() override { return "cc"; }
};

/// A healing priest also fights when nobody needs it.
class PriestHealerDpsStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PriestHealerDpsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "healer dps".
    std::string const getName() override { return "healer dps"; }
};

#endif
