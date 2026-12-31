/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TANKWARRIORSTRATEGY_H
#define PLAYERBOTS_TANKWARRIORSTRATEGY_H

#include "GenericWarriorStrategy.h"
#include "WarriorTriggers.h"

class PlayerbotAI;

/// A protection warrior: the tank.
class TankWarriorStrategy : public GenericWarriorStrategy
{
public:
    /// The strategy of a bot.
    TankWarriorStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "prot".
    std::string const getName() override { return "prot"; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
    /// What it is for: tanks, melee combat.
    uint32 GetType() const override { return STRATEGY_TYPE_TANK | STRATEGY_TYPE_MELEE; }
};

#endif
