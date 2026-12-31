/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LFGTRIGGERS_H
#define PLAYERBOTS_LFGTRIGGERS_H

#include "Trigger.h"

class PlayerbotAI;

/// The dungeon finder has a group for the bot.
class LfgProposalActiveTrigger : public Trigger
{
public:
    /// The trigger "lfg proposal active" of a bot.
    LfgProposalActiveTrigger(PlayerbotAI* botAI) : Trigger(botAI, "lfg proposal active", 40 * IN_MILLISECONDS) {}

    /// Yes when there is one.
    bool IsActive() override;
};

/// The bot is in a dungeon together with its player.
class UnknownDungeonTrigger : public Trigger
{
public:
    /// The trigger "unknown dungeon" of a bot.
    UnknownDungeonTrigger(PlayerbotAI* botAI) : Trigger(botAI, "unknown dungeon", 40 * IN_MILLISECONDS) {}

    /// Yes when both are there.
    bool IsActive() override;
};

#endif
