/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BATTLEGROUNDSTRATEGY_H
#define PLAYERBOTS_BATTLEGROUNDSTRATEGY_H

#include "PassThroughStrategy.h"

/// The bot joins battlegrounds, and leaves them.
class BGStrategy : public PassThroughStrategy
{
public:
    /// The strategy of a bot.
    BGStrategy(PlayerbotAI* botAI);

    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "bg".
    std::string const getName() override { return "bg"; }
};

/// What a bot does in every battleground.
class BattlegroundStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    BattlegroundStrategy(PlayerbotAI* botAI) : Strategy(botAI) {};

    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "battleground".
    std::string const getName() override { return "battleground"; }
};

/// What a bot does in Warsong Gulch.
class WarsongStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    WarsongStrategy(PlayerbotAI* botAI) : Strategy(botAI) {};

    /// What it is for: everything.
    uint32 GetType() const override { return STRATEGY_TYPE_GENERIC; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Adds its multipliers.
    void InitMultipliers(std::vector<Multiplier*>& multipliers) override;
    /// Its name: "warsong".
    std::string const getName() override { return "warsong"; }
};

/// What a bot does in Alterac Valley.
class AlteracStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    AlteracStrategy(PlayerbotAI* botAI) : Strategy(botAI) {};

    /// What it is for: everything.
    uint32 GetType() const override { return STRATEGY_TYPE_GENERIC; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "alterac".
    std::string const getName() override { return "alterac"; }
};

/// What a bot does in Arathi Basin.
class ArathiStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    ArathiStrategy(PlayerbotAI* botAI) : Strategy(botAI) {};

    /// What it is for: everything.
    uint32 GetType() const override { return STRATEGY_TYPE_GENERIC; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "arathi".
    std::string const getName() override { return "arathi"; }
};

/// What a bot does in Eye of the Storm.
class EyeStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    EyeStrategy(PlayerbotAI* botAI) : Strategy(botAI) {};

    /// What it is for: everything.
    uint32 GetType() const override { return STRATEGY_TYPE_GENERIC; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "eye".
    std::string const getName() override { return "eye"; }
};

/// What a bot does in Isle of Conquest.
class IsleStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    IsleStrategy(PlayerbotAI* botAI) : Strategy(botAI) {};

    /// What it is for: everything.
    uint32 GetType() const override { return STRATEGY_TYPE_GENERIC; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "isle".
    std::string const getName() override { return "isle"; }
};

/// What a bot does in an arena.
class ArenaStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    ArenaStrategy(PlayerbotAI* botAI) : Strategy(botAI) {};

    /// What it is for: everything.
    uint32 GetType() const override { return STRATEGY_TYPE_GENERIC; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "arena".
    std::string const getName() override { return "arena"; }
};

#endif
