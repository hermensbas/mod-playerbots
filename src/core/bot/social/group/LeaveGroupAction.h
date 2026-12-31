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
    LeaveGroupAction(PlayerbotAI* botAI, std::string const name = "leave") : Action(botAI, name) {}

    bool Execute(Event event) override;

    virtual bool Leave();
};

/// The bot leaves the group when its player does.
class PartyCommandAction : public LeaveGroupAction
{
public:
    PartyCommandAction(PlayerbotAI* botAI) : LeaveGroupAction(botAI, "party command") {}

    bool Execute(Event event) override;
};

/// Somebody threw the bot out of the group.
class UninviteAction : public LeaveGroupAction
{
public:
    UninviteAction(PlayerbotAI* botAI) : LeaveGroupAction(botAI, "uninvite") {}

    bool Execute(Event event) override;
};

/// The bot leaves a group that is no use to it any more.
class LeaveFarAwayAction : public LeaveGroupAction
{
public:
    LeaveFarAwayAction(PlayerbotAI* botAI) : LeaveGroupAction(botAI, "leave far away") {}

    bool Execute(Event event) override;
    bool isUseful() override;
};

#endif
