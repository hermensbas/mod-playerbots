/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RUNAWAYSTRATEGY_H
#define PLAYERBOTS_RUNAWAYSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// The bot walks away when an enemy is too near for its spells.
class RunawayStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    RunawayStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI) {}

    /// Its name: "runaway".
    std::string const getName() override { return "runaway"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
