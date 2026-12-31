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
    PetitionTurnInTrigger(PlayerbotAI* botAI) : Trigger(botAI, "petition signed", 5 * IN_MILLISECONDS) {}

    bool IsActive() override;
};

/// The bot is in a guild, and has no tabard.
class BuyTabardTrigger : public Trigger
{
public:
    BuyTabardTrigger(PlayerbotAI* botAI) : Trigger(botAI, "buy tabard", 5 * IN_MILLISECONDS) {}

    bool IsActive() override;
};

/// The guild of the bot has too many members.
class LeaveLargeGuildTrigger : public Trigger
{
public:
    LeaveLargeGuildTrigger(PlayerbotAI* botAI) : Trigger(botAI) {}

    bool IsActive();
};

#endif
