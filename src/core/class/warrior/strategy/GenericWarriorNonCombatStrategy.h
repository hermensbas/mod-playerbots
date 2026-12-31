/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICWARRIORNONCOMBATSTRATEGY_H
#define PLAYERBOTS_GENERICWARRIORNONCOMBATSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// What a warrior does outside of a fight.
class GenericWarriorNonCombatStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    GenericWarriorNonCombatStrategy(PlayerbotAI* botAI);

    /// Its name: "nc".
    std::string const getName() override { return "nc"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
