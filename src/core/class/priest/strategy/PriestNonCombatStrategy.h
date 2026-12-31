/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PRIESTNONCOMBATSTRATEGY_H
#define PLAYERBOTS_PRIESTNONCOMBATSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// What a priest does outside of a fight.
class PriestNonCombatStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    PriestNonCombatStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "nc".
    std::string const getName() override { return "nc"; }
};

/// A priest gives its buffs to the group.
class PriestBuffStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    PriestBuffStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "buff".
    std::string const getName() override { return "buff"; }
};

/// A priest keeps Shadow Protection on the group.
class PriestShadowResistanceStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    PriestShadowResistanceStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "rshadow".
    std::string const getName() override { return "rshadow"; }
};

#endif
