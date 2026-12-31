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
    GuidManageAction(PlayerbotAI* botAI, std::string const name = "guild manage", uint16 opcode = CMSG_GUILD_INVITE)
        : Action(botAI, name), opcode(opcode)
    {
    }

    bool Execute(Event event) override;
    bool isUseful() override { return false; }

protected:
    virtual void SendPacket(WorldPacket const& packet);
    virtual Player* GetPlayer(Event event);
    virtual bool PlayerIsValid(Player* member);
    // `player`: the one who gave the command, or nobody.
    virtual bool MayAsk(Player* player);
    virtual uint8 GetRankId(Player* member);
    bool HasGuildRight(uint32 right) const;

    uint16 opcode;
};

/// The bot invites a player into its guild.
class GuildInviteAction : public GuidManageAction
{
public:
    GuildInviteAction(PlayerbotAI* botAI, std::string const name = "guild invite", uint16 opcode = CMSG_GUILD_INVITE)
        : GuidManageAction(botAI, name, opcode)
    {
    }

    bool isUseful() override;

protected:
    bool PlayerIsValid(Player* member) override;
    bool MayAsk(Player* player) override;
};

/// The bot gives a member a higher rank.
class GuildPromoteAction : public GuidManageAction
{
public:
    GuildPromoteAction(PlayerbotAI* botAI, std::string const name = "guild promote", uint16 opcode = CMSG_GUILD_PROMOTE)
        : GuidManageAction(botAI, name, opcode)
    {
    }

    bool isUseful() override;

protected:
    bool PlayerIsValid(Player* member) override;
};

/// The bot gives a member a lower rank.
class GuildDemoteAction : public GuidManageAction
{
public:
    GuildDemoteAction(PlayerbotAI* botAI, std::string const name = "guild demote", uint16 opcode = CMSG_GUILD_DEMOTE)
        : GuidManageAction(botAI, name, opcode)
    {
    }

    bool isUseful() override;

protected:
    bool PlayerIsValid(Player* member) override;
};

/// The bot throws a member out of its guild.
class GuildRemoveAction : public GuidManageAction
{
public:
    GuildRemoveAction(PlayerbotAI* botAI, std::string const name = "guild remove", uint16 opcode = CMSG_GUILD_REMOVE)
        : GuidManageAction(botAI, name, opcode)
    {
    }

    bool isUseful() override;

protected:
    bool PlayerIsValid(Player* member) override;
};

/// The player who gives the order invites the bot to the own guild.
class GuildJoinAction : public GuidManageAction
{
public:
    GuildJoinAction(PlayerbotAI* botAI) : GuidManageAction(botAI, "guild join") {}

    bool Execute(Event event) override;
    bool isUseful() override;
};

/// Hands the lead of the guild over.
class GuildLeaderAction : public GuidManageAction
{
public:
    GuildLeaderAction(PlayerbotAI* botAI) : GuidManageAction(botAI, "guild leader", CMSG_GUILD_LEADER) {}

    bool isUseful() override;

protected:
    bool PlayerIsValid(Player* member) override;
};

/// The bot invites players near it, and changes the ranks of members.
class GuildManageNearbyAction : public Action
{
public:
    GuildManageNearbyAction(PlayerbotAI* botAI) : Action(botAI, "guild manage nearby") {}

    bool Execute(Event event) override;
    bool isUseful() override;

private:
    void TalkAbout(Player* player, Guild const* guild, bool isInGroup);
    void Say(std::string const& line, bool isInGroup);

    // The rest of a long speech, one line each time.
    std::deque<std::string> _lines;
};

/// The bot leaves its guild.
class GuildLeaveAction : public Action
{
public:
    GuildLeaveAction(PlayerbotAI* botAI) : Action(botAI, "guild leave") {}

    bool Execute(Event event) override;
    bool isUseful() override;
};

#endif
