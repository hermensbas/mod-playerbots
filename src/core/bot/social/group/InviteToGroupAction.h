/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

/*
 * Ported from the CMaNGOS playerbots project (https://github.com/cmangos/playerbots), GPL v2,
 * with modifications for AzerothCore.
 * Original authors:
 *   Sebastiaan Keek (mostlikely4r) <sebastiaan.keek@gmail.com> - original author
 *   David Parra Ausina (Flekz) <davidparraausina@gmail.com>
 *   celguar <celguar@gmail.com>
 */

#ifndef PLAYERBOTS_INVITETOGROUPACTION_H
#define PLAYERBOTS_INVITETOGROUPACTION_H

#include "Action.h"
#include "ObjectAccessor.h"
#include "Player.h"

class PlayerbotAI;

/// The bot invites a player.
class InviteToGroupAction : public Action
{
public:
    /// Its name is "invite", unless a class that builds on it gives another one.
    InviteToGroupAction(PlayerbotAI* botAI, std::string const name = "invite") : Action(botAI, name) {}

    /// Invites the one with this name, or the one who asks.
    bool Execute(Event event) override
    {
        // "invite Bob", or the one who asks.
        std::string const name = event.getParam();
        Player* named = name.empty() ? nullptr : ObjectAccessor::FindPlayerByName(name);
        return Invite(bot, named ? named : event.getOwner());
    }

    /// Sends the invitation, and makes a raid when the group is full.
    virtual bool Invite(Player* inviter, Player* player);

protected:
    /// The group of the bot.
    void ConvertToRaid();
};

/// The order "join": the bot joins the group of the player who asks.
class JoinGroupAction : public InviteToGroupAction
{
public:
    /// Its name is "join", unless a class that builds on it gives another one.
    JoinGroupAction(PlayerbotAI* botAI, std::string name = "join") : InviteToGroupAction(botAI, name) {}
    /// Leaves its group and joins the other one.
    bool Execute(Event event) override;
};

/// A world bot invites others near it.
class InviteNearbyToGroupAction : public InviteToGroupAction
{
public:
    /// Its name is "invite nearby", unless a class that builds on it gives another one.
    InviteNearbyToGroupAction(PlayerbotAI* botAI, std::string const name = "invite nearby")
        : InviteToGroupAction(botAI, name)
    {
    }
    /// Chooses somebody and invites them.
    bool Execute(Event event) override;
    /// Yes for a bot that likes groups and has room in its own.
    bool isUseful() override;
};

/// Collects all members of a guild that are online.
class FindGuildMembers
{
public:
    /// Nobody yet.
    FindGuildMembers() {};

    /// Keeps this one.
    void operator()(Player* player) { data.push_back(player); };

    /// All that it found.
    std::vector<Player*> const GetResult() { return data; };

private:
    std::vector<Player*> data;
};

/// A world bot invites members of its guild.
class InviteGuildToGroupAction : public InviteNearbyToGroupAction
{
public:
    /// Its name is "invite guild", unless a class that builds on it gives another one.
    InviteGuildToGroupAction(PlayerbotAI* botAI, std::string const name = "invite guild")
        : InviteNearbyToGroupAction(botAI, name)
    {
    }

    /// Chooses a member and invites them.
    bool Execute(Event event) override;
    /// Yes for a bot with a guild, that likes groups.
    bool isUseful() override { return bot->GetGuildId() && InviteNearbyToGroupAction::isUseful(); };

private:
    /// The members who are online.
    std::vector<Player*> getGuildMembers();
};

/// The order "lfg": the bot joins when the group still needs its class and role.
class LfgAction : public InviteToGroupAction
{
public:
    /// Its name is "lfg", unless a class that builds on it gives another one.
    LfgAction(PlayerbotAI* botAI, std::string name = "lfg") : InviteToGroupAction(botAI, name) {}
    /// Joins when there is still room for its role.
    bool Execute(Event event) override;
};

#endif
