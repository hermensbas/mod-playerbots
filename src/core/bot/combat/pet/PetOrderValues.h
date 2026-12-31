/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PETORDERVALUES_H
#define PLAYERBOTS_PETORDERVALUES_H

#include <map>

#include "Value.h"

class PlayerbotAI;

/// What the player chose with "pet autocast <spell>": the first rank of the spell, and whether the pet uses it.
using PetAutocast = std::map<uint32, bool>;

/// The spells of the pet that a player switched on or off.
class PetAutocastValue : public ManualSetValue<PetAutocast&>
{
public:
    /// The value "pet autocast" of a bot.
    PetAutocastValue(PlayerbotAI* botAI) : ManualSetValue<PetAutocast&>(botAI, _spells, "pet autocast") {}

private:
    PetAutocast _spells;
};

/// After "pet dismiss" the bot calls no pet until "pet call".
class PetDismissedValue : public ManualSetValue<bool>
{
public:
    /// The value "pet dismissed" of a bot.
    PetDismissedValue(PlayerbotAI* botAI) : ManualSetValue<bool>(botAI, false, "pet dismissed") {}
};

#endif
