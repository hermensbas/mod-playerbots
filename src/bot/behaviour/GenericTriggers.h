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
    /// `amount`: how much it must be.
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
    /// The trigger "high mana" of a bot.
    HighManaTrigger(PlayerbotAI* botAI) : Trigger(botAI, "high mana") {}

    /// Yes when it is below the value.
    bool IsActive() override;
};

/// The mana is above the value HighMana.
class EnoughManaTrigger : public Trigger
{
public:
    /// The trigger "enough mana" of a bot.
    EnoughManaTrigger(PlayerbotAI* botAI) : Trigger(botAI, "enough mana") {}

    /// Yes when it is above the value.
    bool IsActive() override;
};

/// The bot has at least this much rage.
class RageAvailable : public StatAvailable
{
public:
    /// `amount`: how much rage it must be.
    RageAvailable(PlayerbotAI* botAI, int32 amount) : StatAvailable(botAI, amount, "rage available") {}

    /// Yes with enough rage.
    bool IsActive() override;
};

/// The bot has at least 20 rage.
class LightRageAvailableTrigger : public RageAvailable
{
public:
    /// For one bot.
    LightRageAvailableTrigger(PlayerbotAI* botAI) : RageAvailable(botAI, 20) {}
};

/// The bot has at least 40 rage.
class MediumRageAvailableTrigger : public RageAvailable
{
public:
    /// For one bot.
    MediumRageAvailableTrigger(PlayerbotAI* botAI) : RageAvailable(botAI, 40) {}
};

/// The bot has at least 60 rage.
class HighRageAvailableTrigger : public RageAvailable
{
public:
    /// For one bot.
    HighRageAvailableTrigger(PlayerbotAI* botAI) : RageAvailable(botAI, 60) {}
};

/// The bot has at least this much energy.
class EnergyAvailable : public StatAvailable
{
public:
    /// `amount`: how much energy it must be.
    EnergyAvailable(PlayerbotAI* botAI, int32 amount) : StatAvailable(botAI, amount, "energy available") {}

    /// Yes with enough energy.
    bool IsActive() override;
};

/// The bot has at least 40 energy.
class MediumEnergyAvailableTrigger : public EnergyAvailable
{
public:
    /// For one bot.
    MediumEnergyAvailableTrigger(PlayerbotAI* botAI) : EnergyAvailable(botAI, 40) {}
};

/// The bot has at least 60 energy.
class HighEnergyAvailableTrigger : public EnergyAvailable
{
public:
    /// For one bot.
    HighEnergyAvailableTrigger(PlayerbotAI* botAI) : EnergyAvailable(botAI, 60) {}
};

/// The bot has at least this many combo points on its enemy.
class ComboPointsAvailableTrigger : public StatAvailable
{
public:
    /// `amount`: how many points it must be.
    ComboPointsAvailableTrigger(PlayerbotAI* botAI, int32 amount = 5)
        : StatAvailable(botAI, amount, "combo points available")
    {
    }

    /// Yes with enough points.
    bool IsActive() override;
};

/// There are enough combo points, and the enemy dies soon.
class TargetWithComboPointsLowerHealTrigger : public ComboPointsAvailableTrigger
{
public:
    /// `combo_point`: how many points it must be. `lifeTime`: in how many seconds the enemy dies.
    TargetWithComboPointsLowerHealTrigger(PlayerbotAI* botAI, int32 combo_point = 5, float lifeTime = 8.0f)
        : ComboPointsAvailableTrigger(botAI, combo_point), lifeTime(lifeTime)
    {
    }
    /// Yes with enough points, and an enemy that will be dead by then.
    bool IsActive() override;

private:
    float lifeTime;
};

/// The bot has fewer combo points than this on its enemy.
class ComboPointsNotFullTrigger : public StatAvailable
{
public:
    /// `amount`: the points that are still too few.
    ComboPointsNotFullTrigger(PlayerbotAI* botAI, int32 amount = 5, std::string const name = "combo points not full")
        : StatAvailable(botAI, amount, name)
    {
    }

    /// Yes as long as there are fewer.
    bool IsActive() override;
};

/// The creature that the bot fights attacks somebody else.
class LoseAggroTrigger : public Trigger
{
public:
    /// The trigger "lose aggro" of a bot.
    LoseAggroTrigger(PlayerbotAI* botAI) : Trigger(botAI, "lose aggro") {}

    /// Yes when the creature attacks somebody else. No for a player.
    bool IsActive() override;
};

/// The enemy attacks the bot.
class HasAggroTrigger : public Trigger
{
public:
    /// The trigger "have aggro" of a bot.
    HasAggroTrigger(PlayerbotAI* botAI) : Trigger(botAI, "have aggro") {}

    /// Yes when the enemy attacks the bot.
    bool IsActive() override;
};

/// The base for triggers about one spell: there is a target for it.
class SpellTrigger : public Trigger
{
public:
    /// `spell`: the name of the spell. `checkInterval`: the time between two checks.
    SpellTrigger(PlayerbotAI* botAI, std::string const spell, int32 checkInterval = 1)
        : Trigger(botAI, spell, checkInterval), spell(spell)
    {
    }

    /// Its target is the value "current target".
    std::string const GetTargetName() override { return "current target"; }
    /// The name of the spell.
    std::string const getName() override { return spell; }
    /// Yes when there is somebody for the spell.
    bool IsActive() override;

protected:
    std::string spell;
};

/// The bot can cast this spell on its target now.
class SpellCanBeCastTrigger : public SpellTrigger
{
public:
    /// For the spell with this name.
    SpellCanBeCastTrigger(PlayerbotAI* botAI, std::string const spell) : SpellTrigger(botAI, spell) {}

    /// Yes when the core would allow the cast.
    bool IsActive() override;
};

/// This spell is ready: it has no cooldown.
class SpellNoCooldownTrigger : public SpellTrigger
{
public:
    /// For the spell with this name.
    SpellNoCooldownTrigger(PlayerbotAI* botAI, std::string const spell) : SpellTrigger(botAI, spell) {}

    /// Yes when the bot knows the spell and it is ready.
    bool IsActive() override;
};

/// This spell is not ready: it has a cooldown.
class SpellCooldownTrigger : public SpellTrigger
{
public:
    /// For the spell with this name.
    SpellCooldownTrigger(PlayerbotAI* botAI, std::string const spell) : SpellTrigger(botAI, spell) {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes when the bot knows the spell and it is not ready.
    bool IsActive() override;
};

/// The enemy casts something that the bot can interrupt.
class InterruptSpellTrigger : public SpellTrigger
{
public:
    /// For the spell with this name.
    InterruptSpellTrigger(PlayerbotAI* botAI, std::string const spell) : SpellTrigger(botAI, spell) {}

    /// Yes when the target casts something that this spell can stop.
    bool IsActive() override;
};

/// For a spell that only reaches the enemies around the bot.
class NearInterruptSpellTrigger : public InterruptSpellTrigger
{
public:
    /// For the spell with this name.
    NearInterruptSpellTrigger(PlayerbotAI* botAI, std::string const spell) : InterruptSpellTrigger(botAI, spell) {}

    /// Yes when the target is near enough, and casts something that this spell can stop.
    bool IsActive() override;
};

/// An enemy casts a spell at the bot that this spell can stop.
class DeflectSpellTrigger : public SpellTrigger
{
public:
    /// For the spell with this name.
    DeflectSpellTrigger(PlayerbotAI* botAI, std::string const spell) : SpellTrigger(botAI, spell) {}

    /// Yes when the target casts at the bot, with a magic that this spell stops.
    bool IsActive() override;
};

/// At least this many enemies fight against the group.
class AttackerCountTrigger : public Trigger
{
public:
    /// `amount`: how many enemies. `distance`: how far around the bot.
    AttackerCountTrigger(PlayerbotAI* botAI, int32 amount, float distance = sPlayerbotAIConfig.SightDistance)
        : Trigger(botAI), amount(amount), distance(distance)
    {
    }

    /// Yes with enough enemies.
    bool IsActive() override;
    /// Its name: "attacker count".
    std::string const getName() override { return "attacker count"; }

protected:
    int32 amount;
    float distance;
};

/// At least this many enemies attack the bot itself.
class MyAttackerCountTrigger : public AttackerCountTrigger
{
public:
    /// `amount`: how many enemies.
    MyAttackerCountTrigger(PlayerbotAI* botAI, int32 amount) : AttackerCountTrigger(botAI, amount) {}

    /// Yes in a fight with enough enemies on the bot itself.
    bool IsActive() override;
    /// Its name: "my attacker count".
    std::string const getName() override { return "my attacker count"; }
};

/// Somebody attacks the bot itself.
class BeingAttackedTrigger : public MyAttackerCountTrigger
{
public:
    /// For one bot.
    BeingAttackedTrigger(PlayerbotAI* botAI) : MyAttackerCountTrigger(botAI, 1) {}
    /// Its name: "being attacked".
    std::string const getName() override { return "being attacked"; }
};

/// There is a main tank, but two enemies attack the bot, or it has nearly as much threat as the tank.
class MediumThreatTrigger : public MyAttackerCountTrigger
{
public:
    /// For one bot.
    MediumThreatTrigger(PlayerbotAI* botAI) : MyAttackerCountTrigger(botAI, 2) {}
    /// Yes when the bot should make less threat.
    bool IsActive() override;
};

/// The main tank has too little threat on the enemy.
class LowTankThreatTrigger : public Trigger
{
public:
    /// The trigger "low tank threat" of a bot.
    LowTankThreatTrigger(PlayerbotAI* botAI) : Trigger(botAI, "low tank threat") {}
    /// Yes when the tank has no threat, or the bot more than half as much.
    bool IsActive() override;
};

/// At least this many enemies stand together, so a spell for an area is worth it.
class AoeTrigger : public AttackerCountTrigger
{
public:
    /// `hurts`: the attack does damage, so it is not for a place next to an enemy that somebody put to sleep.
    AoeTrigger(PlayerbotAI* botAI, int32 amount = 3, float range = 15.0f, bool hurts = true)
        : AttackerCountTrigger(botAI, amount), range(range), _hurts(hurts)
    {
    }

    /// Yes with enough enemies, and nobody among them who should stay asleep.
    bool IsActive() override;
    /// Its name: "aoe".
    std::string const getName() override { return "aoe"; }

private:
    float range;
    bool _hurts;
};

/// The bot has no food.
class NoFoodTrigger : public Trigger
{
public:
    /// The trigger "no food trigger" of a bot.
    NoFoodTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no food trigger") {}

    /// Yes when it needs some and has none.
    bool IsActive() override;
};

/// The bot has nothing to drink.
class NoDrinkTrigger : public Trigger
{
public:
    /// The trigger "no drink trigger" of a bot.
    NoDrinkTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no drink trigger") {}

    /// Yes when it needs some and has none.
    bool IsActive() override;
};

/// At least two enemies stand together.
class LightAoeTrigger : public AoeTrigger
{
public:
    /// For one bot.
    LightAoeTrigger(PlayerbotAI* botAI) : AoeTrigger(botAI, 2, 8.0f) {}
};

/// At least three enemies stand together.
class MediumAoeTrigger : public AoeTrigger
{
public:
    /// For one bot.
    MediumAoeTrigger(PlayerbotAI* botAI) : AoeTrigger(botAI, 3, 8.0f) {}
};

/// Only for the roar or shout of a tank, which hurts nobody.
class HighAoeTrigger : public AoeTrigger
{
public:
    /// For one bot.
    HighAoeTrigger(PlayerbotAI* botAI) : AoeTrigger(botAI, 4, 8.0f, /*hurts*/ false) {}
};

/// Enemies around the bot, and not around its target.
class MeleeMediumAoeTrigger : public Trigger
{
public:
    /// The trigger "melee medium aoe" of a bot.
    MeleeMediumAoeTrigger(PlayerbotAI* botAI) : Trigger(botAI, "melee medium aoe") {}

    /// Yes with three or more around it, and nobody among them who should stay asleep.
    bool IsActive() override;
};

/// The bot does not have this buff, or it ends soon.
class BuffTrigger : public SpellTrigger
{
public:
    /// `checkIsOwner`: only one of the bot counts. `beforeDuration`: renew it this long before it ends, in
    /// milliseconds.
    BuffTrigger(PlayerbotAI* botAI, std::string const spell, int32 checkInterval = 1, bool checkIsOwner = false,
                bool checkDuration = false, uint32 beforeDuration = 0)
        : SpellTrigger(botAI, spell, checkInterval)
    {
        this->checkIsOwner = checkIsOwner;
        this->checkDuration = checkDuration;
        this->beforeDuration = beforeDuration;
    }

public:
    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes: its spell is a buff.
    bool IsBuffTrigger() override { return true; }
    /// Yes when the buff is gone, or ends soon.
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
    /// `spell`: the name of the buff.
    HighestBuffTrigger(PlayerbotAI* botAI, std::string const& spell) : BuffTrigger(botAI, spell) {}
    /// Yes when the buff is gone, and there is no stronger one.
    bool IsActive() override;
};

/// Somebody in the group does not have this buff.
class BuffOnPartyTrigger : public BuffTrigger
{
public:
    /// `spell`: the name of the buff.
    BuffOnPartyTrigger(PlayerbotAI* botAI, std::string const spell, int32 checkInterval = 1)
        : BuffTrigger(botAI, spell, checkInterval)
    {
    }

    /// Its target is the value "party member without aura".
    Value<Unit*>* GetTargetValue() override;
    /// Yes when somebody needs it. Waits a moment for those who just came into the world.
    bool IsActive() override;
    /// The name of the spell and " on party".
    std::string const getName() override { return spell + " on party"; }
};

/// Somebody in the group needs protection.
class ProtectPartyMemberTrigger : public Trigger
{
public:
    /// The trigger "protect party member" of a bot.
    ProtectPartyMemberTrigger(PlayerbotAI* botAI) : Trigger(botAI, "protect party member") {}

    /// Its target is the value "party member to protect".
    std::string const GetTargetName() override { return "party member to protect"; }
    /// Yes when there is such a member.
    bool IsActive() override;
};

/// The bot has no target, and somebody attacks it.
class NoAttackersTrigger : public Trigger
{
public:
    /// The trigger "no attackers" of a bot.
    NoAttackersTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no attackers") {}

    /// Yes when it has no target and is attacked.
    bool IsActive() override;
};

/// The bot has no enemy to fight.
class NoTargetTrigger : public Trigger
{
public:
    /// The trigger "no target" of a bot.
    NoTargetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no target") {}

    /// Yes when it has no target, or a bad one, and is not busy with something else.
    bool IsActive() override;
};

/// The enemy of the bot is dead, gone or not allowed.
class InvalidTargetTrigger : public Trigger
{
public:
    /// The trigger "invalid target" of a bot.
    InvalidTargetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "invalid target") {}

    /// Yes when the target is no use any more, or the bot does not reach it.
    bool IsActive() override;
};

/// The enemy does not have this debuff, and lives long enough for it.
class DebuffTrigger : public BuffTrigger
{
public:
    /// `needLifeTime`: how many seconds the enemy must still live. `beforeDuration`: renew it this long before it ends,
    /// in milliseconds.
    DebuffTrigger(PlayerbotAI* botAI, std::string const spell, int32 checkInterval = 1, bool checkIsOwner = false,
                  float needLifeTime = 8.0f, uint32 beforeDuration = 0)
        : BuffTrigger(botAI, spell, checkInterval, checkIsOwner, false, beforeDuration), needLifeTime(needLifeTime)
    {
    }

    /// Its target is the value "current target".
    std::string const GetTargetName() override { return "current target"; }
    /// Yes: its spell is for an enemy.
    bool IsDebuffTrigger() override { return true; }
    /// Yes when the debuff is gone, and the enemy lives long enough.
    bool IsActive() override;

protected:
    float needLifeTime;
};

/// A boss does not have this debuff.
class DebuffOnBossTrigger : public DebuffTrigger
{
public:
    /// `spell`: the name of the debuff.
    DebuffOnBossTrigger(PlayerbotAI* botAI, std::string const spell, int32 checkInterval = 1, bool checkIsOwner = false)
        : DebuffTrigger(botAI, spell, checkInterval, checkIsOwner)
    {
    }
    /// Yes when the debuff is gone from a boss.
    bool IsActive() override;
};

/// One of the attackers does not have this debuff.
class DebuffOnAttackerTrigger : public DebuffTrigger
{
public:
    /// `spell`: the name of the debuff. `needLifeTime`: how many seconds the enemy must still live.
    DebuffOnAttackerTrigger(PlayerbotAI* botAI, std::string const spell, bool checkIsOwner = true,
                            float needLifeTime = 8.0f)
        : DebuffTrigger(botAI, spell, 1, checkIsOwner, needLifeTime)
    {
    }

    /// Yes when an attacker needs it. For a healer only when it has time to attack.
    bool IsActive() override;
    /// Its target is the value "attacker without aura".
    Value<Unit*>* GetTargetValue() override;
    /// The name of the spell and " on attacker".
    std::string const getName() override { return spell + " on attacker"; }
};

/// One of the attackers near the bot does not have this debuff.
class DebuffOnMeleeAttackerTrigger : public DebuffTrigger
{
public:
    /// `spell`: the name of the debuff. `needLifeTime`: how many seconds the enemy must still live.
    DebuffOnMeleeAttackerTrigger(PlayerbotAI* botAI, std::string const spell, bool checkIsOwner = true,
                                 float needLifeTime = 8.0f)
        : DebuffTrigger(botAI, spell, 1, checkIsOwner, needLifeTime)
    {
    }

    /// Its target is the value "melee attacker without aura".
    Value<Unit*>* GetTargetValue() override;
    /// The name of the spell and " on attacker".
    std::string const getName() override { return spell + " on attacker"; }
};

/// The fight is hard enough for this strong buff, or the enemy is a player.
class BoostTrigger : public BuffTrigger
{
public:
    /// `balance`: how strong the group is against its enemies, in %. Below it the fight is hard.
    BoostTrigger(PlayerbotAI* botAI, std::string const spell, float balance = 50.f)
        : BuffTrigger(botAI, spell, 1), balance(balance)
    {
    }

    /// Yes when the buff is gone, and the fight is hard or against a player.
    bool IsActive() override;

protected:
    float balance;
};

/// The fight is hard, or the enemy is a player: time for everything that makes the bot stronger.
class GenericBoostTrigger : public Trigger
{
public:
    /// `balance`: how strong the group is against its enemies, in %. Below it the fight is hard.
    GenericBoostTrigger(PlayerbotAI* botAI, float balance = 50.f) : Trigger(botAI, "generic boost", 1), balance(balance)
    {
    }

    /// Yes when the fight is hard or against a player.
    bool IsActive() override;

protected:
    float balance;
};

/// A healer has time to fight along.
class HealerShouldAttackTrigger : public Trigger
{
public:
    /// The trigger "healer should attack" of a bot.
    HealerShouldAttackTrigger(PlayerbotAI* botAI) : Trigger(botAI, "healer should attack", 1) {}

    /// Yes when nobody needs a heal, and there is enough mana.
    bool IsActive() override;
};

/// Now and then, by chance.
class RandomTrigger : public Trigger
{
public:
    /// `probability`: once in so many checks.
    RandomTrigger(PlayerbotAI* botAI, std::string const name, int32 probability = 7);

    /// Yes by chance, and not twice in a short time.
    bool IsActive() override;

protected:
    int32 probability;
    uint32 lastCheck;
};

/// Both triggers are true.
class AndTrigger : public Trigger
{
public:
    /// Takes both triggers, and frees them later.
    AndTrigger(PlayerbotAI* botAI, Trigger* ls, Trigger* rs) : Trigger(botAI), ls(ls), rs(rs) {}
    /// Frees both triggers.
    virtual ~AndTrigger()
    {
        delete ls;
        delete rs;
    }

    /// Yes when both say yes.
    bool IsActive() override;
    /// Both names with " and " between them.
    std::string const getName() override;

protected:
    Trigger* ls;
    Trigger* rs;
};

/// Both triggers are true, found by their names.
class TwoTriggers : public Trigger
{
public:
    /// The names of both triggers.
    explicit TwoTriggers(PlayerbotAI* botAI, std::string name1 = "", std::string name2 = "") : Trigger(botAI)
    {
        this->name1 = std::move(name1);
        this->name2 = std::move(name2);
    }
    /// Yes when both are there and say yes.
    bool IsActive() override;
    /// Both names with " and " between them.
    std::string const getName() override;

protected:
    std::string name1;
    std::string name2;
};

/// An enemy should be slowed down, and is not yet.
class SnareTargetTrigger : public DebuffTrigger
{
public:
    /// For the spell with this name.
    SnareTargetTrigger(PlayerbotAI* botAI, std::string const spell) : DebuffTrigger(botAI, spell) {}

    /// Yes when the target is not slow yet. A creature must also live long enough.
    bool IsActive() override;
    /// Its target is the value "snare target".
    Value<Unit*>* GetTargetValue() override;
    /// The name of the spell and " on snare target".
    std::string const getName() override { return spell + " on snare target"; }
};

/// Only for an enemy player. Against a creature the spell would take the place of a better one.
class SnarePlayerTrigger : public SnareTargetTrigger
{
public:
    /// For the spell with this name.
    SnarePlayerTrigger(PlayerbotAI* botAI, std::string const spell) : SnareTargetTrigger(botAI, spell) {}

    /// Yes when the target is a player who is not slow yet.
    bool IsActive() override;
};

/// Almost dead, without mana for a way out, and the enemies have more health left than the bot.
class PanicTrigger : public Trigger
{
public:
    /// The trigger "panic" of a bot.
    PanicTrigger(PlayerbotAI* botAI) : Trigger(botAI, "panic") {}

    /// Yes when the bot would lose the fight. Not in a raid.
    bool IsActive() override;
};

/// The enemies that attack the bot are more than two times as strong as the bot and the players next to it.
class OutnumberedTrigger : public Trigger
{
public:
    /// The trigger "outnumbered" of a bot.
    OutnumberedTrigger(PlayerbotAI* botAI) : Trigger(botAI, "outnumbered") {}

    /// Yes when the enemies are too strong. Not in a dungeon, a raid or with a player.
    bool IsActive() override;
};

/// The mana is below the value LowMana.
class LowManaTrigger : public Trigger
{
public:
    /// The trigger "low mana" of a bot.
    LowManaTrigger(PlayerbotAI* botAI) : Trigger(botAI, "low mana") {}

    /// Yes when it is below the value.
    bool IsActive() override;
};

/// The mana is below the value MediumMana.
class MediumManaTrigger : public Trigger
{
public:
    /// The trigger "medium mana" of a bot.
    MediumManaTrigger(PlayerbotAI* botAI) : Trigger(botAI, "medium mana") {}

    /// Yes when it is below the value.
    bool IsActive() override;
};

/// The bot has less energy than this.
class LowEnergyTrigger : public Trigger
{
public:
    /// `threshold`: the energy that is too little.
    LowEnergyTrigger(PlayerbotAI* botAI, uint8 threshold = 30) : Trigger(botAI, "low energy"), threshold(threshold) {}

    /// Yes when there is less.
    bool IsActive() override;

private:
    uint8 threshold;
};

/// The bot has no pet, and does not ride.
class NoPetTrigger : public Trigger
{
public:
    /// The trigger "no pet" of a bot.
    NoPetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no pet", 5 * IN_MILLISECONDS) {}

    /// Yes without a pet or another helper, when its player did not send the pet away.
    virtual bool IsActive() override;
};

/// The bot has a pet, and does not ride.
class HasPetTrigger : public Trigger
{
public:
    /// The trigger "has pet" of a bot.
    HasPetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "has pet", 5 * IN_MILLISECONDS) {}

    /// Yes with a pet, when it does not ride.
    virtual bool IsActive() override;
};

/// The pet does not attack the enemy of the bot yet.
class PetAttackTrigger : public Trigger
{
public:
    /// The trigger "pet attack" of a bot.
    PetAttackTrigger(PlayerbotAI* botAI) : Trigger(botAI, "pet attack") {}

    /// Yes when the pet should attack another one. In a dungeon only after the fight began.
    virtual bool IsActive() override;
};

/// The bot has fewer of this item than it should.
class ItemCountTrigger : public Trigger
{
public:
    /// `count`: how many it should have. `interval`: the time between two checks, in milliseconds.
    ItemCountTrigger(PlayerbotAI* botAI, std::string const item, int32 count, int32 interval = 30 * IN_MILLISECONDS)
        : Trigger(botAI, item, interval), item(item), count(count)
    {
    }

    /// Yes when there are fewer.
    bool IsActive() override;
    /// Its name: "item count".
    std::string const getName() override { return "item count"; }

protected:
    std::string const item;
    int32 count;
};

/// The bot has no ammunition that it can use.
class AmmoCountTrigger : public ItemCountTrigger
{
public:
    /// `interval`: the time between two checks, in milliseconds.
    AmmoCountTrigger(PlayerbotAI* botAI, std::string const item, uint32 count = 1,
                     int32 interval = 30 * IN_MILLISECONDS)
        : ItemCountTrigger(botAI, item, count, interval)
    {
    }
    /// Yes when there is none for its weapon.
    bool IsActive() override;
};

/// A bow, crossbow or gun, and the ammunition in use does not fit or is gone. For the classes that shoot only to pull.
class WeaponWithoutAmmoTrigger : public Trigger
{
public:
    /// The trigger "weapon without ammo" of a bot.
    WeaponWithoutAmmoTrigger(PlayerbotAI* botAI) : Trigger(botAI, "weapon without ammo", 10 * IN_MILLISECONDS) {}
    /// Yes with such a weapon and nothing to shoot.
    bool IsActive() override;
};

/// The bot has this aura.
class HasAuraTrigger : public Trigger
{
public:
    /// `spell`: the name of the aura.
    HasAuraTrigger(PlayerbotAI* botAI, std::string const spell, int32 checkInterval = 1)
        : Trigger(botAI, spell, checkInterval)
    {
    }

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes when the aura is there.
    bool IsActive() override;
};

/// The bot has this aura with enough stacks.
class HasAuraStackTrigger : public Trigger
{
public:
    /// `stack`: how many stacks it must have.
    HasAuraStackTrigger(PlayerbotAI* botAI, std::string spell, int stack, int checkInterval = 1)
        : Trigger(botAI, spell, checkInterval), stack(stack)
    {
    }

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes when the aura has that many stacks.
    bool IsActive() override;

private:
    int stack;
};

/// The bot does not have this aura.
class HasNoAuraTrigger : public Trigger
{
public:
    /// For the spell with this name.
    HasNoAuraTrigger(PlayerbotAI* botAI, std::string const spell) : Trigger(botAI, spell) {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes when the aura is not there.
    bool IsActive() override;
};

/// Once a second.
class TimerTrigger : public Trigger
{
public:
    /// The trigger "timer" of a bot.
    TimerTrigger(PlayerbotAI* botAI) : Trigger(botAI, "timer"), lastCheck(0) {}

    /// Yes at the first check in a new second.
    bool IsActive() override;

private:
    time_t lastCheck;
};

/// To look for herbs, ore and skins. cmangos does it with "timer", each second.
class GatherTimerTrigger : public Trigger
{
public:
    /// The trigger "gather timer" of a bot.
    GatherTimerTrigger(PlayerbotAI* botAI) : Trigger(botAI, "gather timer") {}

    /// Yes every two seconds, with a player every second.
    bool IsActive() override;

private:
    uint32 _lastCheck = 0;
};

/// Once a minute, for battlegrounds.
class TimerBGTrigger : public Trigger
{
public:
    /// The trigger "timer bg" of a bot.
    TimerBGTrigger(PlayerbotAI* botAI) : Trigger(botAI, "timer bg"), lastCheck(0) {}

    /// Yes at the first check after a minute.
    bool IsActive() override;

private:
    time_t lastCheck;
};

/// An enemy attacks somebody else, and a tank should take it over.
class TankAssistTrigger : public NoAttackersTrigger
{
public:
    /// For one bot.
    TankAssistTrigger(PlayerbotAI* botAI) : NoAttackersTrigger(botAI) {}

    /// Yes when there is another enemy for a tank, and the bot has the one that it fights now.
    bool IsActive() override;
};

/// The bot stands behind its enemy.
class IsBehindTargetTrigger : public Trigger
{
public:
    /// The trigger "behind target" of a bot.
    IsBehindTargetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "behind target") {}

    /// Yes when it stands behind.
    bool IsActive() override;
};

/// The bot does not stand behind its enemy, and may move.
class IsNotBehindTargetTrigger : public Trigger
{
public:
    /// The trigger "is not behind target" of a bot.
    IsNotBehindTargetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "is not behind target") {}

    /// Yes when it stands anywhere else. Not with the strategy "stay".
    bool IsActive() override;
};

/// The bot does not look at its enemy.
class IsNotFacingTargetTrigger : public Trigger
{
public:
    /// The trigger "not facing target" of a bot.
    IsNotFacingTargetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "not facing target") {}

    /// Yes when it looks another way. Not while it runs or with the strategy "stay".
    bool IsActive() override;
};

/// There is an enemy that this spell should take out of the fight.
class HasCcTargetTrigger : public Trigger
{
public:
    /// The trigger with this name.
    HasCcTargetTrigger(PlayerbotAI* botAI, std::string const name) : Trigger(botAI, name) {}

    /// Yes when there is such an enemy, and no other one is held by this spell. A mark of the player comes first.
    bool IsActive() override;

protected:
    /// Is this enemy free for the spell, and the one with the mark?
    bool IsCcTargetFree(Unit* ccTarget, Unit* rtiCcTarget);
};

/// The bot stands still.
class NoMovementTrigger : public Trigger
{
public:
    /// The trigger with this name.
    NoMovementTrigger(PlayerbotAI* botAI, std::string const name) : Trigger(botAI, name) {}

    /// Yes when it does not move.
    bool IsActive() override;
};

/// There is no enemy near the bot.
class NoPossibleTargetsTrigger : public Trigger
{
public:
    /// The trigger "no possible targets" of a bot.
    NoPossibleTargetsTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no possible targets") {}

    /// Yes when nobody is near.
    bool IsActive() override;
};

/// Another enemy is a better target for a damage dealer.
class NotDpsTargetActiveTrigger : public Trigger
{
public:
    /// The trigger "not dps target active" of a bot.
    NotDpsTargetActiveTrigger(PlayerbotAI* botAI) : Trigger(botAI, "not dps target active") {}

    /// Yes when the best target is another one. An enemy player stays the target.
    bool IsActive() override;
};

/// Another enemy is a better target for spells on an area.
class NotDpsAoeTargetActiveTrigger : public Trigger
{
public:
    /// The trigger "not dps aoe target active" of a bot.
    NotDpsAoeTargetActiveTrigger(PlayerbotAI* botAI) : Trigger(botAI, "not dps aoe target active") {}

    /// Yes when the best target is another one. A player stays the target.
    bool IsActive() override;
};

/// More enemies could join the fight.
class PossibleAddsTrigger : public Trigger
{
public:
    /// The trigger "possible adds" of a bot.
    PossibleAddsTrigger(PlayerbotAI* botAI) : Trigger(botAI, "possible adds") {}

    /// Yes when more could come. Not during a pull.
    bool IsActive() override;
};

/// An engineer sees a cast that a grenade can stop.
class GrenadeInterruptTrigger : public Trigger
{
public:
    /// The trigger "grenade interrupt" of a bot.
    GrenadeInterruptTrigger(PlayerbotAI* botAI) : Trigger(botAI, "grenade interrupt", 1) {}

    /// Yes when the enemy casts and the bot knows engineering.
    bool IsActive() override;
};

/// The bot is stunned, afraid, rooted or confused.
class LossOfControlTrigger : public Trigger
{
public:
    /// The trigger "loss of control" of a bot.
    LossOfControlTrigger(PlayerbotAI* botAI) : Trigger(botAI, "loss of control", 1) {}

    /// Yes for each of them, and when somebody else controls it.
    bool IsActive() override;
};

/// Not a root and not a short stun: the trinket against it is ready only every two minutes.
class LongLossOfControlTrigger : public Trigger
{
public:
    /// The trigger "long loss of control" of a bot.
    LongLossOfControlTrigger(PlayerbotAI* botAI) : Trigger(botAI, "long loss of control", 1) {}
    /// Yes when it still takes three seconds or longer.
    bool IsActive() override;
};

/// The bot is afraid, charmed or asleep.
class FearCharmSleepTrigger : public Trigger
{
public:
    /// The trigger "fear charm sleep" of a bot.
    FearCharmSleepTrigger(PlayerbotAI* botAI) : Trigger(botAI, "fear charm sleep", 1) {}

    /// Yes for each of them.
    bool IsActive() override;
};

/// Hurt, and beside the corpse of a humanoid or an undead.
class CannibalizeTrigger : public Trigger
{
public:
    /// The trigger "cannibalize" of a bot.
    CannibalizeTrigger(PlayerbotAI* botAI) : Trigger(botAI, "cannibalize", 1) {}

    /// Yes when it lost health and such a body is near.
    bool IsActive() override;
};

/// The bot is afraid, asleep or sapped.
class FearSleepSapTrigger : public Trigger
{
public:
    /// The trigger "fear sleep sap" of a bot.
    FearSleepSapTrigger(PlayerbotAI* botAI) : Trigger(botAI, "fear sleep sap", 1) {}

    /// Yes for each of them.
    bool IsActive() override;
};

/// The bot has a poison, a disease or a bleeding wound.
class PoisonDiseaseBleedTrigger : public Trigger
{
public:
    /// The trigger "poison disease bleed" of a bot.
    PoisonDiseaseBleedTrigger(PlayerbotAI* botAI) : Trigger(botAI, "poison disease bleed", 1) {}

    /// Yes for each of them.
    bool IsActive() override;
};

/// Something slows or holds the bot.
class MovementImpairedTrigger : public Trigger
{
public:
    /// The trigger "movement impaired" of a bot.
    MovementImpairedTrigger(PlayerbotAI* botAI) : Trigger(botAI, "movement impaired", 1) {}

    /// Yes when it is slow or rooted. Not when it is only slow because it hides.
    bool IsActive() override;
};

/// The bot has the item that this spell needs.
class HasItemForSpellTrigger : public Trigger
{
public:
    /// For the spell with this name.
    HasItemForSpellTrigger(PlayerbotAI* botAI, std::string const spell) : Trigger(botAI, spell) {}

    /// Yes when it has the item.
    bool IsActive() override;
};

/// The bot has another enemy than before.
class TargetChangedTrigger : public Trigger
{
public:
    /// The trigger "target changed" of a bot.
    TargetChangedTrigger(PlayerbotAI* botAI) : Trigger(botAI, "target changed") {}

    /// Yes when the target is another one.
    bool IsActive() override;
};

/// An enemy healer casts something that the bot can interrupt.
class InterruptEnemyHealerTrigger : public SpellTrigger
{
public:
    /// For the spell with this name.
    InterruptEnemyHealerTrigger(PlayerbotAI* botAI, std::string const spell) : SpellTrigger(botAI, spell) {}

    /// Its target is the value "enemy healer target".
    Value<Unit*>* GetTargetValue() override;
    /// The name of the spell and " on enemy healer".
    std::string const getName() override { return spell + " on enemy healer"; }
};

/// The manager of the random bots should look at this bot.
class RandomBotUpdateTrigger : public RandomTrigger
{
public:
    /// The trigger "random bot update" of a bot.
    RandomBotUpdateTrigger(PlayerbotAI* botAI) : RandomTrigger(botAI, "random bot update", 30 * 1000) {}

    /// Yes now and then, when it is the time for it.
    bool IsActive() override;
};

/// A player came near that the bot has not greeted yet.
class NewPlayerNearbyTrigger : public Trigger
{
public:
    /// The trigger "new player nearby" of a bot.
    NewPlayerNearbyTrigger(PlayerbotAI* botAI) : Trigger(botAI, "new player nearby", 10 * IN_MILLISECONDS) {}

    /// Yes when there is such a player.
    bool IsActive() override;
};

/// The bot stands inside somebody else.
class CollisionTrigger : public Trigger
{
public:
    /// The trigger "collision" of a bot.
    CollisionTrigger(PlayerbotAI* botAI) : Trigger(botAI, "collision", 5 * IN_MILLISECONDS) {}

    /// Yes when it is too close to somebody.
    bool IsActive() override;
};

/// The bot stands at one place for this long.
class StayTimeTrigger : public Trigger
{
public:
    /// `delay`: how long, in milliseconds.
    StayTimeTrigger(PlayerbotAI* botAI, uint32 delay, std::string const name)
        : Trigger(botAI, name, 5 * IN_MILLISECONDS), delay(delay)
    {
    }

    /// Yes after two times this long.
    bool IsActive() override;

private:
    uint32 delay;
};

/// The bot stands at one place for so long that it can sit down.
class SitTrigger : public StayTimeTrigger
{
public:
    /// The trigger "sit" of a bot.
    SitTrigger(PlayerbotAI* botAI) : StayTimeTrigger(botAI, sPlayerbotAIConfig.SitDelay, "sit") {}
};

/// The bot is too far from the place where it should stay.
class ReturnToStayPositionTrigger : public Trigger
{
public:
    /// The trigger "return to stay position" of a bot.
    ReturnToStayPositionTrigger(PlayerbotAI* botAI) : Trigger(botAI, "return to stay position", 2) {}

    /// Yes when it is further away than the distance to follow.
    virtual bool IsActive() override;
};

/// The bot stands at one place for so long that it should go back.
class ReturnTrigger : public StayTimeTrigger
{
public:
    /// The trigger "return" of a bot.
    ReturnTrigger(PlayerbotAI* botAI) : StayTimeTrigger(botAI, sPlayerbotAIConfig.ReturnDelay, "return") {}
};

/// Somebody in the group needs an item that the bot has.
class GiveItemTrigger : public Trigger
{
public:
    /// `item`: which item, by its name or its kind.
    GiveItemTrigger(PlayerbotAI* botAI, std::string const name, std::string const item)
        : Trigger(botAI, name, 2 * IN_MILLISECONDS), item(item)
    {
    }

    /// Yes when somebody needs it and the bot has it.
    bool IsActive() override;

protected:
    std::string const item;
};

/// Somebody in the group has no food, and the bot has some.
class GiveFoodTrigger : public GiveItemTrigger
{
public:
    /// The trigger "give food" of a bot.
    GiveFoodTrigger(PlayerbotAI* botAI) : GiveItemTrigger(botAI, "give food", "conjured food") {}

    /// Yes when somebody needs it and the bot has it.
    bool IsActive() override;
};

/// Somebody in the group has nothing to drink, and the bot has some.
class GiveWaterTrigger : public GiveItemTrigger
{
public:
    /// The trigger "give water" of a bot.
    GiveWaterTrigger(PlayerbotAI* botAI) : GiveItemTrigger(botAI, "give water", "conjured water") {}

    /// Yes when somebody needs it and the bot has it.
    bool IsActive() override;
};

/// The bot rides.
class IsMountedTrigger : public Trigger
{
public:
    /// The trigger "mounted" of a bot.
    IsMountedTrigger(PlayerbotAI* botAI) : Trigger(botAI, "mounted", 1) {}

    /// Yes when it sits on a mount.
    bool IsActive() override;
};

/// A dead bot should go to the spirit healer.
class ShouldSpiritHealerTrigger : public Trigger
{
public:
    /// The trigger "should spirit healer" of a bot.
    ShouldSpiritHealerTrigger(PlayerbotAI* botAI) : Trigger(botAI, "should spirit healer", 1 * IN_MILLISECONDS) {}

    /// Yes when the way to its body is no use.
    bool IsActive() override;
};

/// The ghost is near enough to its body.
class CorpseNearTrigger : public Trigger
{
public:
    /// The trigger "corpse near" of a bot.
    CorpseNearTrigger(PlayerbotAI* botAI) : Trigger(botAI, "corpse near", 1 * IN_MILLISECONDS) {}

    /// Yes when it can come back to life from there.
    bool IsActive() override;
};

/// The bot falls down deep.
class IsFallingFarTrigger : public Trigger
{
public:
    /// The trigger "falling far" of a bot.
    IsFallingFarTrigger(PlayerbotAI* botAI) : Trigger(botAI, "falling far", 10 * IN_MILLISECONDS) {}

    /// Yes when it falls.
    bool IsActive() override;
};

/// In a fire, or in the ring of a cast, and the next action would wait for the end of the cast of the bot.
class AreaDebuffDuringCastTrigger : public Trigger
{
public:
    /// The trigger "area debuff during cast" of a bot.
    AreaDebuffDuringCastTrigger(PlayerbotAI* botAI) : Trigger(botAI, "area debuff during cast") {}
    /// Yes when the bot has to stop its cast and walk away.
    bool IsActive() override;
};

/// The same for a healthstone and a potion.
class CriticalHealthDuringCastTrigger : public Trigger
{
public:
    /// The trigger "critical health during cast" of a bot.
    CriticalHealthDuringCastTrigger(PlayerbotAI* botAI) : Trigger(botAI, "critical health during cast") {}
    /// Yes when its health is very low, it casts, and it has something to use.
    bool IsActive() override;
};

/// The main tank does not have this buff.
class BuffOnMainTankTrigger : public BuffTrigger
{
public:
    /// `spell`: the name of the buff. `checkIsOwner`: only one of the bot counts.
    BuffOnMainTankTrigger(PlayerbotAI* botAI, std::string spell, bool checkIsOwner = false, int checkInterval = 1)
        : BuffTrigger(botAI, spell, checkInterval, checkIsOwner)
    {
    }

public:
    /// The main tank.
    virtual Value<Unit*>* GetTargetValue();
};

/// A dead bot can bring itself back to life.
class SelfResurrectTrigger : public Trigger
{
public:
    /// The trigger "can self resurrect" of a bot.
    SelfResurrectTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can self resurrect") {}

    /// Yes when it is dead and has a soulstone or something like it.
    bool IsActive() override { return !bot->IsAlive() && bot->GetUInt32Value(PLAYER_SELF_RES_SPELL); }
};

/// Somebody offers to bring the bot back to life.
class ResurrectPendingTrigger : public Trigger
{
public:
    /// The trigger "resurrect request pending" of a bot.
    ResurrectPendingTrigger(PlayerbotAI* botAI) : Trigger(botAI, "resurrect request pending") {}

    /// Yes when there is an offer.
    bool IsActive() override { return bot->isResurrectRequested(); }
};

/// The player chose a member for a spell: "boost target", "revive target" or "buff target".
class SpellForChosenMemberTrigger : public Trigger
{
public:
    /// The trigger "spell for chosen member" of a bot.
    SpellForChosenMemberTrigger(PlayerbotAI* botAI) : Trigger(botAI, "spell for chosen member") {}

    /// Yes when there is a member and a spell for it.
    bool IsActive() override;
};

/// The bot has another pet than before.
class NewPetTrigger : public Trigger
{
public:
    /// The trigger "new pet" of a bot.
    NewPetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "new pet"), lastPetGuid(ObjectGuid::Empty), triggered(false) {}

    /// Yes once after each change of the pet.
    bool IsActive() override;

private:
    ObjectGuid lastPetGuid;
    bool triggered;
};

/// A player asked for new buffs.
class ForceRebuffPendingTrigger : public Trigger
{
public:
    /// The trigger "force rebuff pending" of a bot.
    ForceRebuffPendingTrigger(PlayerbotAI* botAI) : Trigger(botAI, "force rebuff pending") {}

    /// Yes until the new buffs are there.
    bool IsActive() override;
};

#endif
