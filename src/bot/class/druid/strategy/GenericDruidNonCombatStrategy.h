/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICDRUIDNONCOMBATSTRATEGY_H
#define PLAYERBOTS_GENERICDRUIDNONCOMBATSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// What a druid does outside of a fight.
class GenericDruidNonCombatStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    GenericDruidNonCombatStrategy(PlayerbotAI* botAI);

    /// Its name: "nc".
    std::string const getName() override { return "nc"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// A druid gives its buffs to the group.
class GenericDruidBuffStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    GenericDruidBuffStrategy(PlayerbotAI* botAI);

    /// Its name: "buff".
    std::string const getName() override { return "buff"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
