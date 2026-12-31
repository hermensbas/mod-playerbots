/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GREETACTION_H
#define PLAYERBOTS_GREETACTION_H

#include "Action.h"

class PlayerbotAI;

/// The bot greets a player whom it sees for the first time.
class GreetAction : public Action
{
public:
    /// The action "greet" of a bot.
    GreetAction(PlayerbotAI* botAI);

    /// Turns to the player and greets them, and remembers that.
    bool Execute(Event event) override;
};

#endif
