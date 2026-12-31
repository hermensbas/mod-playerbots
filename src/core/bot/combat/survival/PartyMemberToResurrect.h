/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PARTYMEMBERTORESURRECT_H
#define PLAYERBOTS_PARTYMEMBERTORESURRECT_H

#include "PartyMemberValue.h"

class PlayerbotAI;
class Unit;

/// A dead member of the group that nobody helps yet.
class PartyMemberToResurrect : public PartyMemberValue
{
public:
    /// Its name is "party member to resurrect", unless a class that builds on it gives another one.
    PartyMemberToResurrect(PlayerbotAI* botAI, std::string const name = "party member to resurrect")
        : PartyMemberValue(botAI, name)
    {
    }

protected:
    /// nullptr in a battleground, where the spirit healers do it.
    Unit* Calculate() override;
};

#endif
