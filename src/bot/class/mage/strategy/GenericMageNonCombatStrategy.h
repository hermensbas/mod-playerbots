/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICMAGENONCOMBATSTRATEGY_H
#define PLAYERBOTS_GENERICMAGENONCOMBATSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// What a mage does outside of a fight.
class GenericMageNonCombatStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    GenericMageNonCombatStrategy(PlayerbotAI* botAI);

    /// Its name: "nc".
    std::string const getName() override { return "nc"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The mage keeps Mage Armor on, for mana.
class MageBuffManaStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    MageBuffManaStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "bmana".
    std::string const getName() override { return "bmana"; }
};

/// The mage keeps Molten Armor on, for damage.
class MageBuffDpsStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    MageBuffDpsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "bdps".
    std::string const getName() override { return "bdps"; }
};

/// A mage gives the group its buff, food and water.
class MageBuffStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    MageBuffStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "buff".
    std::string const getName() override { return "buff"; }
};

#endif
