/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 *
 * Ported from cmangos-playerbots.
 */

#ifndef PLAYERBOTS_STUCKVALUES_H
#define PLAYERBOTS_STUCKVALUES_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;

// Seconds since the value that the qualifier names has changed, for a value that remembers its changes.
class TimeSinceLastChangeValue : public Uint32CalculatedValue, public Qualified
{
public:
    TimeSinceLastChangeValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "time since last change") {}

    uint32 Calculate() override;
};

// The distance in yards to the farthest logged position, or 0 when the log does not go back the number of
// seconds in the qualifier.
class DistanceMovedSinceValue : public Uint32CalculatedValue, public Qualified
{
public:
    DistanceMovedSinceValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "distance moved since") {}

    uint32 Calculate() override;
};

#endif
