/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GuildTriggers.h"
#include "GuildMgr.h"
#include "Playerbots.h"
#include "World.h"
#include "WorldConfig.h"

bool PetitionTurnInTrigger::IsActive()
{
    return !bot->GetGuildId() && AI_VALUE2(uint32, "item count", chat->FormatQItem(5863)) &&
           AI_VALUE(uint8, "petition signs") >= sWorld->getIntConfig(CONFIG_MIN_PETITION_SIGNS);
}

bool BuyTabardTrigger::IsActive()
{
    return bot->GetGuildId() && !AI_VALUE2(uint32, "item count", chat->FormatQItem(5976));
}

bool LeaveLargeGuildTrigger::IsActive()
{
    constexpr uint32 MAX_MEMBERS = 1000;
    Guild const* guild = sGuildMgr->GetGuildById(bot->GetGuildId());
    if (!guild || IsSelfBot(bot) || botAI->HasGameClientMaster() || botAI->IsAltBot())
    {
        return false;
    }

    if (guild->GetMemberSize() >= MAX_MEMBERS)
    {
        return true;
    }

    if (!sPlayerbotAIConfig.RandomBotGuildNearby || guild->GetLeaderGUID() == bot->GetGUID() || botAI->IsInRealGuild())
    {
        return false;
    }

    // Only when the leader is a bot.
    Player* leader = ObjectAccessor::FindPlayer(guild->GetLeaderGUID());
    return leader && GET_PLAYERBOT_AI(leader) && !IsSelfBot(leader) &&
           guild->GetMemberSize() > botAI->GetMaxPreferredGuildSize();
}
