/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_MAINTENANCESTRATEGY_H
#define PLAYERBOTS_MAINTENANCESTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// The bot cares for itself: its quest log, recipes, boxes and gear.
class MaintenanceStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    MaintenanceStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI) {}

    /// Its name: "maintenance".
    std::string const getName() override { return "maintenance"; }
    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
