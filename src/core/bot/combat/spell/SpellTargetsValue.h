/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SPELLTARGETSVALUE_H
#define PLAYERBOTS_SPELLTARGETSVALUE_H

#include <vector>

#include "ObjectGuid.h"
#include "Value.h"

class Player;
class PlayerbotAI;

/**
 * The members that the player chose for a kind of spell (from cmangos). The name is that of the command: "boost
 * target", "revive target" or "buff target". While one of them is in the group, such a spell is only for them.
 */
class SpellTargetsValue : public ManualSetValue<GuidVector>
{
public:
    /// `name`: the name of the list.
    SpellTargetsValue(PlayerbotAI* botAI, std::string const& name) : ManualSetValue<GuidVector>(botAI, {}, name) {}

    /// Did the player choose somebody who is still in the group?
    static bool HasOrder(PlayerbotAI* botAI, std::string const& name);
    /// Those that a spell can reach.
    static std::vector<Player*> GetNear(PlayerbotAI* botAI, std::string const& name);
};

#endif
