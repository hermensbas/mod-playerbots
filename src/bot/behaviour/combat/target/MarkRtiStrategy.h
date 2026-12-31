/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_MARKRTISTRATEGY_H
#define PLAYERBOTS_MARKRTISTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// The bot puts an icon on the enemy that the group should kill first.
class MarkRtiStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    MarkRtiStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "mark rti".
    std::string const getName() override { return "mark rti"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
