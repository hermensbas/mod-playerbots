/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "UldMultipliers.h"
#include "Action.h"
#include "EncounterHelpers.h"
#include "Playerbots.h"
#include "UldBossHelper.h"

float UlduarHoldMultiplier::GetValue(Action* action)
{
    std::string const name = action->getName();
    bool const isFollow = name == "follow" && botAI->GetState() == BOT_STATE_NON_COMBAT;
    if (!isFollow && name != "tank face")
        return 1.0f;

    Value<uint32>* boss = context->GetValue<uint32>(isFollow ? "ulduar no follow" : "ulduar no tank face");
    if (!boss->Get())
        return 1.0f;

    if (EncounterHelpers::IsBossInProgress(bot, ULDUAR_MAP_ID, boss->Get()))
        return 0.0f;

    boss->Set(0);
    return 1.0f;
}
