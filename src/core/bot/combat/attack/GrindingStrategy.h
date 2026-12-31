/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GRINDINGSTRATEGY_H
#define PLAYERBOTS_GRINDINGSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// Without an enemy the bot looks for one of its level.
class GrindingStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    GrindingStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI) {}

    /// Its name: "grind".
    std::string const getName() override { return "grind"; }
    /// What it is for: damage.
    uint32 GetType() const override { return STRATEGY_TYPE_DPS; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The bot walks around without a goal.
class MoveRandomStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    MoveRandomStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI) {}
    /// Its name: "move random".
    std::string const getName() override { return "move random"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};
#endif
