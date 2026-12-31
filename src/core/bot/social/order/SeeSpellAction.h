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
    SeeSpellAction(PlayerbotAI* botAI, std::string const name = "see spell") : MovementAction(botAI, name) {}

    bool Execute(Event event) override;

    virtual bool MoveToSpell(WorldPosition& spellPosition, bool inFormation = true);
    void SetFormationOffset(WorldPosition& spellPosition);

private:
};

#endif
