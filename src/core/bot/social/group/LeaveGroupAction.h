/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LEAVEGROUPACTION_H
#define PLAYERBOTS_LEAVEGROUPACTION_H

#include "Action.h"

class Player;
class PlayerbotAI;

/// The order "leave": the bot leaves its group.
class LeaveGroupAction : public Action
{
public:
    /// Its name is "leave", unless a class that builds on it gives another one.
    LeaveGroupAction(PlayerbotAI* botAI, std::string const name = "leave") : Action(botAI, name) {}

    /// Leaves. Only when its own player says so.
    bool Execute(Event event) override;

    /// Leaves the group, and tells it.
    virtual bool Leave();
};

/// The bot leaves the group when its player does.
class PartyCommandAction : public LeaveGroupAction
{
public:
    /// The action "party command" of a bot.
    PartyCommandAction(PlayerbotAI* botAI) : LeaveGroupAction(botAI, "party command") {}

    /// Leaves, or follows somebody else who stays.
    bool Execute(Event event) override;
};

/// Somebody threw the bot out of the group.
class UninviteAction : public LeaveGroupAction
{
public:
    /// The action "uninvite" of a bot.
    UninviteAction(PlayerbotAI* botAI) : LeaveGroupAction(botAI, "uninvite") {}

    /// Leaves, when it was this bot.
    bool Execute(Event event) override;
};

/// The bot leaves a group that is no use to it any more.
class LeaveFarAwayAction : public LeaveGroupAction
{
public:
    /// The action "leave far away" of a bot.
    LeaveFarAwayAction(PlayerbotAI* botAI) : LeaveGroupAction(botAI, "leave far away") {}

    /// Leaves.
    bool Execute(Event event) override;
    /// Yes after a long time without any progress, or after too many deaths.
    bool isUseful() override;
};

#endif
