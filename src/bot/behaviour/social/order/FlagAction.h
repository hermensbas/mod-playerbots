/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FLAGACTION_H
#define PLAYERBOTS_FLAGACTION_H

#include "Action.h"

class PlayerbotAI;

/// The order "flag": shows or hides the cloak and helmet, and switches PvP.
class FlagAction : public Action
{
public:
    /// The action "flag" of a bot.
    FlagAction(PlayerbotAI* botAI) : Action(botAI, "flag") {}

    /// Reads the order and does it.
    bool Execute(Event event) override;

private:
    /// Tells how to use the order.
    bool TellUsage();
};

#endif
