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
    /// The action "los" of a bot.
    TellLosAction(PlayerbotAI* botAI) : Action(botAI, "los") {}

    /// Shows all, or one kind such as "targets" or "npcs".
    bool Execute(Event event) override;

private:
    /// Shows the names of these units.
    void ListUnits(std::string const title, GuidVector units);
    /// Shows the links of these objects.
    void ListGameObjects(std::string const title, GuidVector gos);
};

/// The order "aura": shows what is on the bot.
class TellAuraAction : public Action
{
public:
    /// The action "aura" of a bot.
    TellAuraAction(PlayerbotAI* botAI) : Action(botAI, "aura") {}

    /// Shows the auras, and writes them to the log.
    virtual bool Execute(Event event);
};

/// Shows how much damage the group should do.
class TellEstimatedDpsAction : public Action
{
public:
    /// The action "tell estimated dps" of a bot.
    TellEstimatedDpsAction(PlayerbotAI* botAI) : Action(botAI, "tell estimated dps") {}

    /// Shows it.
    virtual bool Execute(Event event);
};

/// Shows how good an item is for the bot, as a number.
class TellCalculateItemAction : public Action
{
public:
    /// The action "calculate item" of a bot.
    TellCalculateItemAction(PlayerbotAI* botAI) : Action(botAI, "calculate item") {}

    /// Shows the number for the item in the link, and of what it consists.
    virtual bool Execute(Event event);
};

#endif
