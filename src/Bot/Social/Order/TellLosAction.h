/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TELLLOSACTION_H
#define PLAYERBOTS_TELLLOSACTION_H

#include "Action.h"

class PlayerbotAI;

/// The order "los": shows what the bot sees.
class TellLosAction : public Action
{
public:
    TellLosAction(PlayerbotAI* botAI) : Action(botAI, "los") {}

    bool Execute(Event event) override;

private:
    void ListUnits(std::string const title, GuidVector units);
    void ListGameObjects(std::string const title, GuidVector gos);
};

/// The order "aura": shows what is on the bot.
class TellAuraAction : public Action
{
public:
    TellAuraAction(PlayerbotAI* botAI) : Action(botAI, "aura") {}

    virtual bool Execute(Event event);
};

/// Shows how much damage the group should do.
class TellEstimatedDpsAction : public Action
{
public:
    TellEstimatedDpsAction(PlayerbotAI* botAI) : Action(botAI, "tell estimated dps") {}

    virtual bool Execute(Event event);
};

/// Shows how good an item is for the bot, as a number.
class TellCalculateItemAction : public Action
{
public:
    TellCalculateItemAction(PlayerbotAI* botAI) : Action(botAI, "calculate item") {}

    virtual bool Execute(Event event);
};

#endif
