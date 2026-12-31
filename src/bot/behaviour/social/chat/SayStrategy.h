/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SAYSTRATEGY_H
#define PLAYERBOTS_SAYSTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// The bot says when it is low on health, mana or ammunition, and more.
class SayStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    SayStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "say".
    std::string const getName() override { return "say"; }
};

#endif
