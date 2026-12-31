/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICROGUENONCOMBATSTRATEGY_H
#define PLAYERBOTS_GENERICROGUENONCOMBATSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// What a rogue does outside of a fight.
class GenericRogueNonCombatStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    GenericRogueNonCombatStrategy(PlayerbotAI* botAI);

    /// Its name: "nc".
    std::string const getName() override { return "nc"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
