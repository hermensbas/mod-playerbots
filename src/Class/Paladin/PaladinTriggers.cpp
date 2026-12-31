/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "PaladinTriggers.h"
#include "GenericBuffUtils.h"
#include "PaladinActions.h"
#include "PaladinHelper.h"
#include "Playerbots.h"

HolyShieldTrigger::HolyShieldTrigger(PlayerbotAI* botAI)
    : BuffTrigger(botAI, "holy shield", 1, false, false, ai::paladin::HOLY_SHIELD_REFRESH_MS)
{
}

bool SealTrigger::IsActive()
{
    Unit* target = GetTarget();
    return !botAI->HasAura("seal of justice", target) && !botAI->HasAura("seal of command", target) &&
           !botAI->HasAura("seal of vengeance", target) && !botAI->HasAura("seal of corruption", target) &&
           !botAI->HasAura("seal of righteousness", target) && !botAI->HasAura("seal of light", target) &&
           (!botAI->HasAura("seal of wisdom", target) || AI_VALUE2(uint8, "mana", "self target") > 70);
}

bool CrusaderAuraTrigger::IsActive()
{
    Unit* target = GetTarget();
    return AI_VALUE2(bool, "mounted", "self target") && !botAI->HasAura("crusader aura", target);
}

bool OwnAuraTrigger::IsActive()
{
    return !CastFreeAuraAction::IsGivenByOther(bot, spell) && BuffTrigger::IsActive();
}

bool FreeAuraTrigger::IsActive()
{
    return !CastFreeAuraAction::FindAura(botAI).empty();
}

bool DivineShieldLowHealthTrigger::IsActive()
{
    return botAI->HasAura("divine shield", bot) && AI_VALUE2(uint8, "health", "self target") < 80;
}

bool HandOfSacrificeTrigger::IsActive()
{
    Unit* target = GetTarget();
    Player* tank = target ? target->ToPlayer() : nullptr;
    return tank && tank != bot && PlayerbotAI::IsTank(tank) &&
           tank->GetHealthPct() < sPlayerbotAIConfig.CriticalHealth &&
           bot->GetHealthPct() > sPlayerbotAIConfig.MediumHealth &&
           !tank->HasAura(ai::paladin::SPELL_HAND_OF_SACRIFICE) && !ai::paladin::HasAnyPaladinHandFromCaster(tank, bot);
}

Unit* HandOfFreedomOnPartyTrigger::GetTarget()
{
    bool const selfImpaired = botAI->IsMovementImpaired(bot);
    bool const hasSelfHand = selfImpaired && ai::paladin::HasAnyPaladinHandFromCaster(bot, bot);

    if (!bot->GetGroup())
    {
        if (selfImpaired && !hasSelfHand)
        {
            return bot;
        }

        return nullptr;
    }

    if (selfImpaired && !hasSelfHand)
    {
        return bot;
    }

    return Trigger::GetTarget();
}

bool HandOfFreedomOnPartyTrigger::IsActive()
{
    Unit* target = GetTarget();
    if (!target)
    {
        return false;
    }

    if (target != bot && bot->GetExactDist2dSq(target->GetPositionX(), target->GetPositionY()) > 30.0f * 30.0f)
    {
        return false;
    }

    if (!botAI->CanCastSpell("hand of freedom", target))
    {
        return false;
    }

    return !ai::paladin::HasAnyPaladinHandFromCaster(target, bot) && botAI->IsMovementImpaired(target);
}

bool HandOfSalvationOnPartyTrigger::IsActive()
{
    return bot->HasSpell(ai::paladin::SPELL_HAND_OF_SALVATION) &&
           !bot->GetSpellHistory()->HasCooldown(ai::paladin::SPELL_HAND_OF_SALVATION) &&
           CastHandOfSalvationOnPartyAction::FindTarget(botAI);
}

bool NotSensingUndeadTrigger::IsActive()
{
    return !botAI->HasAura("sense undead", bot);
}
