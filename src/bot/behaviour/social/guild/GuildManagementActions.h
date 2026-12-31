/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GUILDMANAGEMENTACTIONS_H
#define PLAYERBOTS_GUILDMANAGEMENTACTIONS_H

#include "Action.h"
#include "Opcodes.h"
#include <deque>
#include <string>

class Guild;
class Player;
class PlayerbotAI;
class WorldPacket;

/// The base for what a bot with the right to it does with members of its guild.
class GuidManageAction : public Action
{
public:
    /// `opcode`: the packet for the server.
    GuidManageAction(PlayerbotAI* botAI, std::string const name = "guild manage", uint16 opcode = CMSG_GUILD_INVITE)
        : Action(botAI, name), opcode(opcode)
    {
    }

    /// Does it with the player of the order or its target, when that is allowed.
    bool Execute(Event event) override;
    /// Only by order.
    bool isUseful() override { return false; }

protected:
    /// Sends the packet as a client would do it.
    virtual void SendPacket(WorldPacket const& packet);
    /// Whom the order means: the one with this name, the target of the player, or the player.
    virtual Player* GetPlayer(Event event);
    /// Does this fit to that player?
    virtual bool PlayerIsValid(Player* member);
    /// `player`: the one who gave the command, or nobody.
    virtual bool MayAsk(Player* player);
    /// The number of the rank of this member. The leader has 0.
    virtual uint8 GetRankId(Player* member);
    /// Has the bot this right in its guild?
    bool HasGuildRight(uint32 right) const;

    uint16 opcode;
};

/// The bot invites a player into its guild.
class GuildInviteAction : public GuidManageAction
{
public:
    /// `opcode`: the packet for the server.
    GuildInviteAction(PlayerbotAI* botAI, std::string const name = "guild invite", uint16 opcode = CMSG_GUILD_INVITE)
        : GuidManageAction(botAI, name, opcode)
    {
    }

    /// Yes with the right to invite.
    bool isUseful() override;

protected:
    /// Yes for a player without a guild, of its own side.
    bool PlayerIsValid(Player* member) override;
    /// Its own player may ask. In a guild of bots everybody may.
    bool MayAsk(Player* player) override;
};

/// The bot gives a member a higher rank.
class GuildPromoteAction : public GuidManageAction
{
public:
    /// `opcode`: the packet for the server.
    GuildPromoteAction(PlayerbotAI* botAI, std::string const name = "guild promote", uint16 opcode = CMSG_GUILD_PROMOTE)
        : GuidManageAction(botAI, name, opcode)
    {
    }

    /// Yes with the right to promote.
    bool isUseful() override;

protected:
    /// Yes for a member whose new rank is still below the one of the bot.
    bool PlayerIsValid(Player* member) override;
};

/// The bot gives a member a lower rank.
class GuildDemoteAction : public GuidManageAction
{
public:
    /// `opcode`: the packet for the server.
    GuildDemoteAction(PlayerbotAI* botAI, std::string const name = "guild demote", uint16 opcode = CMSG_GUILD_DEMOTE)
        : GuidManageAction(botAI, name, opcode)
    {
    }

    /// Yes with the right to demote.
    bool isUseful() override;

protected:
    /// Yes for a member with a lower rank than the bot.
    bool PlayerIsValid(Player* member) override;
};

/// The bot throws a member out of its guild.
class GuildRemoveAction : public GuidManageAction
{
public:
    /// `opcode`: the packet for the server.
    GuildRemoveAction(PlayerbotAI* botAI, std::string const name = "guild remove", uint16 opcode = CMSG_GUILD_REMOVE)
        : GuidManageAction(botAI, name, opcode)
    {
    }

    /// Yes with the right to remove somebody.
    bool isUseful() override;

protected:
    /// Yes for a member with a lower rank than the bot.
    bool PlayerIsValid(Player* member) override;
};

/// The player who gives the order invites the bot to the own guild.
class GuildJoinAction : public GuidManageAction
{
public:
    /// The action "guild join" of a bot.
    GuildJoinAction(PlayerbotAI* botAI) : GuidManageAction(botAI, "guild join") {}

    /// Lets the player invite it.
    bool Execute(Event event) override;
    /// Yes when the bot has no guild.
    bool isUseful() override;
};

/// Hands the lead of the guild over.
class GuildLeaderAction : public GuidManageAction
{
public:
    /// The action "guild leader" of a bot.
    GuildLeaderAction(PlayerbotAI* botAI) : GuidManageAction(botAI, "guild leader", CMSG_GUILD_LEADER) {}

    /// Yes when the bot leads its guild.
    bool isUseful() override;

protected:
    /// Yes for a member of its guild.
    bool PlayerIsValid(Player* member) override;
};

/// The bot invites players near it, and changes the ranks of members.
class GuildManageNearbyAction : public Action
{
public:
    /// The action "guild manage nearby" of a bot.
    GuildManageNearbyAction(PlayerbotAI* botAI) : Action(botAI, "guild manage nearby") {}

    /// Looks at the players near it: ranks for members, a talk and an invitation for others.
    bool Execute(Event event) override;
    /// Yes when it has one of these rights.
    bool isUseful() override;

private:
    /// Says something to a player about the guild, before it invites them.
    void TalkAbout(Player* player, Guild const* guild, bool isInGroup);
    /// Says a line to the group, or to those around it.
    void Say(std::string const& line, bool isInGroup);

    // The rest of a long speech, one line each time.
    std::deque<std::string> _lines;
};

/// The bot leaves its guild.
class GuildLeaveAction : public Action
{
public:
    /// The action "guild leave" of a bot.
    GuildLeaveAction(PlayerbotAI* botAI) : Action(botAI, "guild leave") {}

    /// Leaves. A leader gives the guild to somebody else first.
    bool Execute(Event event) override;
    /// Yes when it has a guild.
    bool isUseful() override;
};

#endif
