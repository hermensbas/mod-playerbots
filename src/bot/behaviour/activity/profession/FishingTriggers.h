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
    /// The trigger "can join fishing" of a bot.
    CanJoinFishingTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can join fishing", 3) {}
    /// Yes when it can fish together with its player.
    bool IsActive() override;
};

/// The bot can fish at this place.
class CanFishTrigger : public Trigger
{
public:
    /// The trigger "can fish" of a bot.
    CanFishTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can fish") {}
    /// Yes when it can fish here.
    bool IsActive() override;
};

/// The line of the bot is in the water.
class CanOpenFishingBobberTrigger : public Trigger
{
public:
    /// The trigger "can open fishing bobber" of a bot.
    CanOpenFishingBobberTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can open fishing bobber") {}
    /// Yes while its line is in the water.
    bool IsActive() override;
};

/// The bot has finished, and still holds its fishing pole.
class DoneFishingTrigger : public Trigger
{
public:
    /// The trigger "done fishing" of a bot.
    DoneFishingTrigger(PlayerbotAI* botAI) : Trigger(botAI, "done fishing") {}
    /// Yes when it should take its weapons again.
    bool IsActive() override;
};

#endif
