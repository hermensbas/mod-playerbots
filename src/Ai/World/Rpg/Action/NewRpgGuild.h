/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGGUILD_H
#define PLAYERBOTS_NEWRPGGUILD_H

#include "NewRpgBaseAction.h"

/// Goes to the meeting of the guild and stays there until it ends (from cmangos GuildMeetingTrigger).
class NewRpgGuildMeetingAction : public NewRpgBaseAction
{
public:
    NewRpgGuildMeetingAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg guild meeting") {}

    bool Execute(Event event) override;
};

/// Goes to the place of an order of the guild, and hunts, gathers or looks around there (from cmangos, the travel
/// target "guild order").
class NewRpgGuildOrderAction : public NewRpgBaseAction
{
public:
    NewRpgGuildOrderAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg guild order") {}

    bool Execute(Event event) override;

private:
    // Walks to the one who gives the quest of the order. "guild accept quest order" takes it.
    bool GoToQuestGiver(uint32 questId);
};

#endif
