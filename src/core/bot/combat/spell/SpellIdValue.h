/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SPELLIDVALUE_H
#define PLAYERBOTS_SPELLIDVALUE_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;

/// The number of a spell that the bot knows, by its name or link: the best rank.
class SpellIdValue : public CalculatedValue<uint32>, public Qualified
{
public:
    /// The value "spell id" of a bot, looked up again after 20 seconds.
    SpellIdValue(PlayerbotAI* botAI);

    /// 0 when the bot does not know it.
    uint32 Calculate() override;
};

/// The number of a spell of the vehicle, by its name.
class VehicleSpellIdValue : public CalculatedValue<uint32>, public Qualified
{
public:
    /// The value "vehicle spell id" of a bot.
    VehicleSpellIdValue(PlayerbotAI* botAI);

    /// 0 when the vehicle has no such spell.
    uint32 Calculate() override;
};

#endif
