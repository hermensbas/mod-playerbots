/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WAITFORATTACKSTRATEGY_H
#define PLAYERBOTS_WAITFORATTACKSTRATEGY_H

#include "Multiplier.h"
#include "Strategy.h"

class PlayerbotAI;

/// At the start of a fight the bot waits some seconds, so that the tank gets the enemy.
class WaitForAttackStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    WaitForAttackStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "wait for attack".
    std::string const getName() override { return "wait for attack"; }

    /// Is the bot still waiting for the tank? Only in the group of a player, and not against players.
    static bool ShouldWait(PlayerbotAI* botAI);
    /// How many seconds it waits.
    static uint8 GetWaitTime(PlayerbotAI* botAI);
    /// How far from the enemy it waits.
    static float GetSafeDistance();
    /// How much nearer or further away is still good.
    static float GetSafeDistanceThreshold() { return 2.5f; }

private:
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Adds its multipliers.
    void InitMultipliers(std::vector<Multiplier*>& multipliers) override;
};

/// Forbids attacks while the bot waits. Potions, heals and crowd control stay.
class WaitForAttackMultiplier : public Multiplier
{
public:
    /// The multiplier "wait for attack" of a bot.
    WaitForAttackMultiplier(PlayerbotAI* botAI) : Multiplier(botAI, "wait for attack") {}

    /// 0 for an attack while the bot waits, else 1.
    float GetValue(Action* action) override;
};

#endif
