/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "HealthTriggers.h"
#include "AoeHealValues.h"
#include "Group.h"
#include "Playerbots.h"

bool MustHealFirst(PlayerbotAI* botAI, uint32 health)
{
    AiObjectContext* context = botAI->GetAiObjectContext();
    return PlayerbotAI::IsHeal(botAI->GetBot()) && AI_VALUE2(uint8, "health", "party member to heal") < health;
}

bool HealthInRangeTrigger::IsActive()
{
    // As a Spirit of Redemption a priest is dead already, and heals the others for some seconds.
    if (GetTarget() == bot && bot->HasSpiritOfRedemptionAura())
    {
        return false;
    }

    return ValueInRangeTrigger::IsActive() && !AI_VALUE2(bool, "dead", GetTargetName());
}

float HealthInRangeTrigger::GetValue()
{
    return AI_VALUE2(uint8, "health", GetTargetName());
}

bool PartyMemberDeadTrigger::IsActive()
{
    return GetTarget();
}

bool CombatPartyMemberDeadTrigger::IsActive()
{
    return GetTarget();
}

bool DeadTrigger::IsActive()
{
    return AI_VALUE2(bool, "dead", GetTargetName());
}

bool AoeHealTrigger::IsActive()
{
    return AI_VALUE2(uint8, "aoe heal", type) >= count;
}

bool HealerLowManaTrigger::IsActive()
{
    Unit* target = GetTarget();
    if (!target)
    {
        return false;
    }

    return target->GetPowerPct(POWER_MANA) < sPlayerbotAIConfig.LowMana;
}

bool MediumAoeHealTrigger::IsActive()
{
    constexpr uint8 MIN_HURT = 2;
    // Chain Heal reaches farther than Prayer of Healing and Tranquility.
    float const range = bot->getClass() == CLASS_SHAMAN ? 40.0f : 30.0f;
    bool const isOwnSubgroupOnly = bot->getClass() == CLASS_PRIEST;
    return AoeHealValue::CountHurt(botAI, sPlayerbotAIConfig.MediumHealth, range, isOwnSubgroupOnly) >= MIN_HURT;
}

bool AoeInGroupTrigger::IsActive()
{
    int32 member = botAI->GetNearGroupMemberCount();
    if (member < 5)
    {
        return false;
    }
    int threshold = member * 0.5;
    if (member <= 5)
    {
        threshold = 3;
    }
    else if (member <= 10)
    {
        threshold = std::min(threshold, 5);
    }
    else if (member <= 25)
    {
        threshold = std::min(threshold, 10);
    }
    else
    {
        threshold = std::min(threshold, 15);
    }

    return AI_VALUE2(uint8, "aoe heal", type) >= threshold;
}

bool LowHealthWithoutHealerTrigger::IsActive()
{
    constexpr float HEAL_RANGE = 40.0f;
    Group* group = bot->GetGroup();
    if (!group || (group->isRaidGroup() && !bot->InBattleground()) || !LowHealthTrigger::IsActive())
    {
        return false;
    }

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (member && member != bot && member->IsAlive() && PlayerbotAI::IsHeal(member) &&
            bot->IsWithinDistInMap(member, HEAL_RANGE))
        {
            return false;
        }
    }

    return true;
}
