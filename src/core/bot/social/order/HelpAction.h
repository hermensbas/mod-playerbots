/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_HELPACTION_H
#define PLAYERBOTS_HELPACTION_H

#include "Action.h"
#include <set>
#include <string>

class PlayerbotAI;

/// The order "help": shows all orders and strategies.
class HelpAction : public Action
{
public:
    /// The action "help" of a bot.
    HelpAction(PlayerbotAI* botAI) : Action(botAI, "help") {}

    /// Shows them.
    bool Execute(Event event) override;

private:
    /// Shows all words that the bot listens to.
    void TellChatCommands();
    /// Shows the strategies for its class.
    void TellStrategies();
    /// In several messages: the chat window cuts off a long one.
    void TellList(std::string const& title, std::set<std::string> const& words);
};

#endif
