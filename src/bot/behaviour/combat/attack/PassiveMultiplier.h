/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PASSIVEMULTIPLIER_H
#define PLAYERBOTS_PASSIVEMULTIPLIER_H

#include "Multiplier.h"

class Action;
class PlayerbotAI;

/// Allows a passive bot only what is not a fight.
class PassiveMultiplier : public Multiplier
{
public:
    /// The multiplier "passive" of a bot.
    PassiveMultiplier(PlayerbotAI* botAI);

    /// 1 for what is allowed, and for spells without a cast time that are no attack, else 0.
    float GetValue(Action* action) override;
};

#endif
