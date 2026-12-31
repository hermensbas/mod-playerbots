/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef _PLAYERBOT_REACTIONSTRATEGY_H
#define _PLAYERBOT_REACTIONSTRATEGY_H

#include "Strategy.h"

/// The base for strategies of the reaction engine.
class ReactionStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    ReactionStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}
    /// Its name: "react".
    std::string const getName() override { return "react"; }
    /// It belongs to the engine for urgent things.
    uint32 GetType() const override { return STRATEGY_TYPE_REACTION; }

protected:
    /// Adds its triggers for the engine that reacts at once.
    void InitReactionTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
