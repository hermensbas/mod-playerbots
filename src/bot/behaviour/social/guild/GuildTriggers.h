/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GUILDTRIGGERS_H
#define PLAYERBOTS_GUILDTRIGGERS_H

#include "Trigger.h"

class PlayerbotAI;

/// The charter of the bot has enough names.
class PetitionTurnInTrigger : public Trigger
{
public:
    /// The trigger "petition signed" of a bot.
    PetitionTurnInTrigger(PlayerbotAI* botAI) : Trigger(botAI, "petition signed", 5 * IN_MILLISECONDS) {}

    /// Yes when there are enough.
    bool IsActive() override;
};

/// The bot is in a guild, and has no tabard.
class BuyTabardTrigger : public Trigger
{
public:
    /// The trigger "buy tabard" of a bot.
    BuyTabardTrigger(PlayerbotAI* botAI) : Trigger(botAI, "buy tabard", 5 * IN_MILLISECONDS) {}

    /// Yes when it is so.
    bool IsActive() override;
};

/// The guild of the bot has too many members.
class LeaveLargeGuildTrigger : public Trigger
{
public:
    /// For one bot.
    LeaveLargeGuildTrigger(PlayerbotAI* botAI) : Trigger(botAI) {}

    /// Yes when it is larger than this bot likes. Not in the guild of a player.
    bool IsActive();
};

#endif
