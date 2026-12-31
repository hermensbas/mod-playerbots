/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SNARETARGETVALUE_H
#define PLAYERBOTS_SNARETARGETVALUE_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;
class Unit;

/// The enemy that the bot should slow down with this spell.
class SnareTargetValue : public UnitCalculatedValue, public Qualified
{
public:
    /// The value "snare target" of a bot.
    SnareTargetValue(PlayerbotAI* botAI) : UnitCalculatedValue(botAI, "snare target", 1) {}

protected:
    /// First an enemy player, then an attacker that runs away or runs to somebody. nullptr when there is none.
    Unit* Calculate() override;
};

#endif
