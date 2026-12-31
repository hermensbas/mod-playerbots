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
    /// The value "time since last change" of a bot.
    TimeSinceLastChangeValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "time since last change") {}

    /// Asks the value.
    uint32 Calculate() override;
};

/// The distance in yards to the farthest logged position, or 0 when the log does not go back the number of
/// seconds in the qualifier.
class DistanceMovedSinceValue : public Uint32CalculatedValue, public Qualified
{
public:
    /// The value "distance moved since" of a bot.
    DistanceMovedSinceValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "distance moved since") {}

    /// Looks at the places of the last minutes.
    uint32 Calculate() override;
};

/// Seconds since the health of the bot or of one of its attackers changed. One hour when nobody attacks.
class CombatHealthAgeValue : public Uint32CalculatedValue
{
public:
    /// The value "combat health age" of a bot, looked up again after 2 seconds.
    CombatHealthAgeValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "combat health age", 2) {}

    /// Looks at the bot and at some of its attackers.
    uint32 Calculate() override;

private:
    std::vector<uint32> _lastHealth;
    time_t _lastChange = 0;
};

/// How many seconds the bot already repeats one movement action without getting anywhere (Engine::TrackMovementLoop).
class MovementLoopAgeValue : public ManualSetValue<uint32>
{
public:
    /// The value "movement loop age" of a bot.
    MovementLoopAgeValue(PlayerbotAI* botAI) : ManualSetValue<uint32>(botAI, 0, "movement loop age") {}
};

#endif
