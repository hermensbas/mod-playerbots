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
    BoolManualSetValue(PlayerbotAI* botAI) : ManualSetValue<bool>(botAI, false, "manual bool") {}

    std::string const Format() override { return value ? "true" : "false"; }
};

/// Whether a ghost revives at the graveyard and not at its body.
class ShouldSpiritHealerValue : public BoolCalculatedValue
{
public:
    ShouldSpiritHealerValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should spirit healer") {}

    bool Calculate() override;
};

#endif
