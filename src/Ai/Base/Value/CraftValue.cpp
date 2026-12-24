/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 *
 * Ported from cmangos-playerbots.
 */

#include "CraftValue.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <algorithm>
#include <limits>

uint32 HasReagentsForValue::Calculate()
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(std::stoi(getQualifier()));
    if (!spellInfo)
        return 0;

    uint32 casts = std::numeric_limits<uint32>::max();
    for (uint8 i = 0; i < MAX_SPELL_REAGENTS; ++i)
        if (spellInfo->Reagent[i] > 0 && spellInfo->ReagentCount[i])
            casts = std::min(casts, bot->GetItemCount(spellInfo->Reagent[i]) / spellInfo->ReagentCount[i]);

    return casts;
}
