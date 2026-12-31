/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GROUPRITUALTRIGGERS_H
#define PLAYERBOTS_GROUPRITUALTRIGGERS_H

#include "GenericTriggers.h"

class PlayerbotAI;

/// The group can use the ritual of this mage or warlock.
class GroupRitualTrigger : public SpellTrigger
{
public:
    /// For the spell with this name.
    GroupRitualTrigger(PlayerbotAI* botAI, std::string const spell) : SpellTrigger(botAI, spell, 10) {}

    /// Yes when enough members need it and can help.
    bool IsActive() override;
};

/// Somebody needs help with a ritual near the bot.
class CanJoinGroupRitualTrigger : public Trigger
{
public:
    /// The trigger "can join group ritual" of a bot.
    CanJoinGroupRitualTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can join group ritual", 2) {}

    /// Yes when there is a portal.
    bool IsActive() override;
};

/// There is a table with something that the bot needs.
class CanUseGroupRitualTrigger : public Trigger
{
public:
    /// The trigger "can use group ritual" of a bot.
    CanUseGroupRitualTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can use group ritual", 5) {}

    /// Yes when there is one.
    bool IsActive() override;
};

/// The bot takes part in a ritual.
class InGroupRitualTrigger : public Trigger
{
public:
    /// The trigger "in group ritual" of a bot.
    InGroupRitualTrigger(PlayerbotAI* botAI) : Trigger(botAI, "in group ritual") {}

    /// Yes while it casts or helps.
    bool IsActive() override;
};

#endif
