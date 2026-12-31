/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 *
 * Ported from cmangos-playerbots.
 */

#include "DeadValues.h"
#include "Corpse.h"
#include "GameGraveyard.h"
#include "Player.h"
#include "Playerbots.h"
#include <ctime>

namespace
{
// A ghost that is dead for this long, in seconds, goes to the graveyard: the first after a second death in
// a row, the other always.
constexpr time_t DEAD_TIME_AFTER_DEATHS = 10 * MINUTE;
constexpr time_t DEAD_TIME_MAX = 20 * MINUTE;
}  // namespace

// cmangos also counts the deaths in a row here (8, 10 and 15). This module teleports the bot away before
// that (FindCorpseAction).
bool ShouldSpiritHealerValue::Calculate()
{
    // With a player the bot goes to the spirit healer on command.
    if (botAI->HasGameClientMaster() || bot->InBattleground())
    {
        return false;
    }

    Corpse* corpse = bot->GetCorpse();
    if (!corpse || !bot->HasPlayerFlag(PLAYER_FLAGS_GHOST))
    {
        return false;
    }

    // Nothing to lose
    constexpr uint32 SPELL_RESURRECTION_SICKNESS = 15007;
    constexpr uint8 BROKEN = 10;
    if (bot->HasAura(SPELL_RESURRECTION_SICKNESS) || AI_VALUE(uint8, "durability") < BROKEN)
    {
        return true;
    }

    time_t const deadTime = time(nullptr) - corpse->GetGhostTime();
    if (deadTime > DEAD_TIME_MAX || (deadTime > DEAD_TIME_AFTER_DEATHS && AI_VALUE(uint32, "death count") > 1))
    {
        return true;
    }

    // What the ghost saw first counts until it revives.
    if (AI_VALUE2(bool, "manual bool", "enemies near graveyard"))
    {
        return false;
    }

    if (AI_VALUE2(bool, "manual bool", "enemies near corpse"))
    {
        return true;
    }

    if (AI_VALUE(GuidVector, "possible targets").empty())
    {
        return false;
    }

    GraveyardStruct const* graveyard = sGraveyard->GetClosestGraveyard(bot, bot->GetTeamId());
    if (graveyard && graveyard->Map == bot->GetMapId() &&
        bot->GetDistance2d(graveyard->x, graveyard->y) < sPlayerbotAIConfig.SightDistance)
    {
        SET_AI_VALUE2(bool, "manual bool", "enemies near graveyard", true);
        return false;
    }

    if (bot->GetMapId() == corpse->GetMapId() && bot->GetDistance2d(corpse) < sPlayerbotAIConfig.SightDistance)
    {
        SET_AI_VALUE2(bool, "manual bool", "enemies near corpse", true);
        return true;
    }

    return false;
}
