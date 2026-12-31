/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgTriggers.h"
#include "NewRpgHelpers.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"

bool NewRpgStatusTrigger::IsActive()
{
    return status == botAI->rpgInfo.GetStatus();
}

bool FightsForItsWorkTrigger::IsActive()
{
    NewRpgInfo& info = botAI->rpgInfo;
    NewRpgStatus const status = info.GetStatus();
    bool const needsCreatures = status == RPG_DO_QUEST || status == RPG_DO_GRIND_NEAR || status == RPG_DO_GATHER;
    return needsCreatures && (info.staysNearPlayer || NewRpgHelpers::HasOrder(botAI)) &&
           !botAI->HasStrategy("grind", BOT_STATE_NON_COMBAT) && NoTargetTrigger::IsActive();
}

bool CanCraftTrigger::IsActive()
{
    NewRpgInfo& info = botAI->rpgInfo;
    if (!info.IsTimeToCraft())
    {
        return false;
    }

    if (bot->IsInCombat() || bot->IsInFlight() || bot->IsNonMeleeSpellCast(false))
    {
        return false;
    }

    uint32 const pause = NewRpgInfo::MIN_CRAFT_PAUSE + bot->GetGUID().GetCounter() % NewRpgInfo::MIN_CRAFT_PAUSE;
    uint32 const time = GetMSTimeDiffToNow(info.craftStart);
    if (info.craftStart && time > NewRpgInfo::CRAFT_TIME && time < NewRpgInfo::CRAFT_TIME + pause)
    {
        return false;
    }

    return NewRpgHelpers::HasSomethingToMake(botAI);
}
