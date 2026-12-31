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
    SurveyAction(PlayerbotAI* botAI) : Action(botAI, "survey") {}

    bool Execute(Event event) override;
};

/// "find [object]": the bot goes there and waits.
class FindObjectAction : public PositionsResetAction
{
public:
    FindObjectAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "find") {}

    bool Execute(Event event) override;
};

/// "get [object]": the bot collects or opens it, and comes back ("fetch object" of the strategy "fetch").
class GetObjectAction : public Action
{
public:
    GetObjectAction(PlayerbotAI* botAI) : Action(botAI, "get") {}

    bool Execute(Event event) override;
};

/// The bot goes to an object, uses it, and comes back.
class FetchObjectAction : public Action
{
public:
    FetchObjectAction(PlayerbotAI* botAI) : Action(botAI, "fetch object") {}

    bool isUseful() override;
    bool Execute(Event event) override;

private:
    void ComeBack();
};

#endif
