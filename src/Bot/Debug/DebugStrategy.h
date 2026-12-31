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
    DebugStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    std::string const getName() override { return "debug"; }
};

/// The bot tells how it moves.
class DebugMoveStrategy : public Strategy
{
public:
    DebugMoveStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    std::string const getName() override { return "debug move"; }
};

/// The bot tells what it does with its day.
class DebugRpgStrategy : public Strategy
{
public:
    DebugRpgStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    std::string const getName() override { return "debug rpg"; }
};

/// The bot tells which spells it casts.
class DebugSpellStrategy : public Strategy
{
public:
    DebugSpellStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    std::string const getName() override { return "debug spell"; }
};

/// Tells the player of the bot everything that the language model sends.
class DebugLlmStrategy : public Strategy
{
public:
    DebugLlmStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    std::string const getName() override { return "debug llm"; }
};

/// The bot tells what it does for its quests.
class DebugQuestStrategy : public Strategy
{
public:
    DebugQuestStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT | STRATEGY_TYPE_COMBAT; }
    std::string const getName() override { return "debug quest"; }
};

#endif
