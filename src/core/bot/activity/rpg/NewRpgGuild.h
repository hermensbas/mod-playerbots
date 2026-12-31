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
    /// The action "new rpg guild meeting" of a bot.
    NewRpgGuildMeetingAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg guild meeting") {}

    /// Goes to the meeting place and walks around there.
    bool Execute(Event event) override;
};

/// Goes to the place of an order of the guild, and hunts, gathers or looks around there (from cmangos, the travel
/// target "guild order").
class NewRpgGuildOrderAction : public NewRpgBaseAction
{
public:
    /// The action "new rpg guild order" of a bot.
    NewRpgGuildOrderAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg guild order") {}

    /// Goes to the place of the order, and does there what the guild asks for.
    bool Execute(Event event) override;

private:
    /// Walks to the one who gives the quest of the order. "guild accept quest order" takes it.
    bool GoToQuestGiver(uint32 questId);
};

#endif
