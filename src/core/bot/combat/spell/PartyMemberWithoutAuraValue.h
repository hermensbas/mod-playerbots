/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PARTYMEMBERWITHOUTAURAVALUE_H
#define PLAYERBOTS_PARTYMEMBERWITHOUTAURAVALUE_H

#include "NamedObjectContext.h"
#include "PartyMemberValue.h"

class PlayerbotAI;
class Unit;

/// A member of the group that does not have this buff.
class PartyMemberWithoutAuraValue : public PartyMemberValue, public Qualified
{
public:
    /// Its name is "party member without aura", unless a class that builds on it gives another one.
    PartyMemberWithoutAuraValue(PlayerbotAI* botAI, std::string const name = "party member without aura")
        : PartyMemberValue(botAI, name)
    {
    }

protected:
    /// First somebody of the group, then in a town somebody near.
    Unit* Calculate() override;
};

#endif
