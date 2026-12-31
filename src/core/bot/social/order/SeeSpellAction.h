/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SEESPELLACTION_H
#define PLAYERBOTS_SEESPELLACTION_H

#include "MovementActions.h"

class Creature;
class Player;
class PlayerbotAI;
class WorldPosition;

/// The player cast the spell for "rtsc": the bot goes there, or is chosen.
class SeeSpellAction : public MovementAction
{
public:
    /// Its name is "see spell", unless a class that builds on it gives another one.
    SeeSpellAction(PlayerbotAI* botAI, std::string const name = "see spell") : MovementAction(botAI, name) {}

    /// Reads the packet: where the spell was cast, and what it means now.
    bool Execute(Event event) override;

    /// Goes there. `inFormation`: each bot to its own place in the formation.
    virtual bool MoveToSpell(WorldPosition& spellPosition, bool inFormation = true);
    /// Moves the place to where this bot stands in the formation.
    void SetFormationOffset(WorldPosition& spellPosition);

private:
};

#endif
