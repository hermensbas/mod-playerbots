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
#include <ctime>
#include <vector>

class PlayerbotAI;

/// Seconds since the value that the qualifier names has changed, for a value that remembers its changes.
class TimeSinceLastChangeValue : public Uint32CalculatedValue, public Qualified
{
public:
    TimeSinceLastChangeValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "time since last change") {}

    uint32 Calculate() override;
};

/// The distance in yards to the farthest logged position, or 0 when the log does not go back the number of
/// seconds in the qualifier.
class DistanceMovedSinceValue : public Uint32CalculatedValue, public Qualified
{
public:
    DistanceMovedSinceValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "distance moved since") {}

    uint32 Calculate() override;
};

/// Seconds since the health of the bot or of one of its attackers changed. One hour when nobody attacks.
class CombatHealthAgeValue : public Uint32CalculatedValue
{
public:
    CombatHealthAgeValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "combat health age", 2) {}

    uint32 Calculate() override;

private:
    std::vector<uint32> _lastHealth;
    time_t _lastChange = 0;
};

/// How many seconds the bot already repeats one movement action without getting anywhere (Engine::TrackMovementLoop).
class MovementLoopAgeValue : public ManualSetValue<uint32>
{
public:
    MovementLoopAgeValue(PlayerbotAI* botAI) : ManualSetValue<uint32>(botAI, 0, "movement loop age") {}
};

#endif
