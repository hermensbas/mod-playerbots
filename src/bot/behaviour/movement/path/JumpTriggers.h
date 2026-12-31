/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_JUMPTRIGGERS_H
#define PLAYERBOTS_JUMPTRIGGERS_H

#include "TravelMgr.h"
#include "Trigger.h"

class PlayerbotAI;

/// Now and then the bot jumps for fun.
class RandomJumpTrigger : public Trigger
{
public:
    /// The trigger "random jump" of a bot.
    RandomJumpTrigger(PlayerbotAI* botAI) : Trigger(botAI, "random jump", 2) {}

    /// Yes by chance, when it runs or stands still.
    bool IsActive() override;

private:
    WorldPosition _lastPosition;
};

#endif
