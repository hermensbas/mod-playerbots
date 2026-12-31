/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_KITESTRATEGY_H
#define PLAYERBOTS_KITESTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// The bot runs when its enemy attacks it.
class KiteStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    KiteStrategy(PlayerbotAI* botAI);

    /// Its name: "kite".
    std::string const getName() override { return "kite"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
