/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "HunterTriggers.h"
#include "AttackAction.h"
#include "BattlegroundEY.h"
#include "BattlegroundWS.h"
#include "GenericSpellActions.h"
#include "GenericTriggers.h"
#include "HunterActions.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "PvpTriggers.h"
#include "SharedDefines.h"
#include "SpellAuraEffects.h"
#include "TargetValue.h"

bool KillCommandTrigger::IsActive()
{
    return !botAI->HasAura("kill command", GetTarget());
}

bool BlackArrowTrigger::IsActive()
{
    if (botAI->HasStrategy("trap weave", BOT_STATE_COMBAT))
    {
        return false;
    }

    return DebuffTrigger::IsActive();
}

bool StealthedNearbyTrigger::IsActive()
{
    return botAI->HasSpell("flare") && AI_VALUE(Unit*, "nearest stealthed unit");
}

bool MastersCallTrigger::IsActive()
{
    Pet* pet = bot->GetPet();
    return pet && pet->IsAlive() && AI_VALUE2(uint32, "spell id", spell) && CastMastersCallAction::FindTarget(botAI);
}

bool SwitchToMeleeTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    bool const isShooting =
        !bot->HasUnitState(UNIT_STATE_MELEE_ATTACKING) || bot->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL);
    return target && bot->GetVictim() == target && isShooting && bot->IsWithinMeleeRange(target) &&
           !AttackAction::HurtsToHit(bot, target);
}

bool SwitchToRangedTrigger::IsActive()
{
    // Not at the edge of the melee range, or the bot would change all the time.
    constexpr float MIN_DISTANCE = 8.0f;
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && bot->GetVictim() == target && bot->HasUnitState(UNIT_STATE_MELEE_ATTACKING) &&
           bot->GetDistance(target) > MIN_DISTANCE;
}

bool CheetahWithFlagTrigger::IsWanted(Player* bot)
{
    return PlayerHasFlag::IsCapturingFlag(bot) && bot->getAttackers().empty();
}

bool CheetahWithFlagTrigger::IsActive()
{
    return IsWanted(bot) && !botAI->HasAura("aspect of the cheetah", bot);
}

bool CheetahWithoutFlagTrigger::IsActive()
{
    return bot->InBattleground() && !CheetahWithFlagTrigger::IsWanted(bot) &&
           botAI->HasAura("aspect of the cheetah", bot);
}

bool NoPetToCallTrigger::IsActive()
{
    // Nearly dead, and it dies before the bot is done.
    constexpr float MIN_HEALTH = 40.0f;
    if (bot->GetPet() || !bot->GetMinionGUID().IsEmpty() || bot->IsMounted() || bot->InBattleground() ||
        bot->GetMap()->Instanceable())
    {
        return false;
    }

    PetStable const* stable = bot->GetPetStable();
    if (stable && (stable->CurrentPet || stable->GetUnslottedHunterPet()))
    {
        return false;
    }

    Unit* target = AI_VALUE(Unit*, "current target");
    Creature const* beast = target ? target->ToCreature() : nullptr;
    return beast && beast->IsAlive() && !beast->GetOwnerGUID() && beast->GetHealthPct() > MIN_HEALTH &&
           beast->GetLevel() <= bot->GetLevel() && beast->GetCreatureTemplate()->IsTameable(bot->CanTameExoticPets()) &&
           botAI->CanCastSpell("tame beast", target);
}

bool FeignDeathOverTrigger::IsActive()
{
    constexpr int32 MIN_TIME = 2 * IN_MILLISECONDS;
    Unit::AuraEffectList const& effects = bot->GetAuraEffectsByType(SPELL_AURA_FEIGN_DEATH);
    if (effects.empty())
    {
        return false;
    }

    Aura const* aura = effects.front()->GetBase();
    return aura->GetMaxDuration() - aura->GetDuration() >= MIN_TIME;
}

bool HunterAspectOfTheDragonhawkTrigger::IsActive()
{
    Unit* target = GetTarget();
    if (!target || CheetahWithFlagTrigger::IsWanted(bot))
    {
        return false;
    }

    if (!SpellTrigger::IsActive())
    {
        return false;
    }

    if (botAI->HasAura("aspect of the hawk", target) || botAI->HasAura("aspect of the dragonhawk", target))
    {
        return false;
    }

    if (botAI->HasAura("aspect of the viper", target))
    {
        return AI_VALUE2(uint8, "mana", "self target") >= 60;
    }

    return true;
}

bool HunterNoStingsActiveTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return DebuffTrigger::IsActive() && target && !botAI->HasAura("serpent sting", target, false, true) &&
           !botAI->HasAura("scorpid sting", target, false, true) && !botAI->HasAura("viper sting", target, false, true);
}

/// Yes when it is dead, and its player did not send it away.
bool HuntersPetDeadTrigger::IsActive()
{
    // After "pet dismiss" it is only away.
    return AI_VALUE(bool, "pet dead") && !AI_VALUE2(bool, "mounted", "self target") && !AI_VALUE(bool, "pet dismissed");
}

/// Yes below 40% of its health.
bool HuntersPetLowHealthTrigger::IsActive()
{
    Unit* pet = AI_VALUE(Unit*, "pet target");
    return pet && AI_VALUE2(uint8, "health", "pet target") < 40 && !AI_VALUE2(bool, "dead", "pet target") &&
           !AI_VALUE2(bool, "mounted", "self target");
}

/// Yes below the value MediumHealth.
bool HuntersPetMediumHealthTrigger::IsActive()
{
    Unit* pet = AI_VALUE(Unit*, "pet target");
    return pet && AI_VALUE2(uint8, "health", "pet target") < sPlayerbotAIConfig.MediumHealth &&
           !AI_VALUE2(bool, "dead", "pet target") && !AI_VALUE2(bool, "mounted", "self target");
}

/// Yes when it is not happy.
bool HunterPetNotHappy::IsActive()
{
    return !AI_VALUE(bool, "pet happy") && !AI_VALUE2(bool, "mounted", "self target");
}

bool HunterAspectOfTheViperTrigger::IsActive()
{
    if (botAI->HasStrategy("rnature", BotState::BOT_STATE_COMBAT) ||
        botAI->HasStrategy("rnature", BotState::BOT_STATE_NON_COMBAT) ||
        botAI->HasStrategy("bspeed", BotState::BOT_STATE_COMBAT) ||
        botAI->HasStrategy("bspeed", BotState::BOT_STATE_NON_COMBAT))
    {
        return false;
    }

    return BuffTrigger::IsActive() && AI_VALUE2(uint8, "mana", "self target") < (sPlayerbotAIConfig.LowMana / 2);
}

bool HunterAspectOfThePackTrigger::IsActive()
{
    return BuffTrigger::IsActive() && !botAI->HasAura("aspect of the cheetah", GetTarget());
};

bool HunterLowAmmoTrigger::IsActive()
{
    uint32 ammoCount = AI_VALUE2(uint32, "item count", "ammo");
    return bot->GetGroup() && ammoCount > 0 && ammoCount < 100;
}

// Valid targets for "Improved Tracking".
// Optional/Utility targets (uncomment for SelfBot).
bool NoTrackTrigger::IsActive()
{
    std::vector<std::string> track_list = {
        "track beasts", "track demons",    "track dragonkin", "track elementals",
        "track giants", "track humanoids", "track undead",
        // "track hidden",
        // "find herbs",
        // "find minerals",
        // "find fish",
        // "find treasure",
    };

    for (auto& track : track_list)
    {
        if (botAI->HasAura(track, bot))
        {
            return false;
        }
    }

    return true;
}

bool SerpentStingOnAttackerTrigger::IsActive()
{
    if (!DebuffOnAttackerTrigger::IsActive())
    {
        return false;
    }

    Unit* target = GetTarget();
    if (!target)
    {
        return false;
    }

    return !botAI->HasAura("scorpid sting", target, false, true) && !botAI->HasAura("viper sting", target, false, true);
}

const std::set<uint32> VolleyChannelCheckTrigger::VOLLEY_SPELL_IDS = {
    1510,   // Volley Rank 1
    14294,  // Volley Rank 2
    14295,  // Volley Rank 3
    27022,  // Volley Rank 4
    58431,  // Volley Rank 5
    58434   // Volley Rank 6
};

bool VolleyChannelCheckTrigger::IsActive()
{
    if (Spell* spell = bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        spell && VOLLEY_SPELL_IDS.count(spell->m_spellInfo->Id))
    {
        return !HasEnoughAoeTargets(botAI, bot->GetPosition(), sPlayerbotAIConfig.SightDistance, minEnemies);
    }

    return false;
}

bool HuntersMarkTrigger::IsActive()
{
    // In a battleground the target changes all the time. There it is for the one with the flag, and for those who hide.
    Unit* target = GetTarget();
    if (target && target->IsPlayer() && bot->InBattleground() && target->getClass() != CLASS_ROGUE &&
        target->getClass() != CLASS_DRUID && !target->HasAura(BG_WS_SPELL_WARSONG_FLAG) &&
        !target->HasAura(BG_WS_SPELL_SILVERWING_FLAG) && !target->HasAura(BG_EY_NETHERSTORM_FLAG_SPELL))
    {
        return false;
    }

    return BuffTrigger::IsActive();
}
