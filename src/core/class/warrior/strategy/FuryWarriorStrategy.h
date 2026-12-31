/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FURYWARRIORSTRATEGY_H
#define PLAYERBOTS_FURYWARRIORSTRATEGY_H

#include "GenericWarriorStrategy.h"

class PlayerbotAI;

/// A fury warrior: damage with two weapons.
class FuryWarriorStrategy : public GenericWarriorStrategy
{
public:
    /// The strategy of a bot.
    FuryWarriorStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "fury".
    std::string const getName() override { return "fury"; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
    /// What it is for: damage, melee combat.
    uint32 GetType() const override { return STRATEGY_TYPE_DPS | STRATEGY_TYPE_MELEE; }
};

#endif
