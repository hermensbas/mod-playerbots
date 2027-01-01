/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GOACTION_H
#define PLAYERBOTS_GOACTION_H

#include "MovementActions.h"

class PlayerbotAI;
class WorldPosition;

/// The order "go": the bot goes to a place.
class GoAction : public MovementAction
{
public:
    /// The action "Go" of a bot.
    GoAction(PlayerbotAI* botAI) : MovementAction(botAI, "Go") {}

    /// Reads the place: coordinates, an object, a creature or a name.
    bool Execute(Event event) override;

private:
    /// "go to <name>", "go travel <name>" and "go how <name>": an area or a creature, however far it is (from cmangos).
    bool GoToPlace(std::string const& how, std::string const& name);

    /// From cmangos: the new place of a bot that stays or guards. Else it goes back to the old one.
    void MovePlace(float x, float y, float z);

    /// Goes there, and it is its new place.
    bool GoNear(float x, float y, float z);

    /// Tells how to write the order. Always false, so that the caller can return it.
    bool TellUsage();
};

#endif
