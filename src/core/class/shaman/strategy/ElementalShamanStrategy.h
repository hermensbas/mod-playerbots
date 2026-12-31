/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ELEMENTALSHAMANSTRATEGY_H
#define PLAYERBOTS_ELEMENTALSHAMANSTRATEGY_H

#include "GenericShamanStrategy.h"

class PlayerbotAI;

/// An elemental shaman: spells from a distance.
class ElementalShamanStrategy : public GenericShamanStrategy
{
public:
    /// The strategy of a bot.
    ElementalShamanStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// What it does when nothing else is needed: "lava burst" and "lightning bolt".
    std::vector<NextAction> getDefaultActions() override;
    /// Its name: "ele".
    std::string const getName() override { return "ele"; }
    /// What it is for: damage, ranged combat.
    uint32 GetType() const override { return STRATEGY_TYPE_DPS | STRATEGY_TYPE_RANGED; }
};

#endif
