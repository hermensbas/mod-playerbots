/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PARTYMEMBERTODISPEL_H
#define PLAYERBOTS_PARTYMEMBERTODISPEL_H

#include "NamedObjectContext.h"
#include "PartyMemberValue.h"

class PlayerbotAI;
class Unit;

/// A member of the group with something bad that the bot can take away.
class PartyMemberToDispel : public PartyMemberValue, public Qualified
{
public:
    /// Its name is "party member to dispel", unless a class that builds on it gives another one.
    PartyMemberToDispel(PlayerbotAI* botAI, std::string const name = "party member to dispel")
        : PartyMemberValue(botAI, name, 1000), Qualified()
    {
    }

protected:
    /// The parameter is the kind and the name of the spell.
    Unit* Calculate() override;
};

#endif
