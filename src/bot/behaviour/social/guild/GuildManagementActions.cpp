/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GuildManagementActions.h"
#include "BroadcastHelper.h"
#include "GuildMgr.h"
#include "GuildPackets.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "ServerFacade.h"
#include "World.h"
#include "WorldConfig.h"

Player* GuidManageAction::GetPlayer(Event event)
{
    Player* player = nullptr;
    ObjectGuid guid = event.getObject();

    if (guid)
    {
        player = ObjectAccessor::FindPlayer(guid);

        if (player)
        {
            return player;
        }
    }

    std::string text = event.getParam();

    if (!text.empty())
    {
        if (normalizePlayerName(text))
        {
            player = ObjectAccessor::FindPlayerByName(text.c_str());

            if (player)
            {
                return player;
            }
        }

        return nullptr;
    }

    // Only the target of the one who asks counts, as in cmangos.
    Player* master = GetMaster();
    if (master && (!event.getOwner() || event.getOwner() == master))
    {
        guid = master->GetTarget();
    }

    player = ObjectAccessor::FindPlayer(guid);

    if (player)
    {
        return player;
    }

    player = event.getOwner();

    if (player)
    {
        return player;
    }

    return nullptr;
}

void GuidManageAction::SendPacket(WorldPacket const& packet)
{
    // make a heap copy because QueuePacket takes ownership
    WorldPacket* data = new WorldPacket(packet);

    bot->GetSession()->QueuePacket(data);
}

bool GuidManageAction::Execute(Event event)
{
    Player* player = GetPlayer(event);

    if (!player || !PlayerIsValid(player) || player == bot || !MayAsk(event.getOwner()))
    {
        return false;
    }

    WorldPacket data(opcode);
    data << player->GetName();
    SendPacket(data);

    return true;
}

bool GuidManageAction::PlayerIsValid(Player* member)
{
    return !member->GetGuildId();
}

// Not in cmangos: there a player can take over a guild of bots with its bank, or gets a rank from a bot.
bool GuidManageAction::MayAsk(Player* player)
{
    if (botAI->GivesThingsTo(player ? player : GetMaster()))
    {
        return true;
    }

    botAI->TellError("Only an admin can ask me that");
    return false;
}

uint8 GuidManageAction::GetRankId(Player* member)
{
    constexpr uint8 NO_RANK = 255;
    Guild const* guild = sGuildMgr->GetGuildById(member->GetGuildId());
    Guild::Member const* guildMember = guild ? guild->GetMember(member->GetGUID()) : nullptr;
    return guildMember ? guildMember->GetRankId() : NO_RANK;
}

bool GuidManageAction::HasGuildRight(uint32 right) const
{
    Guild const* guild = sGuildMgr->GetGuildById(bot->GetGuildId());
    return guild && guild->HasRankRight(bot, right);
}

// Anybody may ask a random bot, but not the bot of a player, and not for the guild of a player.
bool GuildInviteAction::MayAsk(Player* player)
{
    return !player || player == GetMaster() || (sRandomPlayerbotMgr.IsRandomBot(bot) && !botAI->IsInRealGuild());
}

bool GuildInviteAction::isUseful()
{
    return HasGuildRight(GR_RIGHT_INVITE);
}

bool GuildInviteAction::PlayerIsValid(Player* member)
{
    return !member->GetGuildId() && (sWorld->getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_GUILD) ||
                                     (bot->GetTeamId() == member->GetTeamId()));
}

bool GuildPromoteAction::isUseful()
{
    return HasGuildRight(GR_RIGHT_PROMOTE);
}

bool GuildPromoteAction::PlayerIsValid(Player* member)
{
    return member->GetGuildId() == bot->GetGuildId() && GetRankId(bot) < GetRankId(member) - 1;
}

bool GuildDemoteAction::isUseful()
{
    return HasGuildRight(GR_RIGHT_DEMOTE);
}

bool GuildDemoteAction::PlayerIsValid(Player* member)
{
    return member->GetGuildId() == bot->GetGuildId() && GetRankId(bot) < GetRankId(member);
}

bool GuildRemoveAction::isUseful()
{
    return HasGuildRight(GR_RIGHT_REMOVE);
}

bool GuildRemoveAction::PlayerIsValid(Player* member)
{
    return member->GetGuildId() == bot->GetGuildId() && GetRankId(bot) < GetRankId(member);
};

bool GuildJoinAction::Execute(Event event)
{
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return true;
    }

    // Only the guild of the one who asks, also when it has somebody else selected. The bot answers in
    // GuildAcceptAction.
    Player* player = event.getOwner() ? event.getOwner() : GetMaster();
    Guild* guild = player ? sGuildMgr->GetGuildById(player->GetGuildId()) : nullptr;
    if (!guild || !guild->HasRankRight(player, GR_RIGHT_INVITE))
    {
        return false;
    }

    guild->HandleInviteMember(player->GetSession(), bot->GetName());
    return true;
}

bool GuildJoinAction::isUseful()
{
    return !bot->GetGuildId();
}

bool GuildLeaderAction::isUseful()
{
    Guild const* guild = sGuildMgr->GetGuildById(bot->GetGuildId());
    return guild && guild->GetLeaderGUID() == bot->GetGUID();
}

bool GuildLeaderAction::PlayerIsValid(Player* member)
{
    return member->GetGuildId() == bot->GetGuildId();
}

bool GuildManageNearbyAction::Execute(Event /*event*/)
{
    if (!_lines.empty())
    {
        Say(_lines.front(), /*isInGroup*/ false);
        _lines.pop_front();
        return true;
    }

    constexpr uint32 MAX_MEMBERS = 1000;
    constexpr uint32 RANK_CHANGE_ROLL = 30;
    Guild* guild = sGuildMgr->GetGuildById(bot->GetGuildId());
    Guild::Member const* own = guild ? guild->GetMember(bot->GetGUID()) : nullptr;
    if (!own)
    {
        return false;
    }

    bool const canPromote = guild->HasRankRight(bot, GR_RIGHT_PROMOTE);
    bool const canDemote = guild->HasRankRight(bot, GR_RIGHT_DEMOTE);
    bool const canInvite = sPlayerbotAIConfig.RandomBotGuildNearby && guild->HasRankRight(bot, GR_RIGHT_INVITE);
    uint32 const deaths = AI_VALUE(uint32, "death count");
    uint32 found = 0;
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest friendly players"))
    {
        Player* player = ObjectAccessor::FindPlayer(guid);
        if (!player || bot == player || player->isDND())
        {
            continue;
        }

        bool const isPlayer = IsRealPlayer(player) || IsSelfBot(player);
        if (player->GetGuildId())
        {
            // In cmangos bots change the rank of players too. Here only that of other bots.
            Guild::Member const* member = isPlayer ? nullptr : guild->GetMember(guid);
            if (!member)
            {
                continue;
            }

            if (canPromote && deaths < 2 && own->GetRankId() + 1 < member->GetRankId() && !urand(0, RANK_CHANGE_ROLL))
            {
                BroadcastHelper::BroadcastGuildMemberPromotion(botAI, bot, player);
                botAI->DoSpecificAction("guild promote", Event("guild management", guid), true);
            }
            // The core refuses it for the lowest rank.
            else if (canDemote && deaths > 2 && own->GetRankId() < member->GetRankId() && !urand(0, RANK_CHANGE_ROLL))
            {
                BroadcastHelper::BroadcastGuildMemberDemotion(botAI, bot, player);
                botAI->DoSpecificAction("guild demote", Event("guild management", guid), true);
            }

            continue;
        }

        uint32 const size = guild->GetMemberSize();
        if (!canInvite || size >= MAX_MEMBERS || size >= botAI->GetMaxPreferredGuildSize() ||
            player->GetGuildIdInvited() || (isPlayer && !sPlayerbotAIConfig.RandomBotInvitePlayer))
        {
            continue;
        }

        if (PlayerbotAI* memberAI = isPlayer ? nullptr : GET_PLAYERBOT_AI(player))
        {
            // Not a bot of an active player, and none that wants no guild, or a much larger or smaller one.
            uint32 const preferred = memberAI->GetMaxPreferredGuildSize();
            if ((IsRealPlayer(memberAI->GetMaster()) && !sRandomPlayerbotMgr.IsRandomBot(player)) ||
                memberAI->GetGuilderType() == GuilderType::SOLO || size >= preferred || size < preferred / 4)
            {
                continue;
            }
        }

        bool const isInGroup = bot->GetGroup() && bot->GetGroup()->IsMember(guid);
        if (!isInGroup && ServerFacade::instance().GetDistance2d(bot, player) > sPlayerbotAIConfig.SpellDistance)
        {
            continue;
        }

        if (sPlayerbotAIConfig.InviteChat)
        {
            TalkAbout(player, guild, isInGroup);
        }

        if (botAI->DoSpecificAction("ginvite", Event("guild management", guid), true))
        {
            if (sPlayerbotAIConfig.InviteChat)
            {
                return true;
            }

            ++found;
        }
    }

    return found > 0;
}

// The first texts are the most frequent ones, as in cmangos.
void GuildManageNearbyAction::TalkAbout(Player* player, Guild const* guild, bool isInGroup)
{
    static std::vector<std::vector<char const*>> const texts = {
        {"Hey %name do you want to join my guild?"},
        {"Hey man you wanna join my guild %name?"},
        {"I think you would be a good contribution to %guildname. Would you like to join %name?"},
        {"My guild %guildname has %members quality members. Would you like to make it 1 more %name?"},
        {"Hey %name do you want to join %guildname? We have %members members and looking to become number 1 of the "
         "server."},
        {"I'm not really good at smalltalk. Do you wanna join my guild %name?"},
        {"Welcome to %zone_name.... do you want to join my guild %name?"},
        {"%name, you should join my guild!"},
        {"%name, I got this guild...."},
        {"You are actually going to join my guild %name?", "Haha.. you are the man! We are going to raid Molten..."},
        {"Hey Hey! do you guys wanna join my gild????",
         "We've got a bunch of high levels and we are really super friendly..",
         "..and watch your dog and do your homework...", "..and we raid once a week and are working on MC raids...",
         "..and we have more members than just me...",
         "..and please stop I'm lonenly and we can get a ride the whole time...",
         "..and it's really beautifull and I feel like crying...",
         "So what do you guys say are you going to join are you going to join?"}};
    uint32 const last = texts.size() - 1;
    AreaTableEntry const* zone = botAI->GetCurrentZone();
    _lines.clear();
    for (char const* text : texts[urand(0, last) * urand(0, last) / last])
    {
        _lines.push_back(PlayerbotTextMgr::instance().GetBotTextOrDefault(
            text, text,
            {{"%name", player->GetName()},
             {"%guildname", guild->GetName()},
             {"%members", std::to_string(guild->GetMemberSize())},
             {"%zone_name", zone ? PlayerbotAI::GetLocalizedAreaName(zone) : guild->GetName()}}));
    }

    Say(_lines.front(), isInGroup);
    _lines.pop_front();
}

void GuildManageNearbyAction::Say(std::string const& line, bool isInGroup)
{
    if (isInGroup)
    {
        botAI->SayToParty(line);
    }
    else
    {
        bot->Say(line, bot->GetTeamId() == TEAM_ALLIANCE ? LANG_COMMON : LANG_ORCISH);
    }
}

bool GuildManageNearbyAction::isUseful()
{
    Guild const* guild = sGuildMgr->GetGuildById(bot->GetGuildId());
    return guild && (guild->HasRankRight(bot, GR_RIGHT_DEMOTE) || guild->HasRankRight(bot, GR_RIGHT_PROMOTE) ||
                     guild->HasRankRight(bot, GR_RIGHT_INVITE));
}

bool GuildLeaveAction::Execute(Event event)
{
    // cmangos: the guilds are shared with players on other maps.
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return true;
    }

    Player* owner = event.getOwner();
    if (owner && !botAI->GetSecurity()->CheckLevelFor(PLAYERBOT_SECURITY_INVITE, false, owner, true))
    {
        botAI->TellError("Sorry, I am happy in my guild :)");
        return false;
    }

    WorldPackets::Guild::GuildLeave data = WorldPacket(CMSG_GUILD_LEAVE);
    bot->GetSession()->HandleGuildLeaveOpcode(data);
    return true;
}

bool GuildLeaveAction::isUseful()
{
    return bot->GetGuildId();
}
