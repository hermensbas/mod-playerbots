/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CureTriggers.h"
#include "Playerbots.h"
#include "WorldBuffAction.h"

bool NeedCureTrigger::MustHealFirst(uint32 health)
{
    return PlayerbotAI::IsHeal(bot) && AI_VALUE2(uint8, "health", "party member to heal") < health;
}

bool NeedCureTrigger::IsActive()
{
    if (MustHealFirst(sPlayerbotAIConfig.CriticalHealth))
        return false;

    Unit* target = GetTarget();
    return target && target->IsInWorld() && botAI->HasAuraToDispel(target, dispelType);
}

// It takes a turn. On a player only for what helps him now, such as a shield or haste, not for a buff of half an hour.
bool TargetAuraDispelTrigger::IsActive()
{
    if (MustHealFirst(sPlayerbotAIConfig.LowHealth))
        return false;

    constexpr int32 MAX_DURATION = 2 * MINUTE * IN_MILLISECONDS;
    Unit* target = GetTarget();
    return target && target->IsInWorld() &&
           botAI->HasAuraToDispel(target, dispelType, target->IsPlayer() ? MAX_DURATION : 0);
}

Value<Unit*>* PartyMemberNeedCureTrigger::GetTargetValue()
{
    return context->GetValue<Unit*>("party member to dispel", dispelType);
}

bool PartyMemberNeedCureTrigger::IsActive()
{
    if (MustHealFirst(sPlayerbotAIConfig.CriticalHealth))
        return false;

    Unit* target = GetTarget();
    return target && target->IsInWorld();
}

bool NeedWorldBuffTrigger::IsActive() { return !WorldBuffAction::NeedWorldBuffs(bot).empty(); }
