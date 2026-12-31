/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GuildAcceptAction.h"
#include "Event.h"
#include "GuildMgr.h"
#include "GuildPackets.h"
#include "PlayerbotSecurity.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"

bool GuildAcceptAction::Execute(Event event)
{
    // cmangos: the guilds are shared with players on other maps.
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return true;
    }

    WorldPacket p(event.getPacket());
    p.rpos(0);
    Player* inviter = nullptr;
    std::string Invitedname;
    p >> Invitedname;

    if (normalizePlayerName(Invitedname))
    {
        inviter = ObjectAccessor::FindPlayerByName(Invitedname.c_str());
    }

    if (!inviter)
    {
        return false;
    }

    // From cmangos: a bot that refuses another bot says why, so that players near them hear it too.
    auto const refuseAloud = [this, inviter](std::string const& text)
    {
        if (sPlayerbotAIConfig.InviteChat && GET_PLAYERBOT_AI(inviter) && inviter->IsInMap(bot) &&
            bot->GetExactDist2d(inviter) < sPlayerbotAIConfig.SpellDistance * 1.5f)
        {
            bot->Say(PlayerbotTextMgr::instance().GetBotTextOrDefault(text, text, {{"%name", inviter->GetName()}}),
                     bot->GetTeamId() == TEAM_ALLIANCE ? LANG_COMMON : LANG_ORCISH);
        }
    };

    bool accept = true;
    uint32 guildId = inviter->GetGuildId();
    if (!guildId)
    {
        botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault("guild_accept_inviter_not_in_guild",
                                                                          "You are not in a guild!", {}));
        refuseAloud("You are not in a guild %name!");
        accept = false;
    }
    else if (bot->GetGuildId())
    {
        botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault("guild_accept_already_in_guild",
                                                                          "Sorry, I am in a guild already", {}));
        refuseAloud("Sorry, I am in a guild already %name.");
        accept = false;
    }
    else if (!botAI->GetSecurity()->CheckLevelFor(PLAYERBOT_SECURITY_INVITE, false, inviter, true))
    {
        botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault(
            "guild_accept_declined", "Sorry, I don't want to join your guild :(", {}));
        refuseAloud("Sorry, I don't want to join your guild %name :(.");
        accept = false;
    }

    // cmangos: the core has a limit of members.
    constexpr uint32 MAX_MEMBERS = 1000;
    if (Guild const* guild = sGuildMgr->GetGuildById(guildId); accept && guild && guild->GetMemberSize() > MAX_MEMBERS)
    {
        botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault(
            "guild_accept_too_large", "Your guild has more than 1000 members, I would rather not join it.", {}));
        refuseAloud("%name, your guild has more than 1000 members, I would rather not join it.");
        accept = false;
    }

    if (accept && sPlayerbotAIConfig.InviteChat && !botAI->HasGameClientMaster() && GET_PLAYERBOT_AI(inviter) &&
        inviter->IsInMap(bot) && bot->GetExactDist2d(inviter) < sPlayerbotAIConfig.SpellDistance * 1.5f)
    {
        bot->Say(urand(0, 3) ? "Sounds good " + inviter->GetName() + " sign me up!" : "I would love to join!",
                 bot->GetTeamId() == TEAM_ALLIANCE ? LANG_COMMON : LANG_ORCISH);
    }

    if (accept)
    {
        WorldPackets::Guild::AcceptGuildInvite data = WorldPacket(CMSG_GUILD_ACCEPT);
        bot->GetSession()->HandleGuildAcceptOpcode(data);
    }
    else
    {
        WorldPackets::Guild::GuildDeclineInvitation data = WorldPacket(CMSG_GUILD_DECLINE);
        bot->GetSession()->HandleGuildDeclineOpcode(data);
    }

    return true;
}
