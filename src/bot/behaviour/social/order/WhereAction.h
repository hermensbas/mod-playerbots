/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WHEREACTION_H
#define PLAYERBOTS_WHEREACTION_H

#include "Action.h"

class PlayerbotAI;

/// From cmangos: "where" tells where the bot is, and what it does. For everybody.
class WhereAction : public Action
{
public:
    /// The action "where" of a bot.
    WhereAction(PlayerbotAI* botAI) : Action(botAI, "where") {}

    /// Whispers it to the one who asks.
    bool Execute(Event event) override;

    /// "north", "northwest" and so on: where something is, seen from here.
    static char const* GetDirection(Position const& from, Position const& to);
};

#endif
