/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LOCKPICKACTION_H
#define PLAYERBOTS_LOCKPICKACTION_H

#include "MovementActions.h"

class PlayerbotAI;

/// "lockpick", from the original mod-playerbots: a rogue chooses the locked door or chest nearest to its player.
class LockpickAction : public Action
{
public:
    /// The action "lockpick" of a bot.
    LockpickAction(PlayerbotAI* botAI) : Action(botAI, "lockpick") {}

    /// Remembers it as the target.
    bool Execute(Event event) override;
};

/// The rogue walks to that door or chest and opens it. That takes several turns.
class PickLockTargetAction : public MovementAction
{
public:
    /// The action "pick lock target" of a bot.
    PickLockTargetAction(PlayerbotAI* botAI) : MovementAction(botAI, "pick lock target") {}

    /// Goes one step on: walks there, opens it, or gives up.
    bool Execute(Event event) override;

private:
    /// Tells the player. Always false, so that the caller can return it.
    bool GiveUp();
};

#endif
