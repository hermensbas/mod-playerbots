/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SpellCastUsefulValue.h"
#include "LastSpellCastValue.h"
#include "Playerbots.h"

bool SpellCastUsefulValue::Calculate()
{
    uint32 spellid = AI_VALUE2(uint32, "spell id", qualifier);
    if (!spellid)
    {
        return true;  // there can be known alternatives
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellid);
    if (!spellInfo)
    {
        return true;  // there can be known alternatives
    }

    if ((spellInfo->Attributes & SPELL_ATTR0_ON_NEXT_SWING_NO_DAMAGE) != 0 ||
        (spellInfo->Attributes & SPELL_ATTR0_ON_NEXT_SWING) != 0)
    {
        // It waits for the next swing. A bot that does not swing yet starts that first, with the action "melee". The
        // cast works all the same, so without this check the bot orders it on every update for ever, for example when
        // it was still on its mount at the start of the fight. cmangos gets off the mount before it attacks.
        if (!bot->HasUnitState(UNIT_STATE_MELEE_ATTACKING))
        {
            return false;
        }

        // Any ability that waits for the next swing, not only the same one: Cleave and Heroic Strike would replace each
        // other on every update and leave no turn for the rest.
        if (Spell* spell = bot->GetCurrentSpell(CURRENT_MELEE_SPELL); spell && spell->IsNextMeleeSwingSpell())
        {
            return false;
        }
    }
    else
    {
        // uint32 lastSpellId = AI_VALUE(LastSpellCast&, "last spell cast").id;
        // if (spellid == lastSpellId)
        //     if (Spell* const pSpell = bot->FindCurrentSpellBySpellId(lastSpellId))
        //         return false;
    }

    if (spellInfo->IsAutoRepeatRangedSpell() && bot->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL) &&
        bot->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL)->m_spellInfo->Id == spellid)
    {
        return false;
    }

    if (qualifier == "windfury weapon" || qualifier == "flametongue weapon" || qualifier == "frostbrand weapon" ||
        qualifier == "rockbiter weapon" || qualifier == "earthliving weapon" || qualifier == "spellstone")
    {
        if (Item* item = AI_VALUE2(Item*, "item for spell", spellid);
            item && item->IsInWorld() && item->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT))
        {
            return false;
        }
    }

    std::set<uint32>& skipSpells = AI_VALUE(std::set<uint32>&, "skip spells list");
    if (skipSpells.find(spellid) != skipSpells.end())
    {
        return false;
    }

    std::string const spellName = spellInfo->SpellName[0];
    for (uint32 skipSpellId : skipSpells)
    {
        SpellInfo const* skipSpellInfo = sSpellMgr->GetSpellInfo(skipSpellId);
        if (!skipSpellInfo)
        {
            continue;
        }

        std::wstring wnamepart;
        if (!Utf8toWStr(skipSpellInfo->SpellName[0], wnamepart))
        {
            continue;
        }

        wstrToLower(wnamepart);
        if (!spellName.empty() && spellName.length() == wnamepart.length() && Utf8FitTo(spellName, wnamepart))
        {
            return false;
        }
    }

    return true;
}
