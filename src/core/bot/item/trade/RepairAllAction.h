/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_REPAIRALLACTION_H
#define PLAYERBOTS_REPAIRALLACTION_H

#include "Action.h"

class PlayerbotAI;

/// The order "repair": the bot has all its gear repaired.
class RepairAllAction : public Action
{
public:
    /// The action "repair" of a bot.
    RepairAllAction(PlayerbotAI* botAI) : Action(botAI, "repair") {}

    /// Has it done by the first one near it who can.
    bool Execute(Event event) override;
};

#endif
