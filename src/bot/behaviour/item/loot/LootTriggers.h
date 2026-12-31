/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LOOTTRIGGERS_H
#define PLAYERBOTS_LOOTTRIGGERS_H

#include "Trigger.h"

class PlayerbotAI;

/// There is something to loot near the bot.
class LootAvailableTrigger : public Trigger
{
public:
    /// The trigger "loot available" of a bot.
    LootAvailableTrigger(PlayerbotAI* botAI) : Trigger(botAI, "loot available") {}

    /// Yes when it is near enough, the bags have room, and no enemy is around.
    bool IsActive() override;
};

/// The bot is too far away from what it wants to loot.
class FarFromCurrentLootTrigger : public Trigger
{
public:
    /// The trigger "far from current loot" of a bot.
    FarFromCurrentLootTrigger(PlayerbotAI* botAI) : Trigger(botAI, "far from current loot") {}

    /// Yes when the bot should walk to it.
    bool IsActive() override;
};

/// The bot stands near enough to loot.
class CanLootTrigger : public Trigger
{
public:
    /// The trigger "can loot" of a bot.
    CanLootTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can loot") {}

    /// Yes when it is near enough.
    bool IsActive() override;
};

#endif
