/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ACCEPTRESURRECTACTION_H
#define PLAYERBOTS_ACCEPTRESURRECTACTION_H

#include "Action.h"

class PlayerbotAI;

/// The bot comes back to life when somebody offers it.
class AcceptResurrectAction : public Action
{
public:
    /// The action "accept resurrect" of a bot.
    AcceptResurrectAction(PlayerbotAI* botAI) : Action(botAI, "accept resurrect") {}

    /// Accepts.
    bool Execute(Event event) override;

private:
    // The request packet carries the caster guid once; retries reuse it.
    ObjectGuid _casterGuid;
};

#endif
