/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "RogueTriggers.h"
#include "DBCStores.h"
#include "EstimatedLifetimeValue.h"
#include "GenericTriggers.h"
#include "LockpickTargetValue.h"
#include "Playerbots.h"
#include "RogueActions.h"
#include "RogueComboActions.h"
#include "ServerFacade.h"

namespace
{
constexpr uint32 SPELL_STEALTH = 1784;
constexpr uint32 SPELL_SPRINT_RANK_1 = 2983;
constexpr uint32 SPELL_HUNGER_FOR_BLOOD = 51662;
constexpr uint32 SPELL_HUNGER_FOR_BLOOD_AURA = 63848;
constexpr uint8 AMBUSH_ENERGY = 60;
constexpr float PREMEDITATION_RANGE = 15.0f;
}

// bool AdrenalineRushTrigger::isPossible()
// {
//     return !botAI->HasAura("stealth", bot);
// }

// In the last seconds of an enemy the combo points are for the finishing strike.
bool SliceAndDiceTrigger::IsActive()
{
    // It lasts 9 seconds, and 3 more for each further combo point. When the enemy dies before that, the points are for
    // Eviscerate.
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && BuffTrigger::IsActive() &&
           LivesLongEnough(botAI, target, 6.0f + 3.0f * AI_VALUE2(uint8, "combo", "current target"));
}

bool ShadowDanceTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && BoostTrigger::IsActive() && !botAI->HasAura("stealth", bot) && bot->IsWithinMeleeRange(target) &&
           AI_VALUE2(uint8, "energy", "self target") >= AMBUSH_ENERGY;
}

bool PremeditationTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && SpellCanBeCastTrigger::IsActive() && bot->IsWithinDist(target, PREMEDITATION_RANGE) &&
           AI_VALUE2(uint8, "combo", "current target") <= 3;
}

bool PreparationTrigger::IsActive()
{
    if (AI_VALUE2(uint8, "health", "self target") >= sPlayerbotAIConfig.LowHealth || botAI->HasAura("evasion", bot))
    {
        return false;
    }

    uint32 const preparation = AI_VALUE2(uint32, "spell id", "preparation");
    uint32 const evasion = AI_VALUE2(uint32, "spell id", "evasion");
    SpellHistory const* history = bot->GetSpellHistory();
    return preparation && bot->HasSpell(preparation) && !history->HasCooldown(preparation) && evasion &&
           history->HasCooldown(evasion);
}

bool StunPlayerTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && target->IsPlayer() && AI_VALUE2(uint8, "combo", "current target") >= _comboPoints &&
           !target->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING) &&
           SpellCanBeCastTrigger::IsActive();
}

bool UnstealthTrigger::IsActive()
{
    // In a battleground a hidden rogue walks on to its goal (cmangos).
    if (bot->InBattleground() || !botAI->HasAura("stealth", bot))
    {
        return false;
    }

    if (!AI_VALUE2(bool, "moving", "self target"))
    {
        return false;
    }

    if (!AI_VALUE(uint8, "attacker count"))
    {
        return true;
    }

    return botAI->GetMaster() &&
           ServerFacade::instance().IsDistanceGreaterThan(AI_VALUE2(float, "distance", "group leader"), 10.0f) &&
           AI_VALUE2(bool, "moving", "group leader");
}

bool StealthTrigger::IsActive()
{
    if (bot->HasAura(SPELL_STEALTH) || bot->IsInCombat() || bot->GetSpellHistory()->HasCooldown(SPELL_STEALTH))
    {
        return false;
    }

    float distance = 30.f;

    Unit* target = AI_VALUE(Unit*, "enemy player target");
    if (target && !target->IsInWorld())
    {
        return false;
    }
    if (!target)
    {
        target = AI_VALUE(Unit*, "grind target");
    }

    if (!target)
    {
        target = AI_VALUE(Unit*, "dps target");
    }

    if (!target)
    {
        return false;
    }

    if (target && target->GetVictim())
    {
        distance -= 10;
    }

    if (target->isMoving() && target->GetVictim())
    {
        distance -= 10;
    }

    if (bot->InBattleground())
    {
        distance += 15;
    }

    if (bot->InArena())
    {
        distance += 15;
    }

    return target && ServerFacade::instance().GetDistance2d(bot, target) < distance;
}

bool SapTrigger::IsPossible()
{
    return bot->GetLevel() > 10 && botAI->HasSpell("sap") && !bot->IsInCombat();
}

bool SprintTrigger::IsPossible()
{
    return bot->HasSpell(SPELL_SPRINT_RANK_1);
}

bool SprintTrigger::IsActive()
{
    if (bot->GetSpellHistory()->HasCooldown(SPELL_SPRINT_RANK_1))
    {
        return false;
    }

    float distance = botAI->GetMaster() ? 45.0f : 35.0f;
    if (botAI->HasAura("stealth", bot))
    {
        distance -= 10;
    }

    bool targeted = false;

    Unit* dps = AI_VALUE(Unit*, "dps target");
    Unit* enemyPlayer = AI_VALUE(Unit*, "enemy player target");

    if (enemyPlayer && !enemyPlayer->IsInWorld())
    {
        return false;
    }
    if (dps)
    {
        targeted = (dps == AI_VALUE(Unit*, "current target"));
    }

    if (enemyPlayer && !targeted)
    {
        targeted = (enemyPlayer == AI_VALUE(Unit*, "current target"));
    }

    if (!targeted)
    {
        return false;
    }

    if ((dps && dps->IsInCombat()) || enemyPlayer)
    {
        distance -= 10;
    }

    return AI_VALUE2(bool, "moving", "self target") &&
           (AI_VALUE2(bool, "moving", "dps target") || AI_VALUE2(bool, "moving", "enemy player target")) && targeted &&
           (ServerFacade::instance().IsDistanceGreaterThan(AI_VALUE2(float, "distance", "dps target"), distance) ||
            ServerFacade::instance().IsDistanceGreaterThan(AI_VALUE2(float, "distance", "enemy player target"),
                                                           distance));
}

bool ExposeArmorTrigger::IsActive()
{
    // For the others of a group. Alone the points do more damage in another way.
    if (!bot->GetGroup() || bot->InBattleground())
    {
        return false;
    }

    Unit* target = AI_VALUE(Unit*, "current target");
    return DebuffTrigger::IsActive() && !botAI->HasAura("sunder armor", target, false, false, -1, true) &&
           AI_VALUE2(uint8, "combo", "current target") <= 3;
}

bool MainHandWeaponNoEnchantTrigger::IsActive()
{
    Item* const itemForSpell = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
    if (!itemForSpell || itemForSpell->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT))
    {
        return false;
    }
    return true;
}

bool OffHandWeaponNoEnchantTrigger::IsActive()
{
    Item* const itemForSpell = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
    if (!itemForSpell)
    {
        return false;
    }

    uint32 const enchantId = itemForSpell->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT);
    if (!enchantId)
    {
        return true;
    }

    // Another poison when the bot enters or leaves a battleground.
    bool const isCrippling = enchantId == UseBestOffHandPoisonAction::GetCripplingEnchant();
    return !bot->IsInCombat() && isCrippling != UseBestOffHandPoisonAction::WantsCrippling(botAI) &&
           (!isCrippling || botAI->FindInstantPoison() || botAI->FindDeadlyPoison());
}

bool RuptureForHungerTrigger::IsActive()
{
    if (!bot->HasSpell(SPELL_HUNGER_FOR_BLOOD))
    {
        return false;
    }

    Aura* hfb = bot->GetAura(SPELL_HUNGER_FOR_BLOOD_AURA, bot->GetGUID());
    if (hfb && hfb->GetDuration() > HFB_REFRESH_EARLY_MS)
    {
        return false;
    }

    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target || !target->IsAlive())
    {
        return false;
    }

    if (target->HasAuraState(AURA_STATE_BLEEDING))
    {
        return false;
    }

    uint32 cp = bot->GetComboPoints();
    return cp >= 1 && cp <= 3;
}

bool DismantleTrigger::IsActive()
{
    Unit* target = GetTarget();
    if (!target || target->GetVictim() != bot)
    {
        return false;
    }

    if (Player* enemy = target->ToPlayer())
    {
        return !PlayerbotAI::IsRanged(enemy) && BuffTrigger::IsActive();
    }

    return target->GetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID) &&
           AI_VALUE2(uint8, "health", "self target") < sPlayerbotAIConfig.MediumHealth && DebuffTrigger::IsActive();
}

bool DeadlyThrowTrigger::IsActive()
{
    Unit* target = GetTarget();
    return target && target->isMoving() && !bot->IsWithinMeleeRange(target) &&
           (target->IsPlayer() || target->HasUnitState(UNIT_STATE_FLEEING)) && !botAI->IsMovementImpaired(target) &&
           AI_VALUE2(uint8, "combo", "current target") && SpellCanBeCastTrigger::IsActive();
}

bool ShivTrigger::IsActive()
{
    constexpr int32 REFRESH_TIME = 3 * IN_MILLISECONDS;

    Unit* target = GetTarget();
    if (!target || !bot->IsWithinMeleeRange(target))
    {
        return false;
    }

    Item const* offHand = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
    SpellItemEnchantmentEntry const* enchantment =
        offHand ? sSpellItemEnchantmentStore.LookupEntry(offHand->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT)) : nullptr;
    if (!enchantment || enchantment->type[0] != ITEM_ENCHANTMENT_TYPE_COMBAT_SPELL)
    {
        return false;
    }

    SpellInfo const* poison = sSpellMgr->GetSpellInfo(enchantment->spellid[0]);
    if (!poison)
    {
        return false;
    }

    if (poison->HasEffect(SPELL_EFFECT_DISPEL))
    {
        return botAI->HasAuraToDispel(target, DISPEL_ENRAGE) && SpellCanBeCastTrigger::IsActive();
    }

    // Instant Poison: nothing to keep up. On an immune enemy the poison never stays.
    if (poison->GetMaxDuration() <= 0 || target->IsImmunedToSpell(poison))
    {
        return false;
    }

    Aura const* aura = target->GetAura(poison->Id, bot->GetGUID());
    return (aura ? aura->GetDuration() < REFRESH_TIME : target->IsPlayer()) && SpellCanBeCastTrigger::IsActive();
}

bool GougeOnAttackerTrigger::IsActive()
{
    return bot->GetHealthPct() < sPlayerbotAIConfig.MediumHealth && AI_VALUE(uint8, "my attacker count") > 1 &&
           CastGougeOnAttackerAction::FindTarget(botAI);
}

bool LockpickTargetTrigger::IsActive()
{
    return !AI_VALUE(LockpickTarget, "lockpick target").object.IsEmpty();
}
