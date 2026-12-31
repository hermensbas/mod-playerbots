/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICPALADINSTRATEGY_H
#define PLAYERBOTS_GENERICPALADINSTRATEGY_H

#include "CombatStrategy.h"

class PlayerbotAI;

/// What all paladins do in a fight.
class GenericPaladinStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    GenericPaladinStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "paladin".
    std::string const getName() override { return "paladin"; }
};

/// A paladin takes poison, diseases and magic away.
class PaladinCureStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PaladinCureStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "cure".
    std::string const getName() override { return "cure"; }
};

/// Empty: a paladin has no strong spells here.
class PaladinBoostStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PaladinBoostStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "boost".
    std::string const getName() override { return "boost"; }
};

/// A paladin scares undead and demons away.
class PaladinCcStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PaladinCcStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "cc".
    std::string const getName() override { return "cc"; }
};

/// A healing paladin also fights when nobody needs it.
class PaladinHealerDpsStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PaladinHealerDpsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "healer dps".
    std::string const getName() override { return "healer dps"; }
};

#endif
