/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PETSACTION_H
#define PLAYERBOTS_PETSACTION_H

#include "Action.h"
#include <string>

class PlayerbotAI;
class SpellInfo;

/// The order "pet": attack, follow, stay, stances, call, dismiss and its spells.
class PetsAction : public Action
{
public:
    /// Its name is "", unless a class that builds on it gives another one.
    PetsAction(PlayerbotAI* botAI, std::string const& defaultCmd = "") : Action(botAI, "pet"), defaultCmd(defaultCmd) {}

    /// Reads the order and does it.
    bool Execute(Event event) override;

    /// The other way around, and it stays so.
    static void ChangeAutocast(PlayerbotAI* botAI, SpellInfo const* spellInfo);

private:
    /// Calls the pet back that was sent away.
    bool Call();
    /// Sends the pet away, until the order "call".
    bool Dismiss();
    /// Switches this spell of the pet on or off, and remembers it as an order.
    bool ChangeAutocastOf(std::string const& spell);

    std::string defaultCmd;
};

/// Switches on the spells that a pet should use by itself, and the others off.
class TogglePetSpellAutoCastAction : public Action
{
public:
    /// The action "toggle pet spell" of a bot.
    TogglePetSpellAutoCastAction(PlayerbotAI* botAI) : Action(botAI, "toggle pet spell") {}
    /// Sets the spells of all pets and helpers.
    virtual bool Execute(Event event) override;
};

/// Sends the pet to the enemy of the bot.
class PetAttackAction : public Action
{
public:
    /// The action "pet attack" of a bot.
    PetAttackAction(PlayerbotAI* botAI) : Action(botAI, "pet attack") {}
    /// Sends the pet, unless it is passive.
    virtual bool Execute(Event event) override;
};

/// Gives the pet its stance.
class SetPetStanceAction : public Action
{
public:
    /// The action "set pet stance" of a bot.
    SetPetStanceAction(PlayerbotAI* botAI) : Action(botAI, "set pet stance") {}

    /// Sets the stance of the pet and of all helpers.
    bool Execute(Event event) override;
};

#endif
