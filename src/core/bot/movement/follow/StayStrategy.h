/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_STAYSTRATEGY_H
#define PLAYERBOTS_STAYSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// The bot stays at one place.
class StayStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    StayStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "stay".
    std::string const getName() override { return "stay"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// What it does when nothing else is needed: "stay".
    std::vector<NextAction> getDefaultActions() override;
};

/// The bot sits down when it stands still for some time.
class SitStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    SitStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI) {}

    /// Its name: "sit".
    std::string const getName() override { return "sit"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
