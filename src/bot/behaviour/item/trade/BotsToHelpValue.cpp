/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "BotsToHelpValue.h"
#include "Containers.h"
#include "ObjectAccessor.h"
#include "Playerbots.h"
#include "RandomPlayerbotMgr.h"

bool BotsToHelpValue::CanHelpOthers()
{
    return sRandomPlayerbotMgr.IsRandomBot(bot) && !botAI->HasGameClientMaster() && botAI->rpgInfo.HasTime() &&
           bot->IsAlive() && !bot->IsInCombat() && !bot->IsInFlight() && !bot->IsMounted() && !bot->InBattleground() &&
           botAI->AllowActivity(OUT_OF_PARTY_ACTIVITY);
}

// Not somebody who hides: a buff would show where a rogue is.
bool BotsToHelpValue::IsNearAndCalm(Player* player)
{
    return botAI->IsSafe(player) && player->IsAlive() && !player->IsInCombat() && !player->duel &&
           !player->IsGameMaster() && bot->GetDistance(player) < sPlayerbotAIConfig.SpellDistance &&
           !player->HasStealthAura() && !player->HasInvisibilityAura();
}

bool BotsToHelpValue::CanBeHelped(Player* player)
{
    // A person can play the character of a random bot: then it has no AI.
    PlayerbotAI* playerAI = GET_PLAYERBOT_AI(player);
    return playerAI && sRandomPlayerbotMgr.IsRandomBot(player) && !playerAI->HasGameClientMaster() &&
           IsNearAndCalm(player);
}

bool PlayersToBuffValue::CanBeHelped(Player* player)
{
    return IsNearAndCalm(player);
}

GuidVector BotsToHelpValue::Calculate()
{
    // In a full city a look at all of them would take too long.
    constexpr std::size_t MAX_BOTS = 5;

    GuidVector result;
    if (!CanHelpOthers())
    {
        return result;
    }

    GuidVector players = AI_VALUE(GuidVector, "nearest friendly players");
    Acore::Containers::RandomShuffle(players);
    for (ObjectGuid const& guid : players)
    {
        Player* player = ObjectAccessor::GetPlayer(*bot, guid);
        if (!player || !CanBeHelped(player))
        {
            continue;
        }

        result.push_back(guid);
        if (result.size() >= MAX_BOTS)
        {
            break;
        }
    }

    return result;
}
