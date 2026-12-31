/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 *
 * Ported from cmangos-playerbots.
 */

#ifndef PLAYERBOTS_UNSTUCKACTION_H
#define PLAYERBOTS_UNSTUCKACTION_H

#include "Action.h"
#include "MovementActions.h"

class PlayerbotAI;

/// Frees a stuck bot. The trigger decides how: a reset first, later the hearthstone, or repop without one.
class UnstuckAction : public Action
{
public:
    UnstuckAction(PlayerbotAI* botAI) : Action(botAI, "unstuck") {}

    bool Execute(Event event) override;
};

/// Ends a fight in which nobody loses health, so the bot chooses again.
class DropStandoffAction : public Action
{
public:
    DropStandoffAction(PlayerbotAI* botAI) : Action(botAI, "drop standoff") {}

    bool Execute(Event event) override;
};

/// Ends a movement loop: the bot drops the target that it cannot reach, jumps down, or gives up its trip.
class ReleaseStuckMovementAction : public MovementAction
{
public:
    ReleaseStuckMovementAction(PlayerbotAI* botAI) : MovementAction(botAI, "release stuck movement") {}

    bool Execute(Event event) override;
};

#endif
