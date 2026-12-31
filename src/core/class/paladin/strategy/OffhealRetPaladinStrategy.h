/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_OFFHEALRETPALADINSTRATEGY_H
#define PLAYERBOTS_OFFHEALRETPALADINSTRATEGY_H

#include "GenericPaladinStrategy.h"

class PlayerbotAI;

/// A retribution paladin who also heals.
class OffhealRetPaladinStrategy : public GenericPaladinStrategy
{
public:
    /// The strategy of a bot.
    OffhealRetPaladinStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "offheal".
    std::string const getName() override { return "offheal"; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
    /// What it is for: damage, melee combat.
    uint32 GetType() const override { return STRATEGY_TYPE_DPS | STRATEGY_TYPE_MELEE; }
};

#endif
