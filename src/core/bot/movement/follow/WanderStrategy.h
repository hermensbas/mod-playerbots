/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WANDERSTRATEGY_H
#define PLAYERBOTS_WANDERSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// From cmangos: follows loosely. The bot only comes after its player when it is some yards away and has nothing else
/// to do, and is free to do things near the player.
class WanderStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    WanderStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI) {}

    /// Its name: "wander".
    std::string const getName() override { return "wander"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
