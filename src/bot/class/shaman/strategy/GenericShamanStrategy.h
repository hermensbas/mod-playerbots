/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICSHAMANSTRATEGY_H
#define PLAYERBOTS_GENERICSHAMANSTRATEGY_H

#include "CombatStrategy.h"

class PlayerbotAI;

/// What all shamans do in a fight.
class GenericShamanStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    GenericShamanStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// A shaman takes poison, diseases and curses away, and magic from enemies.
class ShamanCureStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    ShamanCureStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "cure".
    std::string const getName() override { return "cure"; }
};

/// A shaman takes an enemy out of the fight with Hex.
class ShamanCcStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    ShamanCcStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "cc".
    std::string const getName() override { return "cc"; }
};

/// A shaman uses its strong spells in hard fights.
class ShamanBoostStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    ShamanBoostStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "boost".
    std::string const getName() override { return "boost"; }
};

/// A shaman against several enemies.
class ShamanAoeStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    ShamanAoeStrategy(PlayerbotAI* botAI) : CombatStrategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "aoe".
    std::string const getName() override { return "aoe"; }
};

#endif
