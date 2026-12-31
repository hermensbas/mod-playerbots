/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DEBUGSTRATEGY_H
#define PLAYERBOTS_DEBUGSTRATEGY_H

#include "Strategy.h"

/// The bot tells what it does.
class DebugStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    DebugStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// Its name: "debug".
    std::string const getName() override { return "debug"; }
};

/// The bot tells how it moves.
class DebugMoveStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    DebugMoveStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// Its name: "debug move".
    std::string const getName() override { return "debug move"; }
};

/// The bot tells what it does with its day.
class DebugRpgStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    DebugRpgStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// Its name: "debug rpg".
    std::string const getName() override { return "debug rpg"; }
};

/// The bot tells which spells it casts.
class DebugSpellStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    DebugSpellStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// Its name: "debug spell".
    std::string const getName() override { return "debug spell"; }
};

/// Tells the player of the bot everything that the language model sends.
class DebugLlmStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    DebugLlmStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// Its name: "debug llm".
    std::string const getName() override { return "debug llm"; }
};

/// The bot tells what it does for its quests.
class DebugQuestStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    DebugQuestStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// What it is for: outside of fights, fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT | STRATEGY_TYPE_COMBAT; }
    /// Its name: "debug quest".
    std::string const getName() override { return "debug quest"; }
};

#endif
