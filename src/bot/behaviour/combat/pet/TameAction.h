/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TAMEACTION_H
#define PLAYERBOTS_TAMEACTION_H

#include "Action.h"
#include "PlayerbotFactory.h"
#include <string>

class PlayerbotAI;

/// The order "tame": a hunter gets a pet by name, number or family, or gives it another name.
class TameAction : public Action
{
public:
    /// The action "tame" of a bot.
    TameAction(PlayerbotAI* botAI) : Action(botAI, "tame") {}

    /// Reads the order and does it.
    bool Execute(Event event) override;

private:
    /// Gets a pet by the name of the creature.
    bool SetPetByName(std::string const& name);
    /// Gets a pet by the number of the creature.
    bool SetPetById(uint32 id);
    /// Gets a random pet of this family.
    bool SetPetByFamily(std::string const& family);
    /// Gives the pet another name.
    bool RenamePet(std::string const& newName);
    /// Makes the new pet, with its level, talents and spells.
    bool CreateAndSetPet(uint32 creatureEntry);
    /// Gives the pet up for ever.
    bool AbandonPet();

    std::string lastPetName;
    uint32 lastPetId = 0;
};

#endif
