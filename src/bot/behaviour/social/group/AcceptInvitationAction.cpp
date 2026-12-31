/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AcceptInvitationAction.h"
#include "BotEventCounter.h"
#include "Event.h"
#include "Formations.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "ObjectAccessor.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotFactory.h"
#include "PlayerbotSecurity.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "RandomPlayerbotMgr.h"
#include "WorldPacket.h"

// From cmangos: in the chat of their guild, or for everybody around them.
void AcceptInvitationAction::SayYes(Player* inviter)
{
    if (!sPlayerbotAIConfig.InviteChat || !sRandomPlayerbotMgr.IsRandomBot(bot))
    {
        return;
    }

    std::map<std::string, std::string> const placeholders = {{"%name", inviter->GetName()}};
    std::string const text = urand(0, 3) ? PlayerbotTextMgr::instance().GetBotTextOrDefault(
                                               "invite_accept", "Send me an invite %name!", placeholders)
                                         : PlayerbotTextMgr::instance().GetBotTextOrDefault(
                                               "join_accept", "Sure I will join you.", placeholders);
    Guild* guild = sGuildMgr->GetGuildById(bot->GetGuildId());
    if (guild && inviter->GetGuildId() == bot->GetGuildId())
    {
        guild->BroadcastToGuild(bot->GetSession(), false, text, LANG_UNIVERSAL);
    }
    else if (bot->GetDistance(inviter) < sPlayerbotAIConfig.SpellDistance * 1.5f)
    {
        bot->Say(text, bot->GetTeamId() == TEAM_ALLIANCE ? LANG_COMMON : LANG_ORCISH);
    }
}

bool AcceptInvitationAction::Execute(Event event)
{
    // cmangos: the groups are shared with players on other maps.
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return true;
    }

    Group* grp = bot->GetGroupInvite();
    if (!grp)
    {
        return false;
    }
    Player* inviter = ObjectAccessor::FindPlayer(grp->GetLeaderGUID());
    if (!inviter)
    {
        return false;
    }

    if (!botAI->GetSecurity()->CheckLevelFor(PLAYERBOT_SECURITY_INVITE, false, inviter))
    {
        WorldPacket data(SMSG_GROUP_DECLINE, 10);
        data << bot->GetName();
        inviter->SendDirectMessage(&data);
        bot->UninviteFromGroup();
        return false;
    }

    if (bot->isAFK() && !IsSelfBot(bot))
    {
        bot->ToggleAFK();
    }

    WorldPacket p;
    uint32 roles_mask = 0;
    p << roles_mask;
    bot->GetSession()->HandleGroupAcceptOpcode(p);

    if (!bot->GetGroup() || !bot->GetGroup()->IsMember(inviter->GetGUID()))
    {
        return false;
    }

    // From cmangos: with an old lock of its own the bot would go into another copy of the raid than its group.
    if (sRandomPlayerbotMgr.IsRandomBot(bot) && !bot->GetMap()->IsDungeon())
    {
        PlayerbotFactory(bot, bot->GetLevel()).UnbindInstance();
    }

    if (sRandomPlayerbotMgr.IsRandomBot(bot) || sRandomPlayerbotMgr.IsFreeAlt(bot))
    {
        botAI->SetMaster(inviter);
    }
    // else
    // PlayerbotRepository::instance().Save(botAI);

    botAI->ResetStrategies(true);
    botAI->ChangeStrategy(std::string("+") + sPlayerbotAIConfig.GetFollowStrategy() + ",-lfg,-bg",
                          BOT_STATE_NON_COMBAT);
    botAI->Reset();

    botAI->TellMaster(PlayerbotTextMgr::instance().GetBotTextOrDefault("hello", "Hello", {}));

    // From cmangos: it walks in the formation of the bot that leads it.
    PlayerbotAI* inviterAI = GET_PLAYERBOT_AI(inviter);
    if (inviterAI && !IsSelfBot(inviter))
    {
        auto const getFormation = [](PlayerbotAI* ai)
        { return static_cast<FormationValue*>(ai->GetAiObjectContext()->GetValue<Formation*>("formation")); };
        getFormation(botAI)->Load(getFormation(inviterAI)->Save());
        SayYes(inviter);
        sBotEventCounter.Add(bot, BotEvent::GROUP_JOINED);
        return true;
    }

    if (sPlayerbotAIConfig.SummonWhenGroup && bot->GetDistance(inviter) > sPlayerbotAIConfig.SightDistance)
    {
        Teleport(inviter, bot, true);
    }
    return true;
}
