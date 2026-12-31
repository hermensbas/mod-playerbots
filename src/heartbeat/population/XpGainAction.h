/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_XPGAINACTION_H
#define PLAYERBOTS_XPGAINACTION_H

#include "Action.h"

class PlayerbotAI;
class Unit;

/// After experience for a kill: tells it in the chat, and starts the count of its deaths again.
class XpGainAction : public Action
{
public:
    /// The action "xp gain" of a bot.
    XpGainAction(PlayerbotAI* botAI) : Action(botAI, "xp gain") {}

    /// Reads the packet and tells it.
    bool Execute(Event event) override;

private:
};

#endif
