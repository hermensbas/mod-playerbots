/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RTSCSTRATEGY_H
#define PLAYERBOTS_RTSCSTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// The player moves the bot with a spell on the ground. The action does the work.
class RTSCStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    RTSCStrategy(PlayerbotAI* botAI);

    /// Its name: "rtsc".
    std::string const getName() override { return "rtsc"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
