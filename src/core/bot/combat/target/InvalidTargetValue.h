/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_INVALIDTARGETVALUE_H
#define PLAYERBOTS_INVALIDTARGETVALUE_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;
class Unit;

/// Whether the bot should not fight this enemy any more.
class InvalidTargetValue : public BoolCalculatedValue, public Qualified
{
public:
    /// Its name is "invalid target", unless a class that builds on it gives another one.
    InvalidTargetValue(PlayerbotAI* botAI, std::string const name = "invalid target") : BoolCalculatedValue(botAI, name)
    {
    }

    /// Yes when it is dead, gone, held by a spell, not allowed, or out of reach.
    bool Calculate() override;

private:
    /// Is the target too far away and out of sight?
    bool IsLostFromSight(Unit* target);
};

#endif
