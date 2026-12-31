/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FOLLOWMASTERSTRATEGY_H
#define PLAYERBOTS_FOLLOWMASTERSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// The bot follows its leader.
class FollowMasterStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    FollowMasterStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI) {}

    /// Its name: "follow".
    std::string const getName() override { return "follow"; }
    /// What it does when nothing else is needed: "follow".
    std::vector<NextAction> getDefaultActions() override;
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
