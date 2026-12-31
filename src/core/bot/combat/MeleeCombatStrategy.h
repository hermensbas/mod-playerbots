/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_MELEECOMBATSTRATEGY_H
#define PLAYERBOTS_MELEECOMBATSTRATEGY_H

#include "CombatStrategy.h"

class PlayerbotAI;

/// The bot fights near its enemy.
class MeleeCombatStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    MeleeCombatStrategy(PlayerbotAI* botAI) : CombatStrategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// What it is for: fights, melee combat.
    uint32 GetType() const override { return STRATEGY_TYPE_COMBAT | STRATEGY_TYPE_MELEE; }
    /// Its name: "close".
    std::string const getName() override { return "close"; }
};

/// The bot fights from behind its enemy.
class SetBehindCombatStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    SetBehindCombatStrategy(PlayerbotAI* botAI) : CombatStrategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "behind".
    std::string const getName() override { return "behind"; }
};

#endif
