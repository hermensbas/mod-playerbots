/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_HEALPALADINSTRATEGY_H
#define PLAYERBOTS_HEALPALADINSTRATEGY_H

#include "GenericPaladinStrategy.h"

class PlayerbotAI;

/// A holy paladin: the healer.
class HealPaladinStrategy : public GenericPaladinStrategy
{
public:
    /// The strategy of a bot.
    HealPaladinStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "holy".
    std::string const getName() override { return "holy"; }
    /// What it does when nothing else is needed: "judgement of light".
    std::vector<NextAction> getDefaultActions() override;
    /// What it is for: healing, ranged combat.
    uint32 GetType() const override { return STRATEGY_TYPE_HEAL | STRATEGY_TYPE_RANGED; }
};

#endif
