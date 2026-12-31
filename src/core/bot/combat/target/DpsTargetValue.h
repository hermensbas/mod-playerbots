/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DPSTARGETVALUE_H
#define PLAYERBOTS_DPSTARGETVALUE_H

#include "RtiTargetValue.h"

class PlayerbotAI;

/// The best enemy for a damage dealer. An icon comes first.
class DpsTargetValue : public RtiTargetValue
{
public:
    /// `type`: which icon counts: "rti" or "rti cc".
    DpsTargetValue(PlayerbotAI* botAI, std::string const type = "rti", std::string const name = "dps target")
        : RtiTargetValue(botAI, type, name)
    {
    }

    /// What the player ordered, then the icon, then the best one for its class.
    Unit* Calculate() override;
};

/// The best enemy for spells on an area. An icon comes first.
class DpsAoeTargetValue : public RtiTargetValue
{
public:
    /// `type`: which icon counts: "rti" or "rti cc".
    DpsAoeTargetValue(PlayerbotAI* botAI, std::string const type = "rti", std::string const name = "dps aoe target")
        : RtiTargetValue(botAI, type, name)
    {
    }

    /// The icon, then the enemy with the most health.
    Unit* Calculate() override;
};

#endif
