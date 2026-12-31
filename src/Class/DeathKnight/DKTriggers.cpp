/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "DKTriggers.h"
#include "DKActions.h"
#include "GenericTriggers.h"
#include "Playerbots.h"
#include "SharedDefines.h"
#include <string>

bool DKPresenceTrigger::IsActive()
{
    Unit* target = GetTarget();
    return !botAI->HasAura("blood presence", target) && !botAI->HasAura("unholy presence", target) &&
           !botAI->HasAura("frost presence", target);
}

bool PestilenceGlyphTrigger::IsActive()
{
    if (!SpellTrigger::IsActive())
    {
        return false;
    }
    if (!bot->HasAura(63334))
    {
        return false;
    }
    Aura* blood_plague = botAI->GetAura("blood plague", GetTarget(), true, true);
    Aura* frost_fever = botAI->GetAura("frost fever", GetTarget(), true, true);
    if ((blood_plague && blood_plague->GetDuration() <= 3000) || (frost_fever && frost_fever->GetDuration() <= 3000))
    {
        return true;
    }
    return false;
}

// Based on runeSlotTypes
bool HighBloodRuneTrigger::IsActive()
{
    return bot->GetRuneCooldown(0) <= 2000 && bot->GetRuneCooldown(1) <= 2000;
}

bool HighFrostRuneTrigger::IsActive()
{
    return bot->GetRuneCooldown(4) <= 2000 && bot->GetRuneCooldown(5) <= 2000;
}

bool HighUnholyRuneTrigger::IsActive()
{
    return bot->GetRuneCooldown(2) <= 2000 && bot->GetRuneCooldown(3) <= 2000;
}

bool NoRuneTrigger::IsActive()
{
    for (uint32 i = 0; i < MAX_RUNES; ++i)
    {
        if (!bot->GetRuneCooldown(i))
        {
            return false;
        }
    }
    return true;
}

bool DesolationTrigger::IsActive()
{
    return bot->HasAura(66817) && BuffTrigger::IsActive();
}

bool DeathAndDecayCooldownTrigger::IsActive()
{
    uint32 spellId = AI_VALUE2(uint32, "spell id", name);
    if (!spellId || !CastDeathAndDecayAction::IsWorthTheRunes(botAI))
    {
        return true;
    }

    return bot->GetSpellHistory()->GetRemainingCooldown(spellId) >= 2000;
}

bool ChainsOfIceTrigger::IsActive()
{
    Unit* target = GetTarget();
    if (!target || !target->IsAlive() || !target->isMoving() || bot->IsWithinMeleeRange(target) ||
        target->HasRootAura() || target->HasUnitState(UNIT_STATE_STUNNED))
    {
        return false;
    }

    // A melee player that attacks the bot comes by itself.
    if (target->IsPlayer() && target->GetVictim() == bot && PlayerbotAI::IsMelee(target->ToPlayer(), true))
    {
        return false;
    }

    // Three kinds of movement of a creature that runs away or to its friends.
    MovementGeneratorType const movement = target->GetMotionMaster()->GetCurrentMovementGeneratorType();
    bool const isRunning = target->IsPlayer() || movement == FLEEING_MOTION_TYPE ||
                           movement == TIMED_FLEEING_MOTION_TYPE || movement == ASSISTANCE_MOTION_TYPE;
    return isRunning && BuffTrigger::IsActive();
}

bool DeathGripTrigger::IsActive()
{
    // The alternative of the action is Icy Touch. While Death Grip is not ready, that would take the runes for Chains
    // of Ice and Obliterate.
    constexpr float RANGE = 30.0f;
    Unit* target = GetTarget();
    return target && !bot->IsWithinMeleeRange(target) && bot->IsWithinCombatRange(target, RANGE) &&
           (target->IsPlayer() || !bot->GetGroup()) && SpellCanBeCastTrigger::IsActive();
}

bool RaiseAllyTrigger::IsActive()
{
    uint32 const spellId = AI_VALUE2(uint32, "spell id", spell);
    return spellId && !bot->GetSpellHistory()->HasCooldown(spellId) && CastRaiseAllyAction::FindTarget(botAI);
}

bool HysteriaTrigger::IsActive()
{
    uint32 const spellId = AI_VALUE2(uint32, "spell id", spell);
    return spellId && !bot->GetSpellHistory()->HasCooldown(spellId) && CastHysteriaAction::FindTarget(botAI);
}

bool HungeringColdTrigger::IsActive()
{
    return AI_VALUE2(uint8, "health", "self target") < sPlayerbotAIConfig.MediumHealth &&
           AI_VALUE(uint8, "my attacker count") >= 2 && SpellCanBeCastTrigger::IsActive();
}

bool RaiseDeadTrigger::IsActive()
{
    constexpr uint32 SPELL_MASTER_OF_GHOULS = 52143;
    return bot->HasAura(SPELL_MASTER_OF_GHOULS) && NoPetTrigger::IsActive();
}
