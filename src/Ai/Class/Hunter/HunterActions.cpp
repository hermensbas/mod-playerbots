/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "HunterActions.h"
#include "Event.h"
#include "GenericSpellActions.h"
#include "JumpArc.h"
#include "PlayerbotAI.h"
#include "Pet.h"
#include "PlayerbotFactory.h"
#include "Playerbots.h"
#include "RandomPlayerbotMgr.h"
#include "RangeTriggers.h"

namespace
{
// On flat ground Disengage goes 15 yards.
constexpr float DISENGAGE_MIN_WAY = 10.0f;
}  // namespace

// cmangos HunterEquipAmmoAction
bool EquipAmmoAction::Execute(Event /*event*/)
{
    ItemTemplate const* best = nullptr;
    for (Item const* item : parseItems("ammo", ITERATE_ITEMS_IN_BAGS))
    {
        ItemTemplate const* proto = item->GetTemplate();
        if (bot->CanUseAmmo(proto->ItemId) == EQUIP_ERR_OK && (!best || proto->ItemLevel > best->ItemLevel))
            best = proto;
    }

    if (best)
        bot->SetAmmo(best->ItemId);
    else if (botAI->HasCheat(BotCheatMask::item))
        // The bot of a player keeps what is in its bags.
        PlayerbotFactory(bot, bot->GetLevel()).InitAmmo(/*destroysOld*/ sRandomPlayerbotMgr.IsRandomBot(bot));

    return botAI->HasUsableAmmo();
}

bool CastViperStingAction::isUseful()
{
    return CastAuraSpellAction::isUseful() && AI_VALUE2(uint8, "mana", "self target") < 50 &&
           AI_VALUE2(uint8, "mana", "current target") >= 30;
}

bool CastFlareAction::Execute(Event /*event*/)
{
    Unit* target = GetTarget();
    if (!target)
        return false;

    bool const isCast = botAI->CastSpell(AI_VALUE2(uint32, "spell id", spell), target->GetPositionX(),
                                         target->GetPositionY(), target->GetPositionZ());
    LOG_DEBUG("playerbots", "[ClassSpell] {} (level {}) casts flare at {}: {}", bot->GetName(), bot->GetLevel(),
              target->GetName(), isCast);
    return isCast;
}

bool SwitchToMeleeAction::Execute(Event /*event*/)
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target)
        return false;

    // The server does not shoot at an enemy next to the bot. But the auto shot goes on, so the bot stood there with its
    // bow up while it hit with its other weapon.
    bot->Attack(target, true);
    bot->InterruptSpell(CURRENT_AUTOREPEAT_SPELL);
    bot->SetSheath(SHEATH_STATE_MELEE);
    return true;
}

bool SwitchToRangedAction::Execute(Event /*event*/)
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && bot->Attack(target, false);
}

bool EndFeignDeathAction::Execute(Event /*event*/)
{
    bot->RemoveAurasByType(SPELL_AURA_FEIGN_DEATH);
    return true;
}

bool RemoveAspectOfTheCheetahAction::Execute(Event /*event*/)
{
    botAI->RemoveAura("aspect of the cheetah");
    return true;
}

// Not the attackers of the whole group as in cmangos: only a hit on the hunter dazes it, and with the flag it must run.
bool CastAspectOfTheCheetahAction::isUseful()
{
    return CastBuffSpellAction::isUseful() && bot->getAttackers().empty();
}

// From cmangos: a hit dazes each member of the group.
bool CastAspectOfThePackAction::isUseful()
{
    return CastBuffSpellAction::isUseful() && !AI_VALUE(uint8, "attacker count");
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

bool CastFreezingTrap::Execute(Event event)
{
    // An enemy that runs would leave the place. Both share their cooldown.
    Unit* target = GetTarget();
    uint32 const arrow = AI_VALUE2(uint32, "spell id", "freezing arrow");
    if (target && arrow && !target->isMoving() &&
        botAI->CanCastSpell(arrow, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ()) &&
        botAI->CastSpell(arrow, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ()))
    {
        LOG_DEBUG("playerbots", "[ClassSpell] {} (level {}) shoots a freezing arrow at {}", bot->GetName(),
                  bot->GetLevel(), target->GetName());
        return true;
    }

    return CastDebuffSpellAction::Execute(event);
}

Unit* CastMastersCallAction::FindTarget(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    AiObjectContext* context = botAI->GetAiObjectContext();
    constexpr float RANGE = 25.0f;
    Unit* target = botAI->IsMovementImpaired(bot) ? bot : AI_VALUE(Unit*, "party member snared target");
    if (!target || !bot->IsWithinDistInMap(target, RANGE) || botAI->HasAura("hand of freedom", target))
        return nullptr;

    return target;
}

bool CastMastersCallAction::Execute(Event /*event*/)
{
    Unit* target = GetTarget();
    if (!target || !botAI->CastSpell(spell, target))
        return false;

    LOG_DEBUG("playerbots", "[ClassSpell] {} (level {}) casts master's call on {}", bot->GetName(), bot->GetLevel(),
              target->GetName());
    return true;
}

bool CastSnakeTrapAction::isUseful()
{
    Unit* enemy = AI_VALUE(Unit*, "current target");
    if (!enemy || (!enemy->IsPlayer() && AI_VALUE(uint8, "my attacker count") < 2) || !CastSpellAction::isUseful())
        return false;

    // A bite would wake up an enemy that somebody put to sleep.
    constexpr float SNAKE_RANGE = 15.0f;
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "possible targets"))
    {
        Unit* unit = botAI->GetUnit(guid);
        if (unit && bot->IsWithinDistInMap(unit, SNAKE_RANGE) && unit->HasBreakableByDamageCrowdControlAura())
            return false;
    }

    return true;
}

bool CastSnakeTrapAction::Execute(Event event)
{
    if (!CastSpellAction::Execute(event))
        return false;

    LOG_DEBUG("playerbots", "[ClassSpell] {} (level {}) puts down a snake trap", bot->GetName(), bot->GetLevel());
    return true;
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

bool CastAutoShotAction::Execute(Event event)
{
    if (bot->GetSheath() != SHEATH_STATE_RANGED)
        bot->SetSheath(SHEATH_STATE_RANGED);

    return CastSpellAction::Execute(event);
}

bool CastAutoShotAction::isUseful()
{
    if (botAI->IsInVehicle() && !botAI->IsInVehicle(false, false, true))
        return false;

    if (AI_VALUE(Unit*, "current target") && bot->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL) &&
        bot->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL)->m_targets.GetUnitTargetGUID() ==
            AI_VALUE(Unit*, "current target")->GetGUID())
    {
        return HasToComeCloser();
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
    if (!target || !bot->IsWithinMeleeRange(target) || botAI->HasStrategy("trap weave", BOT_STATE_COMBAT))
        return false;

    uint32 const spellId = AI_VALUE2(uint32, "spell id", "disengage");
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo || bot->GetSpellHistory()->HasCooldown(spellId))
        return false;

    // The core knows nothing of the deck of a ship.
    if (bot->GetTransport())
        return true;

    // As a player does, look back first: not over a cliff, and not against a wall. The speeds are those of the core
    // (Spell::EffectLeapBack).
    SpellEffectInfo const& effect = spellInfo->Effects[EFFECT_0];
    JumpArc const arc = JumpArc::Knockback(bot, target->GetAngle(bot), effect.MiscValue / 10.0f,
                                           effect.CalcValue(bot) / 10.0f);
    return !arc.IsEmpty() && arc.IsHarmless() && bot->GetExactDist2d(&arc.GetLanding()) >= DISENGAGE_MIN_WAY;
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
