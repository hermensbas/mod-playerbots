/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CUSTOMSTRATEGYEDITACTION_H
#define PLAYERBOTS_CUSTOMSTRATEGYEDITACTION_H

#include "Action.h"

class PlayerbotAI;

/// The order "cs": a player writes strategies of their own.
class CustomStrategyEditAction : public Action
{
public:
    /// The action "cs" of a bot.
    CustomStrategyEditAction(PlayerbotAI* botAI) : Action(botAI, "cs") {}

    /// Reads the order: shows a strategy, or changes a line of it.
    bool Execute(Event event) override;

private:
    /// Shows the names of all strategies, and how to use the order.
    bool PrintHelp();
    /// Shows one line.
    bool PrintActionLine(uint32 idx, std::string const command);
    /// Shows all lines of a strategy.
    bool Print(std::string const name);
    /// Changes a line, or deletes it when the text is empty.
    bool Edit(std::string const name, uint32 idx, std::string const command);
};

#endif
