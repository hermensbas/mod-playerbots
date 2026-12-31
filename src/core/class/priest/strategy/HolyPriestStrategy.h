/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_HOLYPRIESTSTRATEGY_H
#define PLAYERBOTS_HOLYPRIESTSTRATEGY_H

#include "GenericPriestStrategy.h"

class PlayerbotAI;

/// A holy priest who does damage.
class HolyDpsPriestStrategy : public GenericPriestStrategy
{
public:
    /// The strategy of a bot.
    HolyDpsPriestStrategy(PlayerbotAI* botAI);

    /// What it does when nothing else is needed: "smite", "mana burn" and "starshards".
    std::vector<NextAction> getDefaultActions() override;
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "holy dps".
    std::string const getName() override { return "holy dps"; }
    /// What it is for: damage, ranged combat.
    uint32 GetType() const override { return STRATEGY_TYPE_DPS | STRATEGY_TYPE_RANGED; }
};

/// A holy priest: the healer.
class HolyHealPriestStrategy : public GenericPriestStrategy
{
public:
    /// The strategy of a bot.
    HolyHealPriestStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// What it does when nothing else is needed: "shoot".
    std::vector<NextAction> getDefaultActions() override;
    /// Its name: "holy heal".
    std::string const getName() override { return "holy heal"; }
    /// What it is for: healing, ranged combat.
    uint32 GetType() const override { return STRATEGY_TYPE_HEAL | STRATEGY_TYPE_RANGED; }
};

#endif
