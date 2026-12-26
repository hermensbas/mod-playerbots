/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "HunterActions.h"
#include "Event.h"
#include "GenericSpellActions.h"
#include "PlayerbotAI.h"
#include "Pet.h"
#include "Playerbots.h"
#include "RangeTriggers.h"

bool CastViperStingAction::isUseful()
{
    return CastAuraSpellAction::isUseful() && AI_VALUE2(uint8, "mana", "self target") < 50 &&
           AI_VALUE2(uint8, "mana", "current target") >= 30;
}

bool CastAspectOfTheHawkAction::isUseful()
{
    Unit* target = GetTarget();
    return target && !botAI->HasSpell("aspect of the dragonhawk");
}

bool CastArcaneShotAction::isUseful()
{
    Unit* target = GetTarget();
    // It shares its cooldown with Explosive Shot.
    if (!target || botAI->HasSpell("explosive shot"))
        return false;

    // Armor Penetration rating check - will not cast Arcane Shot above 435 ArP
    return bot->GetUInt32Value(uint16(PLAYER_FIELD_COMBAT_RATING_1) + uint16(CR_ARMOR_PENETRATION)) <= 435;
}

// Both fire traps as in cmangos: Immolation Trap is not for players, Explosive Trap only for three of them. The damage
// would free an enemy player from the Freezing Trap.
bool CastImmolationTrapAction::isUseful()
{
    Unit* target = GetTarget();
    return target && !target->IsPlayer() && !botAI->HasSpell("explosive trap");
}

bool CastExplosiveTrapAction::isUseful()
{
    Unit* target = GetTarget();
    return target && (!target->IsPlayer() || AI_VALUE(uint8, "my attacker count") >= 3) && CastSpellAction::isUseful();
}

Value<Unit*>* CastConcussiveShotOnEnemyAction::GetTargetValue() { return context->GetValue<Unit*>("current target"); }

bool CastConcussiveShotOnEnemyAction::isUseful()
{
    Unit* target = GetTarget();
    return target && !CannotFollow(target) && CastSnareSpellAction::isUseful();
}

// It slows all enemies around the bot, so it is for more than one of them (cmangos FrostTrapTrigger).
bool CastFrostTrapAction::isUseful()
{
    return CastSpellAction::isUseful() && AI_VALUE(uint8, "my attacker count") >= 2;
}

Value<Unit*>* CastFreezingTrap::GetTargetValue()
{
    return context->GetValue<Unit*>("cc target", "freezing trap");
}

bool FeedPetAction::Execute(Event /*event*/)
{
    if (Pet* pet = bot->GetPet(); pet && pet->getPetType() == HUNTER_PET &&
        pet->GetHappinessState() != HAPPY)
    {
        pet->SetPower(POWER_HAPPINESS, pet->GetMaxPower(Powers(POWER_HAPPINESS)));
    }

    return true;
}

bool CastAutoShotAction::isUseful()
{
    if (botAI->IsInVehicle() && !botAI->IsInVehicle(false, false, true))
        return false;

    if (AI_VALUE(Unit*, "current target") && bot->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL) &&
        bot->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL)->m_targets.GetUnitTargetGUID() ==
            AI_VALUE(Unit*, "current target")->GetGUID())
    {
        return false;
    }

    return AI_VALUE(uint32, "active spell") != AI_VALUE2(uint32, "spell id", getName());
}

bool CastDisengageAction::Execute(Event event)
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target)
        return false;

    // can cast spell check passed in isUseful()
    bot->SetOrientation(bot->GetAngle(target));
    return CastSpellAction::Execute(event);
}

bool CastDisengageAction::isUseful()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && bot->IsWithinMeleeRange(target) && !botAI->HasStrategy("trap weave", BOT_STATE_COMBAT);
}

Value<Unit*>* CastScareBeastCcAction::GetTargetValue()
{
    return context->GetValue<Unit*>("cc target", "scare beast");
}

bool CastScareBeastCcAction::Execute(Event /*event*/)
{
    return botAI->CastSpell("scare beast", GetTarget());
}

bool CastWingClipAction::isUseful()
{
    return CastSpellAction::isUseful() && !botAI->HasAura(spell, GetTarget());
}

std::vector<NextAction> CastWingClipAction::getPrerequisites()
{
    return {};
}

// Not without a pet to call, as a hunter below level 10.
bool CastCallPetAction::isUseful()
{
    PetStable const* stable = bot->GetPetStable();
    return stable && Pet::GetLoadPetInfo(*stable, 0, 0, false).first && CastBuffSpellAction::isUseful();
}

bool CastScatterShotAction::isUseful()
{
    Unit* target = GetTarget();
    if (!target || target->GetVictim() != bot || target->HasStunAura() || target->HasRootAura())
        return false;

    // Any damage ends it, also a bite of the own pet.
    Pet* pet = bot->GetPet();
    return (!pet || pet->GetVictim() != target) && CastSpellAction::isUseful();
}
