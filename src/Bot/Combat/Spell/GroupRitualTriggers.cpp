/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GroupRitualTriggers.h"
#include "GroupRitualActions.h"
#include "Playerbots.h"

bool GroupRitualTrigger::IsActive()
{
    uint32 const spellId = AI_VALUE2(uint32, "spell id", spell);
    return spellId && CastGroupRitualAction::IsWanted(botAI, spellId);
}

bool CanJoinGroupRitualTrigger::IsActive()
{
    return JoinGroupRitualAction::FindPortal(botAI);
}

bool CanUseGroupRitualTrigger::IsActive()
{
    return UseGroupRitualAction::FindTable(botAI);
}

bool InGroupRitualTrigger::IsActive()
{
    return CastGroupRitualAction::IsIn(bot);
}
