/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DUELSTRATEGY_H
#define PLAYERBOTS_DUELSTRATEGY_H

#include "PassThroughStrategy.h"

class PlayerbotAI;

/// The bot answers when somebody asks it for a duel.
class DuelStrategy : public PassThroughStrategy
{
public:
    /// The strategy of a bot.
    DuelStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "duel".
    std::string const getName() override { return "duel"; }
};

/// The bot asks others for a duel by itself.
class StartDuelStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    StartDuelStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "start duel".
    std::string const getName() override { return "start duel"; }
};

#endif
