/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICTRIGGERS_H
#define PLAYERBOTS_GENERICTRIGGERS_H

#include "HealthTriggers.h"
#include "Player.h"
#include "RangeTriggers.h"
#include "Trigger.h"
#include <utility>

class PlayerbotAI;
class Unit;

/// The base for triggers that need an amount of something.
class StatAvailable : public Trigger
{
public:
    StatAvailable(PlayerbotAI* botAI, int32 amount, std::string const name = "stat available")
        : Trigger(botAI, name), amount(amount)
    {
    }

protected:
    int32 amount;
};

/// The mana is below the value HighMana.
class HighManaTrigger : public Trigger
{
public:
    HighManaTrigger(PlayerbotAI* botAI) : Trigger(botAI, "high mana") {}

    bool IsActive() override;
};

/// The mana is above the value HighMana.
class EnoughManaTrigger : public Trigger
{
public:
    EnoughManaTrigger(PlayerbotAI* botAI) : Trigger(botAI, "enough mana") {}

    bool IsActive() override;
};

/// The bot has at least this much rage.
class RageAvailable : public StatAvailable
{
public:
    RageAvailable(PlayerbotAI* botAI, int32 amount) : StatAvailable(botAI, amount, "rage available") {}

    bool IsActive() override;
};

/// The bot has at least 20 rage.
class LightRageAvailableTrigger : public RageAvailable
{
public:
    LightRageAvailableTrigger(PlayerbotAI* botAI) : RageAvailable(botAI, 20) {}
};

/// The bot has at least 40 rage.
class MediumRageAvailableTrigger : public RageAvailable
{
public:
    MediumRageAvailableTrigger(PlayerbotAI* botAI) : RageAvailable(botAI, 40) {}
};

/// The bot has at least 60 rage.
class HighRageAvailableTrigger : public RageAvailable
{
public:
    HighRageAvailableTrigger(PlayerbotAI* botAI) : RageAvailable(botAI, 60) {}
};

/// The bot has at least this much energy.
class EnergyAvailable : public StatAvailable
{
public:
    EnergyAvailable(PlayerbotAI* botAI, int32 amount) : StatAvailable(botAI, amount, "energy available") {}

    bool IsActive() override;
};

/// The bot has at least 40 energy.
class MediumEnergyAvailableTrigger : public EnergyAvailable
{
public:
    MediumEnergyAvailableTrigger(PlayerbotAI* botAI) : EnergyAvailable(botAI, 40) {}
};

/// The bot has at least 60 energy.
class HighEnergyAvailableTrigger : public EnergyAvailable
{
public:
    HighEnergyAvailableTrigger(PlayerbotAI* botAI) : EnergyAvailable(botAI, 60) {}
};

/// The bot has at least this many combo points on its enemy.
class ComboPointsAvailableTrigger : public StatAvailable
{
public:
    ComboPointsAvailableTrigger(PlayerbotAI* botAI, int32 amount = 5)
        : StatAvailable(botAI, amount, "combo points available")
    {
    }

    bool IsActive() override;
};

/// There are enough combo points, and the enemy dies soon.
class TargetWithComboPointsLowerHealTrigger : public ComboPointsAvailableTrigger
{
public:
    TargetWithComboPointsLowerHealTrigger(PlayerbotAI* botAI, int32 combo_point = 5, float lifeTime = 8.0f)
        : ComboPointsAvailableTrigger(botAI, combo_point), lifeTime(lifeTime)
    {
    }
    bool IsActive() override;

private:
    float lifeTime;
};

/// The bot has fewer combo points than this on its enemy.
class ComboPointsNotFullTrigger : public StatAvailable
{
public:
    ComboPointsNotFullTrigger(PlayerbotAI* botAI, int32 amount = 5, std::string const name = "combo points not full")
        : StatAvailable(botAI, amount, name)
    {
    }

    bool IsActive() override;
};

/// The creature that the bot fights attacks somebody else.
class LoseAggroTrigger : public Trigger
{
public:
    LoseAggroTrigger(PlayerbotAI* botAI) : Trigger(botAI, "lose aggro") {}

    bool IsActive() override;
};

/// The enemy attacks the bot.
class HasAggroTrigger : public Trigger
{
public:
    HasAggroTrigger(PlayerbotAI* botAI) : Trigger(botAI, "have aggro") {}

    bool IsActive() override;
};

/// The base for triggers about one spell: there is a target for it.
class SpellTrigger : public Trigger
{
public:
    SpellTrigger(PlayerbotAI* botAI, std::string const spell, int32 checkInterval = 1)
        : Trigger(botAI, spell, checkInterval), spell(spell)
    {
    }

    std::string const GetTargetName() override { return "current target"; }
    std::string const getName() override { return spell; }
    bool IsActive() override;

protected:
    std::string spell;
};

/// The bot can cast this spell on its target now.
class SpellCanBeCastTrigger : public SpellTrigger
{
public:
    SpellCanBeCastTrigger(PlayerbotAI* botAI, std::string const spell) : SpellTrigger(botAI, spell) {}

    bool IsActive() override;
};

/// This spell is ready: it has no cooldown.
class SpellNoCooldownTrigger : public SpellTrigger
{
public:
    SpellNoCooldownTrigger(PlayerbotAI* botAI, std::string const spell) : SpellTrigger(botAI, spell) {}

    bool IsActive() override;
};

/// This spell is not ready: it has a cooldown.
class SpellCooldownTrigger : public SpellTrigger
{
public:
    SpellCooldownTrigger(PlayerbotAI* botAI, std::string const spell) : SpellTrigger(botAI, spell) {}

    std::string const GetTargetName() override { return "self target"; }
    bool IsActive() override;
};

/// The enemy casts something that the bot can interrupt.
class InterruptSpellTrigger : public SpellTrigger
{
public:
    InterruptSpellTrigger(PlayerbotAI* botAI, std::string const spell) : SpellTrigger(botAI, spell) {}

    bool IsActive() override;
};

/// For a spell that only reaches the enemies around the bot.
class NearInterruptSpellTrigger : public InterruptSpellTrigger
{
public:
    NearInterruptSpellTrigger(PlayerbotAI* botAI, std::string const spell) : InterruptSpellTrigger(botAI, spell) {}

    bool IsActive() override;
};

/// An enemy casts a spell at the bot that this spell can stop.
class DeflectSpellTrigger : public SpellTrigger
{
public:
    DeflectSpellTrigger(PlayerbotAI* botAI, std::string const spell) : SpellTrigger(botAI, spell) {}

    bool IsActive() override;
};

/// At least this many enemies fight against the group.
class AttackerCountTrigger : public Trigger
{
public:
    AttackerCountTrigger(PlayerbotAI* botAI, int32 amount, float distance = sPlayerbotAIConfig.SightDistance)
        : Trigger(botAI), amount(amount), distance(distance)
    {
    }

    bool IsActive() override;
    std::string const getName() override { return "attacker count"; }

protected:
    int32 amount;
    float distance;
};

/// At least this many enemies attack the bot itself.
class MyAttackerCountTrigger : public AttackerCountTrigger
{
public:
    MyAttackerCountTrigger(PlayerbotAI* botAI, int32 amount) : AttackerCountTrigger(botAI, amount) {}

    bool IsActive() override;
    std::string const getName() override { return "my attacker count"; }
};

/// Somebody attacks the bot itself.
class BeingAttackedTrigger : public MyAttackerCountTrigger
{
public:
    BeingAttackedTrigger(PlayerbotAI* botAI) : MyAttackerCountTrigger(botAI, 1) {}
    std::string const getName() override { return "being attacked"; }
};

/// There is a main tank, but two enemies attack the bot, or it has nearly as much threat as the tank.
class MediumThreatTrigger : public MyAttackerCountTrigger
{
public:
    MediumThreatTrigger(PlayerbotAI* botAI) : MyAttackerCountTrigger(botAI, 2) {}
    bool IsActive() override;
};

/// The main tank has too little threat on the enemy.
class LowTankThreatTrigger : public Trigger
{
public:
    LowTankThreatTrigger(PlayerbotAI* botAI) : Trigger(botAI, "low tank threat") {}
    bool IsActive() override;
};

/// At least this many enemies stand together, so a spell for an area is worth it.
class AoeTrigger : public AttackerCountTrigger
{
public:
    // `hurts`: the attack does damage, so it is not for a place next to an enemy that somebody put to sleep.
    AoeTrigger(PlayerbotAI* botAI, int32 amount = 3, float range = 15.0f, bool hurts = true)
        : AttackerCountTrigger(botAI, amount), range(range), _hurts(hurts)
    {
    }

    bool IsActive() override;
    std::string const getName() override { return "aoe"; }

private:
    float range;
    bool _hurts;
};

/// The bot has no food.
class NoFoodTrigger : public Trigger
{
public:
    NoFoodTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no food trigger") {}

    bool IsActive() override;
};

/// The bot has nothing to drink.
class NoDrinkTrigger : public Trigger
{
public:
    NoDrinkTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no drink trigger") {}

    bool IsActive() override;
};

/// At least two enemies stand together.
class LightAoeTrigger : public AoeTrigger
{
public:
    LightAoeTrigger(PlayerbotAI* botAI) : AoeTrigger(botAI, 2, 8.0f) {}
};

/// At least three enemies stand together.
class MediumAoeTrigger : public AoeTrigger
{
public:
    MediumAoeTrigger(PlayerbotAI* botAI) : AoeTrigger(botAI, 3, 8.0f) {}
};

/// Only for the roar or shout of a tank, which hurts nobody.
class HighAoeTrigger : public AoeTrigger
{
public:
    HighAoeTrigger(PlayerbotAI* botAI) : AoeTrigger(botAI, 4, 8.0f, /*hurts*/ false) {}
};

/// Enemies around the bot, and not around its target.
class MeleeMediumAoeTrigger : public Trigger
{
public:
    MeleeMediumAoeTrigger(PlayerbotAI* botAI) : Trigger(botAI, "melee medium aoe") {}

    bool IsActive() override;
};

/// The bot does not have this buff, or it ends soon.
class BuffTrigger : public SpellTrigger
{
public:
    BuffTrigger(PlayerbotAI* botAI, std::string const spell, int32 checkInterval = 1, bool checkIsOwner = false,
                bool checkDuration = false, uint32 beforeDuration = 0)
        : SpellTrigger(botAI, spell, checkInterval)
    {
        this->checkIsOwner = checkIsOwner;
        this->checkDuration = checkDuration;
        this->beforeDuration = beforeDuration;
    }

public:
    std::string const GetTargetName() override { return "self target"; }
    bool IsBuffTrigger() override { return true; }
    bool IsActive() override;

protected:
    bool checkIsOwner;
    bool checkDuration;
    uint32 beforeDuration;
};

/// A buff of the bot for its whole group. Not under a stronger one of the same kind, for example of a totem.
class HighestBuffTrigger : public BuffTrigger
{
public:
    HighestBuffTrigger(PlayerbotAI* botAI, std::string const& spell) : BuffTrigger(botAI, spell) {}
    bool IsActive() override;
};

/// Somebody in the group does not have this buff.
class BuffOnPartyTrigger : public BuffTrigger
{
public:
    BuffOnPartyTrigger(PlayerbotAI* botAI, std::string const spell, int32 checkInterval = 1)
        : BuffTrigger(botAI, spell, checkInterval)
    {
    }

    Value<Unit*>* GetTargetValue() override;
    bool IsActive() override;
    std::string const getName() override { return spell + " on party"; }
};

/// Somebody in the group needs protection.
class ProtectPartyMemberTrigger : public Trigger
{
public:
    ProtectPartyMemberTrigger(PlayerbotAI* botAI) : Trigger(botAI, "protect party member") {}

    std::string const GetTargetName() override { return "party member to protect"; }
    bool IsActive() override;
};

/// The bot has no target, and somebody attacks it.
class NoAttackersTrigger : public Trigger
{
public:
    NoAttackersTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no attackers") {}

    bool IsActive() override;
};

/// The bot has no enemy to fight.
class NoTargetTrigger : public Trigger
{
public:
    NoTargetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no target") {}

    bool IsActive() override;
};

/// The enemy of the bot is dead, gone or not allowed.
class InvalidTargetTrigger : public Trigger
{
public:
    InvalidTargetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "invalid target") {}

    bool IsActive() override;
};

/// The enemy does not have this debuff, and lives long enough for it.
class DebuffTrigger : public BuffTrigger
{
public:
    DebuffTrigger(PlayerbotAI* botAI, std::string const spell, int32 checkInterval = 1, bool checkIsOwner = false,
                  float needLifeTime = 8.0f, uint32 beforeDuration = 0)
        : BuffTrigger(botAI, spell, checkInterval, checkIsOwner, false, beforeDuration), needLifeTime(needLifeTime)
    {
    }

    std::string const GetTargetName() override { return "current target"; }
    bool IsDebuffTrigger() override { return true; }
    bool IsActive() override;

protected:
    float needLifeTime;
};

/// A boss does not have this debuff.
class DebuffOnBossTrigger : public DebuffTrigger
{
public:
    DebuffOnBossTrigger(PlayerbotAI* botAI, std::string const spell, int32 checkInterval = 1, bool checkIsOwner = false)
        : DebuffTrigger(botAI, spell, checkInterval, checkIsOwner)
    {
    }
    bool IsActive() override;
};

/// One of the attackers does not have this debuff.
class DebuffOnAttackerTrigger : public DebuffTrigger
{
public:
    DebuffOnAttackerTrigger(PlayerbotAI* botAI, std::string const spell, bool checkIsOwner = true,
                            float needLifeTime = 8.0f)
        : DebuffTrigger(botAI, spell, 1, checkIsOwner, needLifeTime)
    {
    }

    bool IsActive() override;
    Value<Unit*>* GetTargetValue() override;
    std::string const getName() override { return spell + " on attacker"; }
};

/// One of the attackers near the bot does not have this debuff.
class DebuffOnMeleeAttackerTrigger : public DebuffTrigger
{
public:
    DebuffOnMeleeAttackerTrigger(PlayerbotAI* botAI, std::string const spell, bool checkIsOwner = true,
                                 float needLifeTime = 8.0f)
        : DebuffTrigger(botAI, spell, 1, checkIsOwner, needLifeTime)
    {
    }

    Value<Unit*>* GetTargetValue() override;
    std::string const getName() override { return spell + " on attacker"; }
};

/// The fight is hard enough for this strong buff, or the enemy is a player.
class BoostTrigger : public BuffTrigger
{
public:
    BoostTrigger(PlayerbotAI* botAI, std::string const spell, float balance = 50.f)
        : BuffTrigger(botAI, spell, 1), balance(balance)
    {
    }

    bool IsActive() override;

protected:
    float balance;
};

/// The fight is hard, or the enemy is a player: time for everything that makes the bot stronger.
class GenericBoostTrigger : public Trigger
{
public:
    GenericBoostTrigger(PlayerbotAI* botAI, float balance = 50.f) : Trigger(botAI, "generic boost", 1), balance(balance)
    {
    }

    bool IsActive() override;

protected:
    float balance;
};

/// A healer has time to fight along.
class HealerShouldAttackTrigger : public Trigger
{
public:
    HealerShouldAttackTrigger(PlayerbotAI* botAI) : Trigger(botAI, "healer should attack", 1) {}

    bool IsActive() override;
};

/// Now and then, by chance.
class RandomTrigger : public Trigger
{
public:
    RandomTrigger(PlayerbotAI* botAI, std::string const name, int32 probability = 7);

    bool IsActive() override;

protected:
    int32 probability;
    uint32 lastCheck;
};

/// Both triggers are true.
class AndTrigger : public Trigger
{
public:
    AndTrigger(PlayerbotAI* botAI, Trigger* ls, Trigger* rs) : Trigger(botAI), ls(ls), rs(rs) {}
    virtual ~AndTrigger()
    {
        delete ls;
        delete rs;
    }

    bool IsActive() override;
    std::string const getName() override;

protected:
    Trigger* ls;
    Trigger* rs;
};

/// Both triggers are true, found by their names.
class TwoTriggers : public Trigger
{
public:
    explicit TwoTriggers(PlayerbotAI* botAI, std::string name1 = "", std::string name2 = "") : Trigger(botAI)
    {
        this->name1 = std::move(name1);
        this->name2 = std::move(name2);
    }
    bool IsActive() override;
    std::string const getName() override;

protected:
    std::string name1;
    std::string name2;
};

/// An enemy should be slowed down, and is not yet.
class SnareTargetTrigger : public DebuffTrigger
{
public:
    SnareTargetTrigger(PlayerbotAI* botAI, std::string const spell) : DebuffTrigger(botAI, spell) {}

    bool IsActive() override;
    Value<Unit*>* GetTargetValue() override;
    std::string const getName() override { return spell + " on snare target"; }
};

/// Only for an enemy player. Against a creature the spell would take the place of a better one.
class SnarePlayerTrigger : public SnareTargetTrigger
{
public:
    SnarePlayerTrigger(PlayerbotAI* botAI, std::string const spell) : SnareTargetTrigger(botAI, spell) {}

    bool IsActive() override;
};

/// Almost dead, without mana for a way out, and the enemies have more health left than the bot.
class PanicTrigger : public Trigger
{
public:
    PanicTrigger(PlayerbotAI* botAI) : Trigger(botAI, "panic") {}

    bool IsActive() override;
};

/// The enemies that attack the bot are more than two times as strong as the bot and the players next to it.
class OutnumberedTrigger : public Trigger
{
public:
    OutnumberedTrigger(PlayerbotAI* botAI) : Trigger(botAI, "outnumbered") {}

    bool IsActive() override;
};

/// The mana is below the value LowMana.
class LowManaTrigger : public Trigger
{
public:
    LowManaTrigger(PlayerbotAI* botAI) : Trigger(botAI, "low mana") {}

    bool IsActive() override;
};

/// The mana is below the value MediumMana.
class MediumManaTrigger : public Trigger
{
public:
    MediumManaTrigger(PlayerbotAI* botAI) : Trigger(botAI, "medium mana") {}

    bool IsActive() override;
};

/// The bot has less energy than this.
class LowEnergyTrigger : public Trigger
{
public:
    LowEnergyTrigger(PlayerbotAI* botAI, uint8 threshold = 30) : Trigger(botAI, "low energy"), threshold(threshold) {}

    bool IsActive() override;

private:
    uint8 threshold;
};

/// The bot has no pet, and does not ride.
class NoPetTrigger : public Trigger
{
public:
    NoPetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no pet", 5 * IN_MILLISECONDS) {}

    virtual bool IsActive() override;
};

/// The bot has a pet, and does not ride.
class HasPetTrigger : public Trigger
{
public:
    HasPetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "has pet", 5 * IN_MILLISECONDS) {}

    virtual bool IsActive() override;
};

/// The pet does not attack the enemy of the bot yet.
class PetAttackTrigger : public Trigger
{
public:
    PetAttackTrigger(PlayerbotAI* botAI) : Trigger(botAI, "pet attack") {}

    virtual bool IsActive() override;
};

/// The bot has fewer of this item than it should.
class ItemCountTrigger : public Trigger
{
public:
    ItemCountTrigger(PlayerbotAI* botAI, std::string const item, int32 count, int32 interval = 30 * IN_MILLISECONDS)
        : Trigger(botAI, item, interval), item(item), count(count)
    {
    }

    bool IsActive() override;
    std::string const getName() override { return "item count"; }

protected:
    std::string const item;
    int32 count;
};

/// The bot has no ammunition that it can use.
class AmmoCountTrigger : public ItemCountTrigger
{
public:
    AmmoCountTrigger(PlayerbotAI* botAI, std::string const item, uint32 count = 1,
                     int32 interval = 30 * IN_MILLISECONDS)
        : ItemCountTrigger(botAI, item, count, interval)
    {
    }
    bool IsActive() override;
};

/// A bow, crossbow or gun, and the ammunition in use does not fit or is gone. For the classes that shoot only to pull.
class WeaponWithoutAmmoTrigger : public Trigger
{
public:
    WeaponWithoutAmmoTrigger(PlayerbotAI* botAI) : Trigger(botAI, "weapon without ammo", 10 * IN_MILLISECONDS) {}
    bool IsActive() override;
};

/// The bot has this aura.
class HasAuraTrigger : public Trigger
{
public:
    HasAuraTrigger(PlayerbotAI* botAI, std::string const spell, int32 checkInterval = 1)
        : Trigger(botAI, spell, checkInterval)
    {
    }

    std::string const GetTargetName() override { return "self target"; }
    bool IsActive() override;
};

/// The bot has this aura with enough stacks.
class HasAuraStackTrigger : public Trigger
{
public:
    HasAuraStackTrigger(PlayerbotAI* botAI, std::string spell, int stack, int checkInterval = 1)
        : Trigger(botAI, spell, checkInterval), stack(stack)
    {
    }

    std::string const GetTargetName() override { return "self target"; }
    bool IsActive() override;

private:
    int stack;
};

/// The bot does not have this aura.
class HasNoAuraTrigger : public Trigger
{
public:
    HasNoAuraTrigger(PlayerbotAI* botAI, std::string const spell) : Trigger(botAI, spell) {}

    std::string const GetTargetName() override { return "self target"; }
    bool IsActive() override;
};

/// Once a second.
class TimerTrigger : public Trigger
{
public:
    TimerTrigger(PlayerbotAI* botAI) : Trigger(botAI, "timer"), lastCheck(0) {}

    bool IsActive() override;

private:
    time_t lastCheck;
};

/// To look for herbs, ore and skins. cmangos does it with "timer", each second.
class GatherTimerTrigger : public Trigger
{
public:
    GatherTimerTrigger(PlayerbotAI* botAI) : Trigger(botAI, "gather timer") {}

    bool IsActive() override;

private:
    uint32 _lastCheck = 0;
};

/// Once a minute, for battlegrounds.
class TimerBGTrigger : public Trigger
{
public:
    TimerBGTrigger(PlayerbotAI* botAI) : Trigger(botAI, "timer bg"), lastCheck(0) {}

    bool IsActive() override;

private:
    time_t lastCheck;
};

/// An enemy attacks somebody else, and a tank should take it over.
class TankAssistTrigger : public NoAttackersTrigger
{
public:
    TankAssistTrigger(PlayerbotAI* botAI) : NoAttackersTrigger(botAI) {}

    bool IsActive() override;
};

/// The bot stands behind its enemy.
class IsBehindTargetTrigger : public Trigger
{
public:
    IsBehindTargetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "behind target") {}

    bool IsActive() override;
};

/// The bot does not stand behind its enemy, and may move.
class IsNotBehindTargetTrigger : public Trigger
{
public:
    IsNotBehindTargetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "is not behind target") {}

    bool IsActive() override;
};

/// The bot does not look at its enemy.
class IsNotFacingTargetTrigger : public Trigger
{
public:
    IsNotFacingTargetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "not facing target") {}

    bool IsActive() override;
};

/// There is an enemy that this spell should take out of the fight.
class HasCcTargetTrigger : public Trigger
{
public:
    HasCcTargetTrigger(PlayerbotAI* botAI, std::string const name) : Trigger(botAI, name) {}

    bool IsActive() override;

protected:
    bool IsCcTargetFree(Unit* ccTarget, Unit* rtiCcTarget);
};

/// The bot stands still.
class NoMovementTrigger : public Trigger
{
public:
    NoMovementTrigger(PlayerbotAI* botAI, std::string const name) : Trigger(botAI, name) {}

    bool IsActive() override;
};

/// There is no enemy near the bot.
class NoPossibleTargetsTrigger : public Trigger
{
public:
    NoPossibleTargetsTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no possible targets") {}

    bool IsActive() override;
};

/// Another enemy is a better target for a damage dealer.
class NotDpsTargetActiveTrigger : public Trigger
{
public:
    NotDpsTargetActiveTrigger(PlayerbotAI* botAI) : Trigger(botAI, "not dps target active") {}

    bool IsActive() override;
};

/// Another enemy is a better target for spells on an area.
class NotDpsAoeTargetActiveTrigger : public Trigger
{
public:
    NotDpsAoeTargetActiveTrigger(PlayerbotAI* botAI) : Trigger(botAI, "not dps aoe target active") {}

    bool IsActive() override;
};

/// More enemies could join the fight.
class PossibleAddsTrigger : public Trigger
{
public:
    PossibleAddsTrigger(PlayerbotAI* botAI) : Trigger(botAI, "possible adds") {}

    bool IsActive() override;
};

/// An engineer sees a cast that a grenade can stop.
class GrenadeInterruptTrigger : public Trigger
{
public:
    GrenadeInterruptTrigger(PlayerbotAI* botAI) : Trigger(botAI, "grenade interrupt", 1) {}

    bool IsActive() override;
};

/// The bot is stunned, afraid, rooted or confused.
class LossOfControlTrigger : public Trigger
{
public:
    LossOfControlTrigger(PlayerbotAI* botAI) : Trigger(botAI, "loss of control", 1) {}

    bool IsActive() override;
};

/// Not a root and not a short stun: the trinket against it is ready only every two minutes.
class LongLossOfControlTrigger : public Trigger
{
public:
    LongLossOfControlTrigger(PlayerbotAI* botAI) : Trigger(botAI, "long loss of control", 1) {}
    bool IsActive() override;
};

/// The bot is afraid, charmed or asleep.
class FearCharmSleepTrigger : public Trigger
{
public:
    FearCharmSleepTrigger(PlayerbotAI* botAI) : Trigger(botAI, "fear charm sleep", 1) {}

    bool IsActive() override;
};

/// Hurt, and beside the corpse of a humanoid or an undead.
class CannibalizeTrigger : public Trigger
{
public:
    CannibalizeTrigger(PlayerbotAI* botAI) : Trigger(botAI, "cannibalize", 1) {}

    bool IsActive() override;
};

/// The bot is afraid, asleep or sapped.
class FearSleepSapTrigger : public Trigger
{
public:
    FearSleepSapTrigger(PlayerbotAI* botAI) : Trigger(botAI, "fear sleep sap", 1) {}

    bool IsActive() override;
};

/// The bot has a poison, a disease or a bleeding wound.
class PoisonDiseaseBleedTrigger : public Trigger
{
public:
    PoisonDiseaseBleedTrigger(PlayerbotAI* botAI) : Trigger(botAI, "poison disease bleed", 1) {}

    bool IsActive() override;
};

/// Something slows or holds the bot.
class MovementImpairedTrigger : public Trigger
{
public:
    MovementImpairedTrigger(PlayerbotAI* botAI) : Trigger(botAI, "movement impaired", 1) {}

    bool IsActive() override;
};

/// The bot has the item that this spell needs.
class HasItemForSpellTrigger : public Trigger
{
public:
    HasItemForSpellTrigger(PlayerbotAI* botAI, std::string const spell) : Trigger(botAI, spell) {}

    bool IsActive() override;
};

/// The bot has another enemy than before.
class TargetChangedTrigger : public Trigger
{
public:
    TargetChangedTrigger(PlayerbotAI* botAI) : Trigger(botAI, "target changed") {}

    bool IsActive() override;
};

/// An enemy healer casts something that the bot can interrupt.
class InterruptEnemyHealerTrigger : public SpellTrigger
{
public:
    InterruptEnemyHealerTrigger(PlayerbotAI* botAI, std::string const spell) : SpellTrigger(botAI, spell) {}

    Value<Unit*>* GetTargetValue() override;
    std::string const getName() override { return spell + " on enemy healer"; }
};

/// The manager of the random bots should look at this bot.
class RandomBotUpdateTrigger : public RandomTrigger
{
public:
    RandomBotUpdateTrigger(PlayerbotAI* botAI) : RandomTrigger(botAI, "random bot update", 30 * 1000) {}

    bool IsActive() override;
};

/// A player came near that the bot has not greeted yet.
class NewPlayerNearbyTrigger : public Trigger
{
public:
    NewPlayerNearbyTrigger(PlayerbotAI* botAI) : Trigger(botAI, "new player nearby", 10 * IN_MILLISECONDS) {}

    bool IsActive() override;
};

/// The bot stands inside somebody else.
class CollisionTrigger : public Trigger
{
public:
    CollisionTrigger(PlayerbotAI* botAI) : Trigger(botAI, "collision", 5 * IN_MILLISECONDS) {}

    bool IsActive() override;
};

/// The bot stands at one place for this long.
class StayTimeTrigger : public Trigger
{
public:
    StayTimeTrigger(PlayerbotAI* botAI, uint32 delay, std::string const name)
        : Trigger(botAI, name, 5 * IN_MILLISECONDS), delay(delay)
    {
    }

    bool IsActive() override;

private:
    uint32 delay;
};

/// The bot stands at one place for so long that it can sit down.
class SitTrigger : public StayTimeTrigger
{
public:
    SitTrigger(PlayerbotAI* botAI) : StayTimeTrigger(botAI, sPlayerbotAIConfig.SitDelay, "sit") {}
};

/// The bot is too far from the place where it should stay.
class ReturnToStayPositionTrigger : public Trigger
{
public:
    ReturnToStayPositionTrigger(PlayerbotAI* botAI) : Trigger(botAI, "return to stay position", 2) {}

    virtual bool IsActive() override;
};

/// The bot stands at one place for so long that it should go back.
class ReturnTrigger : public StayTimeTrigger
{
public:
    ReturnTrigger(PlayerbotAI* botAI) : StayTimeTrigger(botAI, sPlayerbotAIConfig.ReturnDelay, "return") {}
};

/// Somebody in the group needs an item that the bot has.
class GiveItemTrigger : public Trigger
{
public:
    GiveItemTrigger(PlayerbotAI* botAI, std::string const name, std::string const item)
        : Trigger(botAI, name, 2 * IN_MILLISECONDS), item(item)
    {
    }

    bool IsActive() override;

protected:
    std::string const item;
};

/// Somebody in the group has no food, and the bot has some.
class GiveFoodTrigger : public GiveItemTrigger
{
public:
    GiveFoodTrigger(PlayerbotAI* botAI) : GiveItemTrigger(botAI, "give food", "conjured food") {}

    bool IsActive() override;
};

/// Somebody in the group has nothing to drink, and the bot has some.
class GiveWaterTrigger : public GiveItemTrigger
{
public:
    GiveWaterTrigger(PlayerbotAI* botAI) : GiveItemTrigger(botAI, "give water", "conjured water") {}

    bool IsActive() override;
};

/// The bot rides.
class IsMountedTrigger : public Trigger
{
public:
    IsMountedTrigger(PlayerbotAI* botAI) : Trigger(botAI, "mounted", 1) {}

    bool IsActive() override;
};

/// A dead bot should go to the spirit healer.
class ShouldSpiritHealerTrigger : public Trigger
{
public:
    ShouldSpiritHealerTrigger(PlayerbotAI* botAI) : Trigger(botAI, "should spirit healer", 1 * IN_MILLISECONDS) {}

    bool IsActive() override;
};

/// The ghost is near enough to its body.
class CorpseNearTrigger : public Trigger
{
public:
    CorpseNearTrigger(PlayerbotAI* botAI) : Trigger(botAI, "corpse near", 1 * IN_MILLISECONDS) {}

    bool IsActive() override;
};

/// The bot falls down deep.
class IsFallingFarTrigger : public Trigger
{
public:
    IsFallingFarTrigger(PlayerbotAI* botAI) : Trigger(botAI, "falling far", 10 * IN_MILLISECONDS) {}

    bool IsActive() override;
};

/// In a fire, or in the ring of a cast, and the next action would wait for the end of the cast of the bot.
class AreaDebuffDuringCastTrigger : public Trigger
{
public:
    AreaDebuffDuringCastTrigger(PlayerbotAI* botAI) : Trigger(botAI, "area debuff during cast") {}
    bool IsActive() override;
};

/// The same for a healthstone and a potion.
class CriticalHealthDuringCastTrigger : public Trigger
{
public:
    CriticalHealthDuringCastTrigger(PlayerbotAI* botAI) : Trigger(botAI, "critical health during cast") {}
    bool IsActive() override;
};

/// The main tank does not have this buff.
class BuffOnMainTankTrigger : public BuffTrigger
{
public:
    BuffOnMainTankTrigger(PlayerbotAI* botAI, std::string spell, bool checkIsOwner = false, int checkInterval = 1)
        : BuffTrigger(botAI, spell, checkInterval, checkIsOwner)
    {
    }

public:
    virtual Value<Unit*>* GetTargetValue();
};

/// A dead bot can bring itself back to life.
class SelfResurrectTrigger : public Trigger
{
public:
    SelfResurrectTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can self resurrect") {}

    bool IsActive() override { return !bot->IsAlive() && bot->GetUInt32Value(PLAYER_SELF_RES_SPELL); }
};

/// Somebody offers to bring the bot back to life.
class ResurrectPendingTrigger : public Trigger
{
public:
    ResurrectPendingTrigger(PlayerbotAI* botAI) : Trigger(botAI, "resurrect request pending") {}

    bool IsActive() override { return bot->isResurrectRequested(); }
};

/// The player chose a member for a spell: "boost target", "revive target" or "buff target".
class SpellForChosenMemberTrigger : public Trigger
{
public:
    SpellForChosenMemberTrigger(PlayerbotAI* botAI) : Trigger(botAI, "spell for chosen member") {}

    bool IsActive() override;
};

/// The bot has another pet than before.
class NewPetTrigger : public Trigger
{
public:
    NewPetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "new pet"), lastPetGuid(ObjectGuid::Empty), triggered(false) {}

    bool IsActive() override;

private:
    ObjectGuid lastPetGuid;
    bool triggered;
};

/// A player asked for new buffs.
class ForceRebuffPendingTrigger : public Trigger
{
public:
    ForceRebuffPendingTrigger(PlayerbotAI* botAI) : Trigger(botAI, "force rebuff pending") {}

    bool IsActive() override;
};

#endif
