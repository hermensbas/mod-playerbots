/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICHUNTERNONCOMBATSTRATEGY_H
#define PLAYERBOTS_GENERICHUNTERNONCOMBATSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// What a hunter does outside of a fight.
class GenericHunterNonCombatStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    GenericHunterNonCombatStrategy(PlayerbotAI* botAI);

    /// Its name: "nc".
    std::string const getName() override { return "nc"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// A hunter calls, feeds and heals its pet.
class HunterPetStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    HunterPetStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "pet".
    std::string const getName() override { return "pet"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
