/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CHANGESTRATEGYACTION_H
#define PLAYERBOTS_CHANGESTRATEGYACTION_H

#include "Action.h"

class PlayerbotAI;

/// The order "co": the strategies of the bot in a fight.
class ChangeCombatStrategyAction : public Action
{
public:
    /// Its name is "co", unless a class that builds on it gives another one.
    ChangeCombatStrategyAction(PlayerbotAI* botAI, std::string const name = "co") : Action(botAI, name) {}

    /// Reads the order: "+on,-off,~the other way", or "?" to show them.
    bool Execute(Event event) override;
};

/// The order "nc": the strategies of the bot outside of a fight.
class ChangeNonCombatStrategyAction : public Action
{
public:
    /// The action "nc" of a bot.
    ChangeNonCombatStrategyAction(PlayerbotAI* botAI) : Action(botAI, "nc") {}

    /// Reads the order: "+on,-off,~the other way", or "?" to show them.
    bool Execute(Event event) override;
};

/// The order "de": the strategies of a dead bot.
class ChangeDeadStrategyAction : public Action
{
public:
    /// The action "de" of a bot.
    ChangeDeadStrategyAction(PlayerbotAI* botAI) : Action(botAI, "de") {}

    /// Reads the order: "+on,-off,~the other way".
    bool Execute(Event event) override;
};

#endif
