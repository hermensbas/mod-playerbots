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
    GenericMageNonCombatStrategy(PlayerbotAI* botAI);

    std::string const getName() override { return "nc"; }
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The mage keeps Mage Armor on, for mana.
class MageBuffManaStrategy : public Strategy
{
public:
    MageBuffManaStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "bmana"; }
};

/// The mage keeps Molten Armor on, for damage.
class MageBuffDpsStrategy : public Strategy
{
public:
    MageBuffDpsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "bdps"; }
};

/// A mage gives the group its buff, food and water.
class MageBuffStrategy : public Strategy
{
public:
    MageBuffStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "buff"; }
};

#endif
