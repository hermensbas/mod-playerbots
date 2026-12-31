/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PASSLEADERSHIPTOMASTERACTION_H
#define PLAYERBOTS_PASSLEADERSHIPTOMASTERACTION_H

#include "Action.h"

class PlayerbotAI;

/// A bot that leads the group makes its player the leader.
class PassLeadershipToMasterAction : public Action
{
public:
    /// `message`: what the bot says.
    PassLeadershipToMasterAction(PlayerbotAI* botAI, std::string const name = "leader",
                                 std::string const message = "Passing leader to you!")
        : Action(botAI, name), message(message)
    {
    }

    /// Makes its player the leader, and tells it.
    bool Execute(Event event) override;
    /// Yes for the bot of a player that leads the group.
    bool isUseful() override;

protected:
    std::string const message;
};

/// The order "give leader": the same, when a player asks.
class GiveLeaderAction : public PassLeadershipToMasterAction
{
public:
    /// Its name is "Lead the way!", unless a class that builds on it gives another one.
    GiveLeaderAction(PlayerbotAI* botAI, std::string const message = "Lead the way!")
        : PassLeadershipToMasterAction(botAI, "give leader", message)
    {
    }

    /// Yes for a bot that leads the group of a player.
    bool isUseful() override;
};

#endif
