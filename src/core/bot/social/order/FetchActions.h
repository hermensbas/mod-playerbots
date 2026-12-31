/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FETCHACTIONS_H
#define PLAYERBOTS_FETCHACTIONS_H

#include "ChatShortcutActions.h"

class GameObject;
class PlayerbotAI;

/// From cmangos: "survey" tells what the bot can collect here.
class SurveyAction : public Action
{
public:
    /// The action "survey" of a bot.
    SurveyAction(PlayerbotAI* botAI) : Action(botAI, "survey") {}

    /// Shows them, and how far each is away.
    bool Execute(Event event) override;
};

/// "find [object]": the bot goes there and waits.
class FindObjectAction : public PositionsResetAction
{
public:
    /// The action "find" of a bot.
    FindObjectAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "find") {}

    /// Goes there, and stays from now on.
    bool Execute(Event event) override;
};

/// "get [object]": the bot collects or opens it, and comes back ("fetch object" of the strategy "fetch").
class GetObjectAction : public Action
{
public:
    /// The action "get" of a bot.
    GetObjectAction(PlayerbotAI* botAI) : Action(botAI, "get") {}

    /// Begins with it.
    bool Execute(Event event) override;
};

/// The bot goes to an object, uses it, and comes back.
class FetchObjectAction : public Action
{
public:
    /// The action "fetch object" of a bot.
    FetchObjectAction(PlayerbotAI* botAI) : Action(botAI, "fetch object") {}

    /// Yes when it casts nothing and does not fight.
    bool isUseful() override;
    /// Goes one step on. Gives up after some time.
    bool Execute(Event event) override;

private:
    /// Ends it, and goes on as before the order.
    void ComeBack();
};

#endif
