/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "StartDuelAction.h"

#include <algorithm>

#include "Containers.h"
#include "DBCStores.h"
#include "ObjectAccessor.h"
#include "Playerbots.h"
#include "SocialMgr.h"

bool StartDuelAction::IsDuelArea(Player const* player)
{
    AreaTableEntry const* area = sAreaTableStore.LookupEntry(player->GetAreaId());
    return area && (area->flags & AREA_FLAG_ALLOW_DUELS);
}

bool StartDuelAction::CanChallenge(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    AiObjectContext* context = botAI->GetAiObjectContext();
    constexpr uint8 MIN_LEVEL = 3;
    constexpr uint8 MIN_HEALTH = 90;
    // Not while it does something for its player.
    if (botAI->HasGameClientMaster() && !botAI->GetMaster()->isAFK())
    {
        return false;
    }

    return bot->GetLevel() >= MIN_LEVEL && bot->IsAlive() && !bot->IsInCombat() && !bot->duel && !bot->IsInFlight() &&
           !bot->InBattleground() && IsDuelArea(bot) &&
           !sPlayerbotAIConfig.IsPvpProhibited(bot->GetZoneId(), bot->GetAreaId()) &&
           AI_VALUE2(uint8, "health", "self target") >= MIN_HEALTH;
}

bool StartDuelAction::isUseful()
{
    return CanChallenge(botAI) && !bot->IsMounted() && !bot->isMoving() && !IsEnemyNear();
}

// In cmangos any enemy in sight. A bot sees one from nearly every town, also behind the walls.
bool StartDuelAction::IsEnemyNear()
{
    constexpr float RANGE = 30.0f;
    return std::ranges::any_of(AI_VALUE(GuidVector, "possible targets"),
                               [this](ObjectGuid guid)
                               {
                                   Unit const* enemy = botAI->GetUnit(guid);
                                   return enemy && bot->IsWithinDistInMap(enemy, RANGE);
                               });
}

bool StartDuelAction::IsOpponent(PlayerbotAI* botAI, Player* player)
{
    Player const* bot = botAI->GetBot();
    constexpr uint8 MAX_LEVELS_ABOVE = 3;
    constexpr uint8 MAX_LEVELS_BELOW = 10;
    return player && botAI->IsSafe(player) && player->IsAlive() && !player->IsInCombat() && !player->duel &&
           !player->IsMounted() && !player->IsGameMaster() &&
           player->GetLevel() <= bot->GetLevel() + MAX_LEVELS_ABOVE &&
           bot->GetLevel() <= player->GetLevel() + MAX_LEVELS_BELOW && IsDuelArea(player) && player->GetSocial() &&
           !player->GetSocial()->HasIgnore(bot->GetGUID());
}

GuidVector StartDuelAction::FindOpponents(PlayerbotAI* botAI, GuidSet const& visited)
{
    AiObjectContext* context = botAI->GetAiObjectContext();
    GuidVector opponents;
    if (!botAI->HasStrategy("start duel", BOT_STATE_NON_COMBAT) || !CanChallenge(botAI))
    {
        return opponents;
    }

    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest friendly players"))
    {
        if (Player* player = ObjectAccessor::GetPlayer(*botAI->GetBot(), guid);
            player && !visited.contains(guid) && !player->isMoving() && IsOpponent(botAI, player))
        {
            opponents.push_back(guid);
        }
    }

    return opponents;
}

bool StartDuelAction::IsOpponentNear(Player* player)
{
    constexpr float RANGE = 10.0f;
    return IsOpponent(botAI, player) && bot->IsWithinDistInMap(player, RANGE) && bot->IsWithinLOSInMap(player);
}

bool StartDuelAction::Execute(Event event)
{
    constexpr uint32 SPELL_DUEL = 7266;
    // The one that it visits, or somebody near it.
    ObjectGuid const visited = event.getObject();
    std::vector<Player*> opponents;
    for (ObjectGuid const& guid : visited ? GuidVector{visited} : AI_VALUE(GuidVector, "nearest friendly players"))
    {
        if (Player* player = ObjectAccessor::GetPlayer(*bot, guid); IsOpponentNear(player))
        {
            opponents.push_back(player);
        }
    }

    if (opponents.empty())
    {
        return false;
    }

    Player* opponent = Acore::Containers::SelectRandomContainerElement(opponents);
    LOG_DEBUG("playerbots", "[Duel] {} (level {}) challenges {} (level {})", bot->GetName(), bot->GetLevel(),
              opponent->GetName(), opponent->GetLevel());
    bot->SetFacingToObject(opponent);
    return botAI->CastSpell(SPELL_DUEL, opponent);
}
