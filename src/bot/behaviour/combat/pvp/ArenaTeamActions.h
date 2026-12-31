/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ARENATEAMACTIONS_H
#define PLAYERBOTS_ARENATEAMACTIONS_H

#include "Action.h"

class PlayerbotAI;

/// The bot joins an arena team that invites it.
class ArenaTeamAcceptAction : public Action
{
public:
    /// The action "arena team accept" of a bot.
    ArenaTeamAcceptAction(PlayerbotAI* botAI) : Action(botAI, "arena team accept") {}

    /// Accepts, when the bot is in no team of this size.
    bool Execute(Event event) override;
};

#endif
