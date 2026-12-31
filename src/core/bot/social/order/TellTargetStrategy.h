/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TELLTARGETSTRATEGY_H
#define PLAYERBOTS_TELLTARGETSTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// The bot says it each time when it attacks another enemy.
class TellTargetStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    TellTargetStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "tell target".
    std::string const getName() override { return "tell target"; }
};

#endif
