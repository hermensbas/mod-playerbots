/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 *
 * Ported from cmangos-playerbots.
 */

#ifndef PLAYERBOTS_DEADVALUES_H
#define PLAYERBOTS_DEADVALUES_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;

/// A flag that keeps its value until something sets it again. The qualifier is its name.
class BoolManualSetValue : public ManualSetValue<bool>, public Qualified
{
public:
    /// The value "manual bool" of a bot.
    BoolManualSetValue(PlayerbotAI* botAI) : ManualSetValue<bool>(botAI, false, "manual bool") {}

    /// "true" or "false".
    std::string const Format() override { return value ? "true" : "false"; }
};

/// Whether a ghost revives at the graveyard and not at its body.
class ShouldSpiritHealerValue : public BoolCalculatedValue
{
public:
    /// The value "should spirit healer" of a bot.
    ShouldSpiritHealerValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should spirit healer") {}

    /// Yes after too many deaths, or when enemies stand around its body.
    bool Calculate() override;

private:
    // Since when the ghost looks for a safe spot beside its corpse, and from which death that corpse is.
    time_t _looksSince = 0;
    time_t _deathTime = 0;
};

#endif
