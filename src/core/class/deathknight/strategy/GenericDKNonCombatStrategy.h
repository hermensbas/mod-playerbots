/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICDKNONCOMBATSTRATEGY_H
#define PLAYERBOTS_GENERICDKNONCOMBATSTRATEGY_H

#include "GenericDKStrategy.h"
#include "NonCombatStrategy.h"

class PlayerbotAI;

/// What a death knight does outside of a fight.
class GenericDKNonCombatStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    GenericDKNonCombatStrategy(PlayerbotAI* botAI);

    /// Its name: "nc".
    std::string const getName() override { return "nc"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
