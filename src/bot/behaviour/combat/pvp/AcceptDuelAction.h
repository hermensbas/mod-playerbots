/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ACCEPTDUELACTION_H
#define PLAYERBOTS_ACCEPTDUELACTION_H

#include "Action.h"

class PlayerbotAI;

/// The bot says yes to a duel, or no when it is not a fair one.
class AcceptDuelAction : public Action
{
public:
    /// The action "accept duel" of a bot.
    AcceptDuelAction(PlayerbotAI* botAI) : Action(botAI, "accept duel") {}

    /// Accepts, when the other one is not much stronger and the bot is healthy.
    bool Execute(Event event) override;
};

#endif
