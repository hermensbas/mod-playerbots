/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_JUMPSTRATEGY_H
#define PLAYERBOTS_JUMPSTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// Jumps now and then, for the look of it (from cmangos).
class RpgJumpStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    RpgJumpStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "rpg jump".
    std::string const getName() override { return "rpg jump"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
