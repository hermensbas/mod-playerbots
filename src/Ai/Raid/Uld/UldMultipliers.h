/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ULDMULTIPLIERS_H
#define PLAYERBOTS_ULDMULTIPLIERS_H

#include "Multiplier.h"

// Some rules of Thorim, Mimiron and Yogg-Saron give a bot its own place. Until that fight is over the bot does not
// follow its player, or a tank does not turn the boss. The strategies "follow" and "tank face" stay switched on.
class UlduarHoldMultiplier : public Multiplier
{
public:
    UlduarHoldMultiplier(PlayerbotAI* botAI) : Multiplier(botAI, "ulduar hold") {}
    float GetValue(Action* action) override;
};

#endif
