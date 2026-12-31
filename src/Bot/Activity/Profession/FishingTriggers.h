/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FISHINGTRIGGERS_H
#define PLAYERBOTS_FISHINGTRIGGERS_H

#include "GenericTriggers.h"

/// The search for a place next to the player costs some time, so not on every tick.
class CanJoinFishingTrigger : public Trigger
{
public:
    CanJoinFishingTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can join fishing", 3) {}
    bool IsActive() override;
};

/// The bot can fish at this place.
class CanFishTrigger : public Trigger
{
public:
    CanFishTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can fish") {}
    bool IsActive() override;
};

/// The line of the bot is in the water.
class CanOpenFishingBobberTrigger : public Trigger
{
public:
    CanOpenFishingBobberTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can open fishing bobber") {}
    bool IsActive() override;
};

/// The bot has finished, and still holds its fishing pole.
class DoneFishingTrigger : public Trigger
{
public:
    DoneFishingTrigger(PlayerbotAI* botAI) : Trigger(botAI, "done fishing") {}
    bool IsActive() override;
};

#endif
