/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ENHANCEMENTSHAMANSTRATEGY_H
#define PLAYERBOTS_ENHANCEMENTSHAMANSTRATEGY_H

#include "GenericShamanStrategy.h"

class PlayerbotAI;

/// An enhancement shaman: damage near the enemy.
class EnhancementShamanStrategy : public GenericShamanStrategy
{
public:
    /// The strategy of a bot.
    EnhancementShamanStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
    /// Its name: "enh".
    std::string const getName() override { return "enh"; }
    /// What it is for: damage, melee combat.
    uint32 GetType() const override { return STRATEGY_TYPE_DPS | STRATEGY_TYPE_MELEE; }
};

#endif
