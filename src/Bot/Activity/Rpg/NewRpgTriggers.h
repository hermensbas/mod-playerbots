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
    NewRpgStatusTrigger(PlayerbotAI* botAI, NewRpgStatus status = RPG_IDLE)
        : Trigger(botAI, "new rpg status"), status(status)
    {
    }
    bool IsActive() override;

protected:
    NewRpgStatus status;
};

/// A bot without the strategy "grind", such as an altbot or a bot in the group of a player, that needs creatures for
/// its quest, or for what it does beside its player.
class FightsForItsWorkTrigger : public NoTargetTrigger
{
public:
    FightsForItsWorkTrigger(PlayerbotAI* botAI) : NoTargetTrigger(botAI) {}

    bool IsActive() override;
};

/// In a town or at rest, with the materials for something that the bot should craft (from cmangos RpgCraftTrigger).
class CanCraftTrigger : public Trigger
{
public:
    CanCraftTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can craft") {}

    bool IsActive() override;
};

#endif
