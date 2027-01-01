/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

/*
 * Ported from the CMaNGOS playerbots project (https://github.com/cmangos/playerbots), GPL v2,
 * with modifications for AzerothCore.
 * Original authors:
 *   David Parra Ausina (davidonete/Flekz) <davidparraausina@gmail.com> - original author
 *   Sebastiaan Keek (mostlikely4r) <sebastiaan.keek@gmail.com>
 *   Cyberium <cyberium@users.noreply.github.com>
 */

#ifndef PLAYERBOTS_PULLTRIGGERS_H
#define PLAYERBOTS_PULLTRIGGERS_H

#include "Trigger.h"

/// A pull should begin.
class PullStartTrigger : public Trigger
{
public:
    /// Its name is "pull start", unless a class that builds on it gives another one.
    PullStartTrigger(PlayerbotAI* botAI, std::string const name = "pull start") : Trigger(botAI, name) {}

    /// Yes when an order for a pull waits.
    bool IsActive() override;
};

/// The enemy comes, or the pull failed.
class PullEndTrigger : public Trigger
{
public:
    /// Its name is "pull end", unless a class that builds on it gives another one.
    PullEndTrigger(PlayerbotAI* botAI, std::string const name = "pull end") : Trigger(botAI, name) {}

    /// Yes when the enemy is gone or here, or it takes too long.
    bool IsActive() override;

private:
    /// Is the enemy near, or does it fight in a way that it does not come to the bot?
    bool IsPullOver(Unit* target) const;
};

/// The pull has begun, and the bot is not back at its place yet.
class ReturnToPullPositionTrigger : public Trigger
{
public:
    /// The trigger "return to pull position" of a bot.
    ReturnToPullPositionTrigger(PlayerbotAI* botAI) : Trigger(botAI, "return to pull position") {}

    /// Yes with "pull back", when the enemy fights and the bot is away from its place.
    bool IsActive() override;
};

#endif
