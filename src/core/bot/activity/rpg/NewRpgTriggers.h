/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGTRIGGERS_H
#define PLAYERBOTS_NEWRPGTRIGGERS_H

#include "NewRpgStrategy.h"
#include "GenericTriggers.h"
#include "Trigger.h"

/// The bot is busy with this kind of work.
class NewRpgStatusTrigger : public Trigger
{
public:
    /// `status`: the kind of work for which it asks.
    NewRpgStatusTrigger(PlayerbotAI* botAI, NewRpgStatus status = RPG_IDLE)
        : Trigger(botAI, "new rpg status"), status(status)
    {
    }
    /// Yes while the bot has this status.
    bool IsActive() override;

protected:
    NewRpgStatus status;
};

/// A bot without the strategy "grind", such as an altbot or a bot in the group of a player, that needs creatures for
/// its quest, or for what it does beside its player.
class FightsForItsWorkTrigger : public NoTargetTrigger
{
public:
    /// For one bot.
    FightsForItsWorkTrigger(PlayerbotAI* botAI) : NoTargetTrigger(botAI) {}

    /// Yes when its work needs creatures, and it does not look for them by itself.
    bool IsActive() override;
};

/// In a town or at rest, with the materials for something that the bot should craft (from cmangos RpgCraftTrigger).
class CanCraftTrigger : public Trigger
{
public:
    /// The trigger "can craft" of a bot.
    CanCraftTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can craft") {}

    /// Yes when it is the time for it, and there is something to make.
    bool IsActive() override;
};

#endif
