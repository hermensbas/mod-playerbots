/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "WarriorTriggers.h"
#include "Playerbots.h"
#include "WarriorActions.h"

namespace
{
constexpr uint32 SPELL_VIGILANCE = 50720;
constexpr uint32 SPELL_SHATTERING_THROW = 64382;
constexpr uint32 SPELL_DIVINE_SHIELD = 642;
constexpr uint32 SPELL_ICE_BLOCK = 45438;
}

/// Yes with enough health and less than 20 rage.
bool BloodrageBuffTrigger::IsActive()
{
    return AI_VALUE2(uint8, "health", "self target") >= sPlayerbotAIConfig.MediumHealth &&
           AI_VALUE2(uint8, "rage", "self target") < 20;
}

bool HeroicStrikeTrigger::IsActive()
{
    uint8 const rage = AI_VALUE2(uint8, "rage", "self target");
    if (AI_VALUE2(uint32, "spell id", "mortal strike") || AI_VALUE2(uint32, "spell id", "bloodthirst"))
    {
        return rage >= 60;
    }

    // At the end of a fight the rage is for Execute.
    bool const canExecuteSoon = AI_VALUE2(uint32, "spell id", "execute") &&
                                AI_VALUE2(uint8, "health", "current target") <= sPlayerbotAIConfig.CriticalHealth;
    return rage >= 15 && !canExecuteSoon;
}

bool VigilanceTrigger::IsActive()
{
    if (!bot->HasSpell(SPELL_VIGILANCE))
    {
        return false;
    }

    Group* group = bot->GetGroup();
    if (!group)
    {
        return false;
    }

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!botAI->IsSafe(member) || member == bot || !member->IsAlive())
        {
            continue;
        }

        // The action casts Vigilance on dps, but the trigger fails if any party member has
        // Vigilance from the bot (so the player can have a bot cast Vigilance on any group member).
        if (member->HasAura(SPELL_VIGILANCE, bot->GetGUID()))
        {
            return false;
        }
    }

    return true;
}

bool ShatteringThrowTrigger::IsActive()
{
    if (!bot->HasSpell(SPELL_SHATTERING_THROW) || bot->GetSpellHistory()->HasCooldown(SPELL_SHATTERING_THROW))
    {
        return false;
    }

    GuidVector enemies = AI_VALUE(GuidVector, "possible targets");

    for (ObjectGuid const& guid : enemies)
    {
        Unit* enemy = botAI->GetUnit(guid);
        if (!enemy || !enemy->IsAlive() || enemy->IsFriendlyTo(bot))
        {
            continue;
        }

        if (bot->IsWithinDistInMap(enemy, 25.0f) &&
            (enemy->HasAura(SPELL_DIVINE_SHIELD) || enemy->HasAura(SPELL_ICE_BLOCK) || HasHandOfProtection(enemy)))
        {
            return true;
        }
    }

    return false;
}

bool BattleShoutTrigger::IsActive()
{
    // From cmangos: a warrior has only one shout at a time.
    return HighestBuffTrigger::IsActive() && !botAI->HasAura("commanding shout", bot, false, true);
}

bool HeroicFuryTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return bot->HasRootAura() && (!target || !bot->IsWithinMeleeRange(target));
}
