/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WAITACTION_H
#define PLAYERBOTS_WAITACTION_H

#include "Action.h"

class PlayerbotAI;

/// From cmangos: "wait 5" does nothing for 5 seconds, and 20 at most.
class WaitAction : public Action
{
public:
    /// The action "wait" of a bot.
    WaitAction(PlayerbotAI* botAI) : Action(botAI, "wait") {}

    /// Waits.
    bool Execute(Event event) override;
};

#endif
