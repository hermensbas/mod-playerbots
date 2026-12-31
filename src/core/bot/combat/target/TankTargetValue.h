/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TANKTARGETVALUE_H
#define PLAYERBOTS_TANKTARGETVALUE_H

#include "RtiTargetValue.h"

class PlayerbotAI;

/// The enemy that needs a tank most. An icon comes first.
class TankTargetValue : public RtiTargetValue
{
public:
    /// Its name is "tank target", unless a class that builds on it gives another one.
    TankTargetValue(PlayerbotAI* botAI, std::string const name = "tank target") : RtiTargetValue(botAI, "rti", name) {}

    /// What the player ordered, then the icon, then the one that needs a tank most.
    Unit* Calculate() override;
};

#endif
