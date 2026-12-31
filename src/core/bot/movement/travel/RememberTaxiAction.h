/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_REMEMBERTAXIACTION_H
#define PLAYERBOTS_REMEMBERTAXIACTION_H

#include "Action.h"

class PlayerbotAI;

/// Remembers which flight the leader takes.
class RememberTaxiAction : public Action
{
public:
    /// The action "remember taxi" of a bot.
    RememberTaxiAction(PlayerbotAI* botAI) : Action(botAI, "remember taxi") {}

    /// Reads the packet, and remembers the flight.
    bool Execute(Event event) override;
};

#endif
