/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_JUMPACTION_H
#define PLAYERBOTS_JUMPACTION_H

#include "JumpArc.h"
#include "MovementActions.h"
#include "NamedObjectContext.h"

/// A jump for the look of it, from cmangos: in place, "forward", "back" or "random". The jumps down after a player or
/// an enemy are in MovementAction::JumpDown.
class JumpAction : public MovementAction, public Qualified
{
public:
    /// The action "jump" of a bot.
    JumpAction(PlayerbotAI* botAI) : MovementAction(botAI, "jump"), Qualified() {}

    /// Jumps, when there is ground to land on.
    bool Execute(Event event) override;
    /// Yes when it stands on the ground and can move.
    bool isUseful() override;
    /// The bot goes on with its way after the jump.
    bool ShouldReactionInterruptMovement() const override { return false; }

private:
    /// `isOnItsWay`: the bot goes on with its way after the jump.
    JumpArc GetArc(float angle, float speed, bool isOnItsWay) const;
};

#endif
