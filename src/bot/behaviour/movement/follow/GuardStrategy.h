/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GUARDSTRATEGY_H
#define PLAYERBOTS_GUARDSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// The bot guards one place: it fights near it and comes back.
class GuardStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    GuardStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI) {}

    /// Its name: "guard".
    std::string const getName() override { return "guard"; }
    /// What it does when nothing else is needed: "guard".
    std::vector<NextAction> getDefaultActions() override;
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
