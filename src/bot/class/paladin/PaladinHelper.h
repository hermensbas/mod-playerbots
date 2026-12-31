/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PALADINHELPER_H
#define PLAYERBOTS_PALADINHELPER_H

#include "Player.h"
#include "PlayerbotAI.h"
#include "Unit.h"
#include <initializer_list>

namespace ai::paladin
{
static constexpr uint32 SPELL_HAND_OF_PROTECTION = 1022;
static constexpr uint32 SPELL_HAND_OF_SALVATION = 1038;
static constexpr uint32 SPELL_HAND_OF_FREEDOM = 1044;
static constexpr uint32 SPELL_HAND_OF_SACRIFICE = 6940;
static constexpr uint32 SPELL_RIGHTEOUS_FURY = 25780;

static constexpr uint32 HOLY_SHIELD_REFRESH_MS = 2000;

/// Has the target one of these spells from this paladin?
inline bool HasHandFromCaster(Unit* target, Unit* caster, std::initializer_list<uint32> spellIds)
{
    if (!target || !caster)
    {
        return false;
    }

    for (uint32 spellId : spellIds)
    {
        if (target->HasAura(spellId, caster->GetGUID()))
        {
            return true;
        }
    }

    return false;
}

/// Has the target any hand from this paladin? Only one at a time works.
inline bool HasAnyPaladinHandFromCaster(Unit* target, Unit* caster)
{
    return HasHandFromCaster(
        target, caster,
        {SPELL_HAND_OF_PROTECTION, SPELL_HAND_OF_SALVATION, SPELL_HAND_OF_FREEDOM, SPELL_HAND_OF_SACRIFICE});
}

/// After a change of the talents. The core does it only when a player switches between the two builds.
inline void DropRighteousFury(Player* bot)
{
    if (!PlayerbotAI::IsTank(bot, true))
    {
        bot->RemoveAurasDueToSpell(SPELL_RIGHTEOUS_FURY);
    }
}
}

#endif
