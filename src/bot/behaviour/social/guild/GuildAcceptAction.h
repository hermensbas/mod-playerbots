/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GUILDACCEPTACTION_H
#define PLAYERBOTS_GUILDACCEPTACTION_H

#include "Action.h"

class PlayerbotAI;

/// The bot answers an invitation for a guild.
class GuildAcceptAction : public Action
{
public:
    /// The action "guild accept" of a bot.
    GuildAcceptAction(PlayerbotAI* botAI) : Action(botAI, "guild accept") {}

    /// Joins, when it may and wants to.
    bool Execute(Event event) override;
};

#endif
