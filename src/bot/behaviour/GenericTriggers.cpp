/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GenericTriggers.h"
#include "Corpse.h"
#include "CreatureAI.h"
#include "EstimatedLifetimeValue.h"
#include "Formulas.h"
#include "GenericBuffUtils.h"
#include "ItemVisitors.h"
#include "LastSpellCastValue.h"
#include "MoveSpline.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "MovementActions.h"
#include "Playerbots.h"
#include "PlayerMovementMgr.h"
#include "UseItemAction.h"
#include "PositionValue.h"
#include "PullStrategy.h"
#include "SharedDefines.h"
#include "SpellAuraEffects.h"
#include "SpellTargetsActions.h"
#include "TargetValue.h"
#include "TemporarySummon.h"
#include "ThreatManager.h"
#include "Timer.h"
#include "WaitForAttackStrategy.h"
#include <string>

namespace
{
// A target that the bot does not reach is dropped after this time in seconds, and left alone for some time.
constexpr uint32 UNREACHED_TARGET_TIME = MINUTE;
constexpr uint32 UNREACHED_TARGET_WAIT = 5 * MINUTE * IN_MILLISECONDS;

/// The strength of an enemy against a bot of botLevel, from cmangos OutNumberedTrigger: 100 for an enemy at full
/// health that is at most 3 levels higher, and 100 more for each level above that.
uint32 GetFoePower(Creature* creature, int32 botLevel)
{
    int32 const levelDiff = int32(creature->GetLevel()) - botLevel;
    uint32 const weight = levelDiff > 3 ? 100 + (levelDiff - 3) * 100 : 100;
    return uint32(weight * creature->GetHealthPct() / 100.0f);
}
}  // namespace

// cmangos PanicTrigger::IsActive.
bool PanicTrigger::IsActive()
{
    // The scripts of the raids tell where to go.
    if (bot->IsInWorld() && bot->GetMap()->IsRaid())
    {
        return false;
    }

    if (AI_VALUE2(uint8, "health", "self target") >= sPlayerbotAIConfig.CriticalHealth)
    {
        return false;
    }

    if (AI_VALUE2(bool, "has mana", "self target") &&
        AI_VALUE2(uint8, "mana", "self target") >= sPlayerbotAIConfig.LowMana)
    {
        return false;
    }

    // Not against players, as in cmangos.
    if (bot->InBattleground() || bot->duel || AI_VALUE(Unit*, "enemy player target"))
    {
        return false;
    }

    // Unlike cmangos, the bot finishes a fight that is almost won: against enemies that have less health left together
    // than the bot has.
    uint32 foePower = 0;
    for (ObjectGuid const guid : AI_VALUE(GuidVector, "attackers"))
    {
        if (Creature* creature = botAI->GetCreature(guid))
        {
            foePower += GetFoePower(creature, bot->GetLevel());
        }
    }

    return foePower > uint32(bot->GetHealthPct());
}

// cmangos OutNumberedTrigger::IsActive.
bool OutnumberedTrigger::IsActive()
{
    if (!bot->IsInWorld() || bot->GetMovementMgr().IsBeingTeleported() || bot->GetMap()->IsDungeon())
    {
        return false;
    }

    if (Group* group = bot->GetGroup(); group && (group->isRaidGroup() || botAI->HasGameClientMaster()))
    {
        return false;
    }

    int32 const botLevel = bot->GetLevel();
    uint32 friendPower = 100 + uint32(bot->GetHealthPct());
    uint32 foePower = 0;
    uint32 grayCount = 0;
    for (ObjectGuid const guid : AI_VALUE(GuidVector, "attackers"))
    {
        Creature* creature = botAI->GetCreature(guid);
        if (!creature || !creature->IsHostileTo(bot))
        {
            continue;
        }

        if (creature->GetLevel() <= Acore::XP::GetGrayLevel(botLevel))
        {
            ++grayCount;
            continue;
        }

        foePower += GetFoePower(creature, botLevel);
    }

    if (grayCount > 10)
    {
        foePower += 50 * grayCount;
    }

    // More players only add to friendPower, so the search for them can wait until it matters.
    if (foePower <= 2 * friendPower)
    {
        return false;
    }

    for (ObjectGuid const guid : AI_VALUE(GuidVector, "nearest friendly players"))
    {
        Unit* player = botAI->GetUnit(guid);
        if (!player || player == bot || bot->GetExactDist2d(player) >= 10.0f)
        {
            continue;
        }

        int32 const levelDiff = int32(player->GetLevel()) - botLevel;
        if (levelDiff > -10)
        {
            friendPower += uint32(std::max(200 + 20 * levelDiff, levelDiff * 200) * player->GetHealthPct() / 100.0f);
        }
    }

    return foePower > 2 * friendPower;
}

bool LowManaTrigger::IsActive()
{
    return AI_VALUE2(bool, "has mana", "self target") &&
           AI_VALUE2(uint8, "mana", "self target") < sPlayerbotAIConfig.LowMana;
}

bool MediumManaTrigger::IsActive()
{
    return AI_VALUE2(bool, "has mana", "self target") &&
           AI_VALUE2(uint8, "mana", "self target") < sPlayerbotAIConfig.MediumMana;
}

bool LowEnergyTrigger::IsActive()
{
    return AI_VALUE2(uint8, "energy", "self target") < threshold;
}

bool NoPetTrigger::IsActive()
{
    return bot->GetMinionGUID().IsEmpty() && !AI_VALUE(Unit*, "pet target") && !bot->GetGuardianPet() &&
           !bot->GetFirstControlled() && !AI_VALUE2(bool, "mounted", "self target") && !AI_VALUE(bool, "pet dismissed");
}

// Covers controllable guardians as well as real pets, unlike the "pet target" value.
bool HasPetTrigger::IsActive()
{
    return bot->GetGuardianPet() && !AI_VALUE2(bool, "mounted", "self target");
}

bool PetAttackTrigger::IsActive()
{
    Guardian* pet = bot->GetGuardianPet();
    if (!pet)
    {
        return false;
    }

    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target)
    {
        return false;
    }

    if (pet->GetVictim() == target && pet->GetCharmInfo()->IsCommandAttack())
    {
        return false;
    }

    if (bot->GetMap()->IsDungeon() && bot->GetGroup() && !target->IsInCombat())
    {
        return false;
    }

    return true;
}

bool HighManaTrigger::IsActive()
{
    return AI_VALUE2(bool, "has mana", "self target") &&
           AI_VALUE2(uint8, "mana", "self target") < sPlayerbotAIConfig.HighMana;
}

bool EnoughManaTrigger::IsActive()
{
    return AI_VALUE2(bool, "has mana", "self target") &&
           AI_VALUE2(uint8, "mana", "self target") > sPlayerbotAIConfig.HighMana;
}

bool RageAvailable::IsActive()
{
    return AI_VALUE2(uint8, "rage", "self target") >= amount;
}

bool EnergyAvailable::IsActive()
{
    return AI_VALUE2(uint8, "energy", "self target") >= amount;
}

bool ComboPointsAvailableTrigger::IsActive()
{
    return AI_VALUE2(uint8, "combo", "current target") >= amount;
}

bool ComboPointsNotFullTrigger::IsActive()
{
    return AI_VALUE2(uint8, "combo", "current target") < amount;
}

bool TargetWithComboPointsLowerHealTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target || !target->IsAlive() || !target->IsInWorld())
    {
        return false;
    }

    return ComboPointsAvailableTrigger::IsActive() &&
           (target->GetHealth() / AI_VALUE(float, "estimated group dps")) <= lifeTime;
}

bool LoseAggroTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (target && target->IsPlayer())
    {
        return false;  // players have no threat: taunts only waste the cooldown
    }
    return !AI_VALUE2(bool, "has aggro", "current target");
}

bool HasAggroTrigger::IsActive()
{
    return AI_VALUE2(bool, "has aggro", "current target");
}

bool BuffTrigger::IsActive()
{
    Unit* target = GetTarget();
    if (!target)
    {
        return false;
    }

    Aura* aura = botAI->GetAura(spell, target, checkIsOwner, checkDuration);
    return ai::buff::BuffBelowRefreshTarget(botAI, aura, beforeDuration);
}

bool HighestBuffTrigger::IsActive()
{
    if (!BuffTrigger::IsActive())
    {
        return false;
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(AI_VALUE2(uint32, "spell id", spell));
    return spellInfo && !ai::buff::IsOutranked(bot, bot, spellInfo);
}

Value<Unit*>* BuffOnPartyTrigger::GetTargetValue()
{
    return context->GetValue<Unit*>("party member without aura", ai::buff::MakeAuraQualifierForBuff(spell));
}

bool BuffOnPartyTrigger::IsActive()
{
    Unit* target = GetTarget();
    if (ai::buff::ShouldDeferPartyBuffEvaluationForRecentLogin(bot, target, spell))
    {
        return false;
    }

    return BuffTrigger::IsActive();
}

bool ProtectPartyMemberTrigger::IsActive()
{
    return AI_VALUE(Unit*, "party member to protect");
}

bool DebuffOnAttackerTrigger::IsActive()
{
    // These spells take much mana, and they came before the light heals.
    if (PlayerbotAI::IsHeal(bot) && !context->GetTrigger("healer should attack")->IsActive())
    {
        return false;
    }

    // The core refuses these spells in Tree of Life.
    if (bot->GetShapeshiftForm() == FORM_TREE)
    {
        return false;
    }

    return DebuffTrigger::IsActive();
}

Value<Unit*>* DebuffOnAttackerTrigger::GetTargetValue()
{
    return context->GetValue<Unit*>("attacker without aura", spell);
}

Value<Unit*>* DebuffOnMeleeAttackerTrigger::GetTargetValue()
{
    return context->GetValue<Unit*>("melee attacker without aura", spell);
}

bool NoAttackersTrigger::IsActive()
{
    return !AI_VALUE(Unit*, "current target") && AI_VALUE(uint8, "my attacker count") > 0;
}

bool InvalidTargetTrigger::IsActive()
{
    if (AI_VALUE2(bool, "invalid target", "current target"))
    {
        return true;
    }

    // cmangos NoTargetTrigger: the bot has a target, but there is no fight, and it has not moved for a minute. It
    // cannot reach the target, for example a creature under water below it.
    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target || target->IsPlayer() || bot->IsInCombat() || !bot->IsAlive() || bot->InBattleground() ||
        botAI->HasGameClientMaster() || WaitForAttackStrategy::ShouldWait(botAI) ||
        AI_VALUE2(uint32, "time since last change", "current position") <= UNREACHED_TARGET_TIME)
    {
        return false;
    }

    // The bot can have rested here before it chose the target.
    time_t const targetSince = AI_VALUE(time_t, "combat start time");
    if (!targetSince || time(nullptr) - targetSince <= time_t(UNREACHED_TARGET_TIME))
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[Unstuck] {} drops its target {}: no fight, and it did not move for a minute",
              bot->GetName(), target->GetName());
    botAI->rpgInfo.SetQuestTargetUsed(target->GetGUID(), UNREACHED_TARGET_WAIT);
    return true;
}

// cmangos NoTargetTrigger::IsActive. A target that is left over from an earlier fight does not count: with it the bot
// would never attack another creature.
bool NoTargetTrigger::IsActive()
{
    if (!AI_VALUE(Unit*, "current target") || AI_VALUE2(bool, "invalid target", "current target"))
    {
        return true;
    }

    if (bot->IsInCombat() || !bot->IsAlive() || bot->GetLootGUID() || WaitForAttackStrategy::ShouldWait(botAI) ||
        AI_VALUE(bool, "has available loot"))
    {
        return false;
    }

    PullStrategy const* pull = PullStrategy::Get(botAI);
    if (pull && pull->HasPullStarted() && time(nullptr) - pull->GetPullStartTime() < PullStrategy::GetMaxPullTime())
    {
        return false;
    }

    return !bot->isMoving() || AI_VALUE2(uint32, "time since last change", "current position") > UNREACHED_TARGET_TIME;
}

bool MyAttackerCountTrigger::IsActive()
{
    return AI_VALUE2(bool, "combat", "self target") && AI_VALUE(uint8, "my attacker count") >= amount;
}

bool MediumThreatTrigger::IsActive()
{
    if (!AI_VALUE(Unit*, "main tank"))
    {
        return false;
    }

    if (MyAttackerCountTrigger::IsActive())
    {
        return true;
    }

    // From cmangos: also when the bot will soon have more threat than the tank. Not in raids: their scripts count on
    // the rule above.
    constexpr uint8 HIGH_THREAT = 80;
    // "main tank" can still be the one of a group that the bot has just left.
    Group const* group = bot->GetGroup();
    if (!group || group->isRaidGroup())
    {
        return false;
    }

    Unit* target = AI_VALUE(Unit*, "current target");
    return target && target->GetVictim() && !PlayerbotAI::IsTank(bot) && target->GetThreatMgr().GetThreat(bot) > 0.0f &&
           AI_VALUE2(uint8, "threat", "current target") >= HIGH_THREAT;
}

bool LowTankThreatTrigger::IsActive()
{
    Unit* current_target = AI_VALUE(Unit*, "current target");
    if (!current_target || current_target->IsPlayer())
    {
        return false;  // players have no threat: Tricks of the Trade / Misdirection would be wasted
    }

    Unit* mainTank = AI_VALUE(Unit*, "main tank");
    if (!mainTank)
    {
        return false;
    }

    ThreatManager& mgr = current_target->GetThreatMgr();
    float threat = mgr.GetThreat(bot);
    float tankThreat = mgr.GetThreat(mainTank);
    return tankThreat == 0.0f || threat > tankThreat * 0.5f;
}

bool AoeTrigger::IsActive()
{
    Unit* current_target = AI_VALUE(Unit*, "current target");
    if (!current_target)
    {
        return false;
    }

    if (!HasEnoughAoeTargets(botAI, current_target->GetPosition(), range, static_cast<uint32>(amount)))
    {
        return false;
    }

    // Some of the attacks hit around the target, and some around the bot.
    return !_hurts || (!IsSleeperNear(botAI, current_target->GetPosition(), range) &&
                       (!bot->IsWithinMeleeRange(current_target) || !IsSleeperNear(botAI, bot->GetPosition(), range)));
}

bool MeleeMediumAoeTrigger::IsActive()
{
    constexpr float RANGE = 10.0f;
    constexpr uint32 MIN_ENEMIES = 3;
    return HasEnoughAoeTargets(botAI, bot->GetPosition(), RANGE, MIN_ENEMIES) &&
           !IsSleeperNear(botAI, bot->GetPosition(), RANGE);
}

bool NoFoodTrigger::IsActive()
{
    bool isRandomBot = sRandomPlayerbotMgr.IsRandomBot(bot);
    if (isRandomBot && botAI->HasCheat(BotCheatMask::food))
    {
        return false;
    }

    return AI_VALUE2(std::vector<Item*>, "inventory items", "conjured food").empty();
}

bool NoDrinkTrigger::IsActive()
{
    bool isRandomBot = sRandomPlayerbotMgr.IsRandomBot(bot);
    if (isRandomBot && botAI->HasCheat(BotCheatMask::food))
    {
        return false;
    }

    return AI_VALUE2(std::vector<Item*>, "inventory items", "conjured water").empty();
}

// A player is held also when he is nearly dead: then he runs away.
bool SnareTargetTrigger::IsActive()
{
    Unit* target = GetTarget();
    return target && target->IsPlayer() ? BuffTrigger::IsActive() : DebuffTrigger::IsActive();
}

bool SnarePlayerTrigger::IsActive()
{
    Unit* target = GetTarget();
    return target && target->IsPlayer() && SnareTargetTrigger::IsActive();
}

bool DebuffTrigger::IsActive()
{
    Unit* target = GetTarget();
    if (!target || !target->IsAlive() || !target->IsInWorld())
    {
        return false;
    }

    return BuffTrigger::IsActive() && LivesLongEnough(botAI, target, needLifeTime);
}

bool DebuffOnBossTrigger::IsActive()
{
    return DebuffTrigger::IsActive() && PlayerbotAI::IsBoss(GetTarget());
}

bool SpellTrigger::IsActive()
{
    return GetTarget();
}

bool SpellCanBeCastTrigger::IsActive()
{
    Unit* target = GetTarget();
    return target && botAI->CanCastSpell(spell, target);
}

bool SpellNoCooldownTrigger::IsActive()
{
    uint32 spellId = AI_VALUE2(uint32, "spell id", name);
    if (!spellId)
    {
        return false;
    }

    return !bot->GetSpellHistory()->HasCooldown(spellId);
}

bool SpellCooldownTrigger::IsActive()
{
    uint32 spellId = AI_VALUE2(uint32, "spell id", name);
    if (!spellId)
    {
        return false;
    }

    return bot->GetSpellHistory()->HasCooldown(spellId);
}

RandomTrigger::RandomTrigger(PlayerbotAI* botAI, std::string const name, int32 probability)
    : Trigger(botAI, name), probability(probability), lastCheck(getMSTime())
{
}

bool RandomTrigger::IsActive()
{
    if (getMSTime() - lastCheck < sPlayerbotAIConfig.RepeatDelay)
    {
        return false;
    }

    lastCheck = getMSTime();
    int32 k = (int32)(probability / sPlayerbotAIConfig.RandomChangeMultiplier);
    if (k < 1)
    {
        k = 1;
    }

    return (rand() % k) == 0;
}

bool AndTrigger::IsActive()
{
    return ls && rs && ls->IsActive() && rs->IsActive();
}

std::string const AndTrigger::getName()
{
    std::string name(ls->getName());
    name = name + " and ";
    name = name + rs->getName();
    return name;
}

bool TwoTriggers::IsActive()
{
    if (name1.empty() || name2.empty())
    {
        return false;
    }

    Trigger* trigger1 = botAI->GetAiObjectContext()->GetTrigger(name1);
    Trigger* trigger2 = botAI->GetAiObjectContext()->GetTrigger(name2);

    if (!trigger1 || !trigger2)
    {
        return false;
    }

    return trigger1->IsActive() && trigger2->IsActive();
}

std::string const TwoTriggers::getName()
{
    std::string name;
    name = name1 + " and " + name2;
    return name;
}

bool BoostTrigger::IsActive()
{
    if (!BuffTrigger::IsActive())
    {
        return false;
    }

    Unit* target = AI_VALUE(Unit*, "current target");
    if (target && target->ToPlayer())
    {
        return true;
    }

    return AI_VALUE(uint8, "balance") <= balance;
}

bool GenericBoostTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (target && target->ToPlayer())
    {
        return true;
    }

    return AI_VALUE(uint8, "balance") <= balance;
}

bool HealerShouldAttackTrigger::IsActive()
{
    // A priest that is a spirit after its death can only heal.
    if (bot->GetShapeshiftForm() == FORM_SPIRITOFREDEMPTION)
    {
        return false;
    }

    if (botAI->GetNearGroupMemberCount(sPlayerbotAIConfig.SightDistance) <= 1)
    {
        return true;
    }

    if (AI_VALUE2(uint8, "health", "party member to heal") < sPlayerbotAIConfig.AlmostFullHealth)
    {
        return false;
    }

    if (bot->GetAura(33891))  // Tree of Life
    {
        LastSpellCast& lastSpell = botAI->GetAiObjectContext()->GetValue<LastSpellCast&>("last spell cast")->Get();
        if (lastSpell.timer + 5 > time(nullptr))
        {
            return false;
        }
    }

    int manaThreshold;
    int balance = AI_VALUE(uint8, "balance");
    if (balance <= 50)
    {
        manaThreshold = 85;
    }
    else if (balance <= 100)
    {
        manaThreshold = sPlayerbotAIConfig.HighMana;
    }
    else
    {
        manaThreshold = sPlayerbotAIConfig.MediumMana;
    }

    if (AI_VALUE2(bool, "has mana", "self target") && AI_VALUE2(uint8, "mana", "self target") < manaThreshold)
    {
        return false;
    }

    return true;
}

bool ItemCountTrigger::IsActive()
{
    return AI_VALUE2(uint32, "item count", item) < uint32(count);
}

bool InterruptSpellTrigger::IsActive()
{
    return SpellTrigger::IsActive() && botAI->IsInterruptableSpellCasting(GetTarget(), getName());
}

bool NearInterruptSpellTrigger::IsActive()
{
    constexpr float RANGE = 8.0f;
    Unit* target = GetTarget();
    return target && bot->IsWithinCombatRange(target, RANGE) && InterruptSpellTrigger::IsActive();
}

bool DeflectSpellTrigger::IsActive()
{
    Unit* target = GetTarget();
    if (!target || !target->IsNonMeleeSpellCast(true) || target->GetTarget() != bot->GetGUID())
    {
        return false;
    }

    uint32 spellid = context->GetValue<uint32>("spell id", spell)->Get();
    if (!spellid)
    {
        return false;
    }

    SpellInfo const* deflectSpell = sSpellMgr->GetSpellInfo(spellid);
    if (!deflectSpell)
    {
        return false;
    }

    // warrior deflects all
    if (spell == "spell reflection")
    {
        return true;
    }

    // human priest feedback
    if (spell == "feedback")
    {
        return true;
    }

    SpellSchoolMask deflectSchool = SpellSchoolMask(deflectSpell->Effects[EFFECT_0].MiscValue);
    SpellSchoolMask attackSchool = SPELL_SCHOOL_MASK_NONE;

    if (Spell* spell = target->GetCurrentSpell(CURRENT_GENERIC_SPELL))
    {
        if (SpellInfo const* tarSpellInfo = spell->GetSpellInfo())
        {
            attackSchool = tarSpellInfo->GetSchoolMask();
            if (deflectSchool & attackSchool)
            {
                return true;
            }
        }
    }

    return false;
}

bool AttackerCountTrigger::IsActive()
{
    return AI_VALUE(uint8, "attacker count") >= amount;
}

bool HasAuraTrigger::IsActive()
{
    return botAI->HasAura(getName(), GetTarget(), false, false, -1, true);
}

bool GrenadeInterruptTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && target->IsNonMeleeSpellCast(false) && bot->GetSkillValue(SKILL_ENGINEERING);
}

bool LossOfControlTrigger::IsActive()
{
    return bot->HasAuraType(SPELL_AURA_MOD_STUN) || bot->HasAuraType(SPELL_AURA_MOD_FEAR) ||
           bot->HasAuraType(SPELL_AURA_MOD_ROOT) || bot->HasAuraType(SPELL_AURA_MOD_CONFUSE) ||
           bot->HasAuraType(SPELL_AURA_MOD_CHARM);
}

bool LongLossOfControlTrigger::IsActive()
{
    constexpr int32 LONG_DURATION = 3 * IN_MILLISECONDS;

    for (AuraType const type : {SPELL_AURA_MOD_STUN, SPELL_AURA_MOD_FEAR, SPELL_AURA_MOD_CONFUSE, SPELL_AURA_MOD_CHARM})
    {
        for (AuraEffect const* effect : bot->GetAuraEffectsByType(type))
        {
            if (effect->GetBase()->GetDuration() >= LONG_DURATION)
            {
                return true;
            }
        }
    }

    return false;
}

bool FearCharmSleepTrigger::IsActive()
{
    return bot->HasAuraType(SPELL_AURA_MOD_FEAR) || bot->HasAuraType(SPELL_AURA_MOD_CHARM) ||
           bot->HasAuraType(SPELL_AURA_AOE_CHARM) || bot->HasAuraWithMechanic(1 << MECHANIC_SLEEP);
}

bool CannibalizeTrigger::IsActive()
{
    if (AI_VALUE2(uint8, "health", "self target") > sPlayerbotAIConfig.AlmostFullHealth)
    {
        return false;
    }

    for (ObjectGuid const guid : AI_VALUE(GuidVector, "nearest corpses"))
    {
        Creature const* corpse = botAI->GetCreature(guid);
        if (corpse && corpse->IsWithinDistInMap(bot, INTERACTION_DISTANCE) &&
            (corpse->GetCreatureTypeMask() & CREATURE_TYPEMASK_HUMANOID_OR_UNDEAD))
        {
            return true;
        }
    }

    return false;
}

bool FearSleepSapTrigger::IsActive()
{
    return bot->HasAuraType(SPELL_AURA_MOD_FEAR) || bot->HasAuraWithMechanic(1 << MECHANIC_SLEEP) ||
           bot->HasAuraWithMechanic(1 << MECHANIC_SAPPED);
}

bool PoisonDiseaseBleedTrigger::IsActive()
{
    return botAI->HasAuraToDispel(bot, DISPEL_POISON) || botAI->HasAuraToDispel(bot, DISPEL_DISEASE) ||
           bot->HasAuraWithMechanic(1 << MECHANIC_BLEED);
}

bool MovementImpairedTrigger::IsActive()
{
    return botAI->IsMovementImpaired(bot) && !botAI->HasAnyAuraOf(bot, "stealth", "prowl", nullptr);
}

bool HasAuraStackTrigger::IsActive()
{
    return botAI->GetAura(getName(), GetTarget(), false, true, stack);
}

bool TimerTrigger::IsActive()
{
    time_t now = time(nullptr);

    if (now != lastCheck)
    {
        lastCheck = now;
        return true;
    }

    return false;
}

bool GatherTimerTrigger::IsActive()
{
    // A bot sees them 15 yards around itself, and only a fast mount goes past some of them in two seconds. With a
    // player it is 5 yards around the player, who runs past them in that time.
    constexpr uint32 INTERVAL = 2 * IN_MILLISECONDS;
    constexpr uint32 INTERVAL_WITH_PLAYER = 1 * IN_MILLISECONDS;
    if (GetMSTimeDiffToNow(_lastCheck) < (botAI->HasGameClientMaster() ? INTERVAL_WITH_PLAYER : INTERVAL))
    {
        return false;
    }

    _lastCheck = getMSTime();
    return true;
}

bool TimerBGTrigger::IsActive()
{
    time_t now = time(nullptr);

    if (now - lastCheck >= 60)
    {
        lastCheck = now;
        return true;
    }

    return false;
}

bool HasNoAuraTrigger::IsActive()
{
    return !botAI->HasAura(getName(), GetTarget());
}

bool TankAssistTrigger::IsActive()
{
    if (!AI_VALUE(uint8, "attacker count"))
    {
        return false;
    }

    Unit* currentTarget = AI_VALUE(Unit*, "current target");
    if (!currentTarget)
    {
        return true;
    }

    // As in NotDpsTargetActiveTrigger: "enemy player near" chooses among players.
    if (currentTarget->IsPlayer() && currentTarget->IsAlive())
    {
        return false;
    }

    Unit* tankTarget = AI_VALUE(Unit*, "tank target");
    if (!tankTarget || currentTarget == tankTarget)
    {
        return false;
    }

    return AI_VALUE2(bool, "has aggro", "current target");
}

bool IsBehindTargetTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && AI_VALUE2(bool, "behind", "current target");
}

bool IsNotBehindTargetTrigger::IsActive()
{
    if (botAI->HasStrategy("stay", botAI->GetState()))
    {
        return false;
    }

    Unit* target = AI_VALUE(Unit*, "current target");
    return target && !AI_VALUE2(bool, "behind", "current target");
}

bool IsNotFacingTargetTrigger::IsActive()
{
    if (botAI->HasStrategy("stay", botAI->GetState()))
    {
        return false;
    }

    // A bot that runs cannot turn: its movement turns it back at once. It tried that on every tick, and used no spell
    // on the way. A spell turns the bot by itself, so cmangos does not use this rule at all.
    if (!bot->movespline->Finalized())
    {
        return false;
    }

    return !AI_VALUE2(bool, "facing", "current target");
}

bool HasCcTargetTrigger::IsActive()
{
    Unit* rtiCcTarget = nullptr;
    if (botAI->IsInNonRaidDungeon())
    {
        rtiCcTarget = AI_VALUE(Unit*, "rti cc target");
        if (!rtiCcTarget)
        {
            return false;
        }
    }

    return IsCcTargetFree(AI_VALUE2(Unit*, "cc target", getName()), rtiCcTarget);
}

bool HasCcTargetTrigger::IsCcTargetFree(Unit* ccTarget, Unit* rtiCcTarget)
{
    if (!ccTarget || (rtiCcTarget && ccTarget != rtiCcTarget))
    {
        return false;
    }

    return !AI_VALUE2(Unit*, "current cc target", getName());
}

bool NoMovementTrigger::IsActive()
{
    return !AI_VALUE2(bool, "moving", "self target");
}

bool NoPossibleTargetsTrigger::IsActive()
{
    GuidVector targets = AI_VALUE(GuidVector, "possible targets");
    return !targets.size();
}

bool PossibleAddsTrigger::IsActive()
{
    return AI_VALUE(bool, "possible adds") && !AI_VALUE(ObjectGuid, "pull target");
}

bool NotDpsTargetActiveTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (target && target->IsAlive())
    {
        Unit* enemy = AI_VALUE(Unit*, "enemy player target");
        if (target == enemy)
        {
            return false;
        }

        // As in cmangos, this rule takes no bot away from an enemy player, "enemy player near" does that. Only the
        // skull of the group does.
        Unit* skull = AI_VALUE(Unit*, "rti target");
        if (target->IsPlayer() && (!skull || skull == target))
        {
            return false;
        }
    }

    Unit* dps = AI_VALUE(Unit*, "dps target");
    return dps && target != dps;
}

bool NotDpsAoeTargetActiveTrigger::IsActive()
{
    Unit* dps = AI_VALUE(Unit*, "dps aoe target");
    Unit* target = AI_VALUE(Unit*, "current target");
    Unit* enemy = AI_VALUE(Unit*, "enemy player target");

    if (target && target->IsAlive() && (target == enemy || target->IsPlayer()))
    {
        return false;
    }

    return dps && target != dps;
}

bool HasItemForSpellTrigger::IsActive()
{
    std::string const spell = getName();
    uint32 spellId = AI_VALUE2(uint32, "spell id", spell);
    return spellId && AI_VALUE2(Item*, "item for spell", spellId);
}

bool TargetChangedTrigger::IsActive()
{
    Unit* oldTarget = context->GetValue<Unit*>("old target")->Get();
    Unit* target = context->GetValue<Unit*>("current target")->Get();
    return target && oldTarget != target;
}

Value<Unit*>* InterruptEnemyHealerTrigger::GetTargetValue()
{
    return context->GetValue<Unit*>("enemy healer target", spell);
}

bool RandomBotUpdateTrigger::IsActive()
{
    return RandomTrigger::IsActive() && AI_VALUE(bool, "random bot update");
}

bool NewPlayerNearbyTrigger::IsActive()
{
    return AI_VALUE(ObjectGuid, "new player nearby");
}

bool CollisionTrigger::IsActive()
{
    return AI_VALUE2(bool, "collision", "self target");
}

bool ReturnToStayPositionTrigger::IsActive()
{
    PositionInfo stayPosition = AI_VALUE(PositionMap&, "position")["stay"];
    if (stayPosition.isSet() && stayPosition.mapId == bot->GetMapId())
    {
        const float distance = bot->GetDistance(stayPosition.x, stayPosition.y, stayPosition.z);
        return distance > botAI->GetRange("follow");
    }

    return false;
}

bool GiveItemTrigger::IsActive()
{
    return AI_VALUE2(Unit*, "party member without item", item) && AI_VALUE2(uint32, "item count", item);
}

bool GiveFoodTrigger::IsActive()
{
    return AI_VALUE(Unit*, "party member without food") && AI_VALUE2(uint32, "item count", item);
}

bool GiveWaterTrigger::IsActive()
{
    return AI_VALUE(Unit*, "party member without water") && AI_VALUE2(uint32, "item count", item);
}

Value<Unit*>* SnareTargetTrigger::GetTargetValue()
{
    return context->GetValue<Unit*>("snare target", spell);
}

bool StayTimeTrigger::IsActive()
{
    time_t stayTime = AI_VALUE(time_t, "stay time");
    time_t now = time(nullptr);
    return delay && stayTime && now > stayTime + 2 * delay / 1000;
}

bool IsMountedTrigger::IsActive()
{
    return AI_VALUE2(bool, "mounted", "self target");
}

bool ShouldSpiritHealerTrigger::IsActive()
{
    return AI_VALUE(bool, "should spirit healer");
}

bool CorpseNearTrigger::IsActive()
{
    return bot->GetCorpse() && bot->GetCorpse()->IsWithinDistInMap(bot, CORPSE_RECLAIM_RADIUS, true);
}

bool IsFallingFarTrigger::IsActive()
{
    return bot->HasUnitMovementFlag(MOVEMENTFLAG_FALLING_FAR);
}

bool AreaDebuffDuringCastTrigger::IsActive()
{
    return bot->IsInCombat() && bot->IsMovementPreventedByCasting() &&
           (AvoidAoeAction::IsAvoidable(bot, AI_VALUE(Aura*, "area debuff")) || AvoidAoeAction::IsInRing(botAI)) &&
           botAI->HasStrategy("avoid aoe", BOT_STATE_COMBAT);
}

bool CriticalHealthDuringCastTrigger::IsActive()
{
    return bot->IsInCombat() && bot->HasUnitState(UNIT_STATE_CASTING) &&
           bot->GetHealthPct() < sPlayerbotAIConfig.CriticalHealth && botAI->HasStrategy("potions", BOT_STATE_COMBAT) &&
           (UseItemAction::FindReadyItem(botAI, "healthstone") ||
            (!bot->GetLastPotionId() && UseItemAction::FindReadyItem(botAI, "healing potion")));
}

Value<Unit*>* BuffOnMainTankTrigger::GetTargetValue()
{
    return context->GetValue<Unit*>("main tank", spell);
}

bool AmmoCountTrigger::IsActive()
{
    return !botAI->HasUsableAmmo();
}

bool WeaponWithoutAmmoTrigger::IsActive()
{
    return bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_RANGED) && !botAI->HasUsableAmmo();
}

bool SpellForChosenMemberTrigger::IsActive()
{
    return CastOnChosenMemberAction::FindSpell(botAI).target != nullptr;
}

bool NewPetTrigger::IsActive()
{
    ObjectGuid currentPetGuid = ObjectGuid::Empty;

    if (Pet* pet = bot->GetPet())
    {
        currentPetGuid = pet->GetGUID();
    }
    else if (Guardian* guardian = bot->GetGuardianPet())
    {
        currentPetGuid = guardian->GetGUID();
    }

    if (currentPetGuid != lastPetGuid)
    {
        triggered = false;
        lastPetGuid = currentPetGuid;
    }

    if (currentPetGuid != ObjectGuid::Empty && !triggered)
    {
        triggered = true;
        return true;
    }

    return false;
}

bool ForceRebuffPendingTrigger::IsActive()
{
    return botAI->forceRebuff.IsPending();
}
