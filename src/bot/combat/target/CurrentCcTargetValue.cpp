/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CurrentCcTargetValue.h"
#include "Group.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"

// "attackers" leaves out an enemy that is under control already.
Unit* CurrentCcTargetValue::Calculate()
{
    for (ObjectGuid const guid : AI_VALUE(GuidVector, "possible targets no los"))
    {
        Unit* unit = botAI->GetUnit(guid);
        Aura const* aura = unit ? botAI->GetAura(qualifier, unit) : nullptr;
        if (aura && (aura->GetCasterGUID() == bot->GetGUID() ||
                     (bot->GetGroup() && bot->GetGroup()->IsMember(aura->GetCasterGUID()))))
        {
            return unit;
        }
    }

    return nullptr;
}
