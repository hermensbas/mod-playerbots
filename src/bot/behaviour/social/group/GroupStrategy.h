/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GROUPSTRATEGY_H
#define PLAYERBOTS_GROUPSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// World bots invite each other, and leave when the group is no use any more.
class GroupStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    GroupStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI) {}

    /// Its name: "group".
    std::string const getName() override { return "group"; }
    /// What it is for: everything.
    uint32 GetType() const override { return STRATEGY_TYPE_GENERIC; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
