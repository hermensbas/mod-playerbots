/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PLAYERBOTAIBASE_H
#define PLAYERBOTS_PLAYERBOTAIBASE_H

#include "DataMap.h"
#include "Define.h"
#include "Player.h"
#include "PlayerbotAIConfig.h"

/// Decides when it is time for the next turn.
class PlayerbotAIBase : public DataMap::Base
{
public:
    /// Starts without a waiting time.
    PlayerbotAIBase();

    /// Is the waiting time over?
    bool CanUpdateAI();
    /// The next turn comes after this many milliseconds.
    void SetNextCheckDelay(uint32 const delay);
    /// The next turn comes this many milliseconds later.
    void IncreaseNextCheckDelay(uint32 delay);
    /// Waits at least this long. Each bot a little longer or shorter, so that not all take their turn at once.
    void YieldThread(Player* bot, uint32 delay = sPlayerbotAIConfig.ReactDelay);
    /// Counts the waiting time down, and takes the turn when it is over.
    virtual void UpdateAI(uint32 elapsed, bool minimal = false);
    /// The turn itself.
    virtual void UpdateAIInternal(uint32 elapsed, bool minimal = false) = 0;
    /// Does the next turn come soon?
    bool IsActive();

    /// The bot is busy for this many milliseconds.
    void SetActionDuration(uint32 duration);
    /// The bot is not busy any more.
    void ResetActionDuration();
    /// Is the bot busy?
    bool IsActionDurationActive() const { return nextAICheckDelay > 0; }

protected:
    uint32 nextAICheckDelay;
};

#endif
