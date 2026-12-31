/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ESTIMATEDLIFETIMEVALUE_H
#define PLAYERBOTS_ESTIMATEDLIFETIMEVALUE_H

#include "NamedObjectContext.h"
#include "PossibleTargetsValue.h"
#include "TargetValue.h"
#include "Value.h"

class PlayerbotAI;
class Unit;

/// [target health] / [expected group single target dps] = [expected lifetime]
/// Is a spell over time worth it? As in cmangos, an enemy player gets it unless he is nearly dead: he heals himself,
/// runs away and gets heals from others.
bool LivesLongEnough(PlayerbotAI* botAI, Unit* target, float seconds);

/// How much damage the group does in a second, by its levels and gear.
class EstimatedGroupDpsValue : public FloatCalculatedValue
{
public:
    /// The value "estimated group dps" of a bot, looked up again after 20 seconds.
    EstimatedGroupDpsValue(PlayerbotAI* botAI)
        : FloatCalculatedValue(botAI, "estimated group dps", 20 * IN_MILLISECONDS)
    {
    }

public:
    /// An estimate: tanks and healers count less.
    float Calculate() override;

protected:
    /// The usual damage in a second at this level.
    float GetBasicDps(uint32 level);
    /// The usual gear at this level.
    float GetBasicGs(uint32 level);
};

#endif
