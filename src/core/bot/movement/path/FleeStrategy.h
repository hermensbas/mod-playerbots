/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FLEESTRATEGY_H
#define PLAYERBOTS_FLEESTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// A bot without a group runs away from a fight that it cannot win (cmangos FleeStrategy).
class FleeStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    FleeStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "flee".
    std::string const getName() override { return "flee"; }
};

#endif
