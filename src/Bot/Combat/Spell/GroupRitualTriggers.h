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
    GroupRitualTrigger(PlayerbotAI* botAI, std::string const spell) : SpellTrigger(botAI, spell, 10) {}

    bool IsActive() override;
};

/// Somebody needs help with a ritual near the bot.
class CanJoinGroupRitualTrigger : public Trigger
{
public:
    CanJoinGroupRitualTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can join group ritual", 2) {}

    bool IsActive() override;
};

/// There is a table with something that the bot needs.
class CanUseGroupRitualTrigger : public Trigger
{
public:
    CanUseGroupRitualTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can use group ritual", 5) {}

    bool IsActive() override;
};

/// The bot takes part in a ritual.
class InGroupRitualTrigger : public Trigger
{
public:
    InGroupRitualTrigger(PlayerbotAI* botAI) : Trigger(botAI, "in group ritual") {}

    bool IsActive() override;
};

#endif
