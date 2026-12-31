/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "XpGainAction.h"
#include "BroadcastHelper.h"
#include "Event.h"
#include "GuildMgr.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"

bool XpGainAction::Execute(Event event)
{
    context->GetValue<uint32>("death count")->Set(0);

    WorldPacket p(event.getPacket());  // (8+4+1+4+8)
    ObjectGuid guid;
    // uint32 xpgain;
    // uint8 type = 0;  // 00-kill_xp type, 01-non_kill_xp type
    // uint32 givenXp = 0;
    // float groupBonus = 0;

    p.rpos(0);
    p >> guid;    // 8 victim
    // p >> xpgain;  // 1 given experience
    // p >> type;    // 1 00-kill_xp type, 01-non_kill_xp type

    // if (!type)
    // {
    //     p >> givenXp;     // 4 experience without rested bonus
    //     p >> groupBonus;  // 8 group bonus
    // }

    Creature* creature = botAI->GetCreature(guid);
    if (creature && !creature->GetMap()->IsDungeon())
    {
        BroadcastHelper::BroadcastCreatureKill(botAI, bot, creature);
    }

    // The rate of the experience is in the script (OnPlayerGiveXP).
    return true;
}
