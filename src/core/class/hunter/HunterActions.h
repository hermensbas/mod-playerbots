/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_HUNTERACTIONS_H
#define PLAYERBOTS_HUNTERACTIONS_H

#include "AiObject.h"
#include "Event.h"
#include "GenericSpellActions.h"
#include "Unit.h"

class PlayerbotAI;
class Unit;

// Buff and Out of Combat Spells

/// The bot casts Trueshot Aura on itself.
class CastTrueshotAuraAction : public CastBuffSpellAction
{
public:
    /// For the spell "trueshot aura".
    CastTrueshotAuraAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "trueshot aura") {}
};

/// The bot casts Aspect of the Dragonhawk on itself.
class CastAspectOfTheDragonhawkAction : public CastBuffSpellAction
{
public:
    /// For the spell "aspect of the dragonhawk".
    CastAspectOfTheDragonhawkAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aspect of the dragonhawk") {}
};

/// Aspect of the Hawk, when the bot does not know the one of the dragonhawk.
class CastAspectOfTheHawkAction : public CastBuffSpellAction
{
public:
    /// For the spell "aspect of the hawk".
    CastAspectOfTheHawkAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aspect of the hawk") {}
    /// Yes when it does not know the better one.
    bool isUseful() override;
};

/// The bot casts Aspect of the Monkey on itself.
class CastAspectOfTheMonkeyAction : public CastBuffSpellAction
{
public:
    /// For the spell "aspect of the monkey".
    CastAspectOfTheMonkeyAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aspect of the monkey") {}
};

/// The bot casts Aspect of the Wild on itself.
class CastAspectOfTheWildAction : public CastBuffSpellAction
{
public:
    /// For the spell "aspect of the wild".
    CastAspectOfTheWildAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aspect of the wild") {}
};

/// Aspect of the Cheetah, when nobody attacks the bot.
class CastAspectOfTheCheetahAction : public CastBuffSpellAction
{
public:
    /// For the spell "aspect of the cheetah".
    CastAspectOfTheCheetahAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aspect of the cheetah") {}

    /// Yes when it is so.
    bool isUseful() override;
};

/// Aspect of the Pack, when nobody attacks the group.
class CastAspectOfThePackAction : public CastBuffSpellAction
{
public:
    /// For the spell "aspect of the pack".
    CastAspectOfThePackAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aspect of the pack") {}

    /// Yes when it is so.
    bool isUseful() override;
};

/// The bot casts Aspect of the Viper on itself.
class CastAspectOfTheViperAction : public CastBuffSpellAction
{
public:
    /// For the spell "aspect of the viper".
    CastAspectOfTheViperAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aspect of the viper") {}
};

// Cooldown Spells

/// The bot casts Rapid Fire on itself.
class CastRapidFireAction : public CastBuffSpellAction
{
public:
    /// For the spell "rapid fire".
    CastRapidFireAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "rapid fire") {}
};

/// The bot casts Deterrence on itself.
class CastDeterrenceAction : public CastBuffSpellAction
{
public:
    /// For the spell "deterrence".
    CastDeterrenceAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "deterrence") {}
};

/// The bot casts Readiness on itself.
class CastReadinessAction : public CastBuffSpellAction
{
public:
    /// For the spell "readiness".
    CastReadinessAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "readiness") {}
};

/// The enemy next to the hunter stands still for 4 seconds (cmangos): time to get away.
class CastScatterShotAction : public CastSpellAction
{
public:
    /// For the spell "scatter shot".
    CastScatterShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "scatter shot") {}
    /// Yes when the enemy attacks the hunter, and nothing would wake it up.
    bool isUseful() override;
};

/// Works after a parry, and holds the enemy for 5 seconds (cmangos).
class CastCounterattackAction : public CastMeleeSpellAction
{
public:
    /// For the spell "counterattack".
    CastCounterattackAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "counterattack") {}
};

/// The hunter jumps back from an enemy that is close.
class CastDisengageAction : public CastSpellAction
{
public:
    /// For the spell "disengage".
    CastDisengageAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "disengage") {}
    /// Turns to the enemy first: the jump goes backwards.
    bool Execute(Event event) override;
    /// Yes when the hunter lands somewhere safe, and far enough away.
    bool isUseful() override;
};

// CC Spells

/// Scare Beast on the beast that should be out of the fight.
class CastScareBeastCcAction : public CastSpellAction
{
public:
    /// For the spell "scare beast".
    CastScareBeastCcAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "scare beast") {}
    /// Its target is the value "cc target".
    Value<Unit*>* GetTargetValue() override;
    /// Casts it.
    bool Execute(Event event) override;
};

/// Wyvern Sting: a second enemy sleeps.
class CastWyvernStingCcAction : public CastCrowdControlSpellAction
{
public:
    /// For the spell "wyvern sting".
    CastWyvernStingCcAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "wyvern sting") {}
};

/// A freezing trap under the bot, or with an arrow under the enemy.
class CastFreezingTrap : public CastDebuffSpellAction
{
public:
    /// For the spell "freezing trap".
    CastFreezingTrap(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "freezing trap") {}
    /// Its target is the value "cc target".
    Value<Unit*>* GetTargetValue() override;
    /// With Freezing Arrow the trap lies under the enemy, and not under the hunter.
    bool Execute(Event event) override;
};

/// At the feet of the hunter, for the enemy that stands there.
class CastFreezingTrapInPlaceAction : public CastSpellAction
{
public:
    /// For the spell "freezing trap".
    CastFreezingTrapInPlaceAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "freezing trap") {}
    /// Its name: "freezing trap in place".
    std::string const getName() override { return "freezing trap in place"; }
    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
};

/// The bot casts Silencing Shot on its enemy.
class CastSilencingShotAction : public CastSpellAction
{
public:
    /// For the spell "silencing shot".
    CastSilencingShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "silencing shot") {}
};

ENEMY_HEALER_ACTION(CastSilencingShotOnEnemyHealerAction, "silencing shot");

/// Within its light nobody can go into stealth again.
class CastFlareAction : public CastSpellAction
{
public:
    /// For the spell "flare".
    CastFlareAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "flare") {}

    /// Its target is the value "nearest stealthed unit".
    std::string const GetTargetName() override { return "nearest stealthed unit"; }
    /// Casts it below the enemy.
    bool Execute(Event event) override;
};

/// Swings its weapon while the enemy is too close for the bow (from cmangos).
class SwitchToMeleeAction : public Action
{
public:
    /// The action "switch to melee" of a bot.
    SwitchToMeleeAction(PlayerbotAI* botAI) : Action(botAI, "switch to melee") {}

    /// Strikes with its weapon.
    bool Execute(Event event) override;
};

/// The hunter goes back from its weapon to its bow or gun.
class SwitchToRangedAction : public Action
{
public:
    /// The action "switch to ranged" of a bot.
    SwitchToRangedAction(PlayerbotAI* botAI) : Action(botAI, "switch to ranged") {}

    /// Shoots again.
    bool Execute(Event event) override;
};

/// Ends Aspect of the Cheetah.
class RemoveAspectOfTheCheetahAction : public Action
{
public:
    /// The action "remove aspect of the cheetah" of a bot.
    RemoveAspectOfTheCheetahAction(PlayerbotAI* botAI) : Action(botAI, "remove aspect of the cheetah") {}

    /// Ends it.
    bool Execute(Event event) override;
};

/// The bot uses Tame Beast.
class CastTameBeastAction : public CastSpellAction
{
public:
    /// For the spell "tame beast".
    CastTameBeastAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "tame beast") {}
};

/// The hunter stands up again.
class EndFeignDeathAction : public Action
{
public:
    /// The action "end feign death" of a bot.
    EndFeignDeathAction(PlayerbotAI* botAI) : Action(botAI, "end feign death") {}

    /// Ends it.
    bool Execute(Event event) override;
};

/// The pet frees the hunter or a member of its group from roots and slows.
class CastMastersCallAction : public CastSpellAction
{
public:
    /// For the spell "master's call".
    CastMastersCallAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "master's call") {}

    /// Who needs it.
    Unit* GetTarget() override { return FindTarget(botAI); }
    /// It makes no threat.
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
    /// Casts it.
    bool Execute(Event event) override;

    /// The bot itself or a member, within the range of the pet. nullptr when nobody needs it.
    static Unit* FindTarget(PlayerbotAI* botAI);
};

/// The bot slows an enemy down with Concussive Shot.
class CastConcussiveShotAction : public CastSnareSpellAction
{
public:
    /// For the spell "concussive shot".
    CastConcussiveShotAction(PlayerbotAI* botAI) : CastSnareSpellAction(botAI, "concussive shot") {}
};

/// From cmangos: for the enemy that the hunter fights, when it comes close.
class CastConcussiveShotOnEnemyAction : public CastSnareSpellAction
{
public:
    /// For the spell "concussive shot".
    CastConcussiveShotOnEnemyAction(PlayerbotAI* botAI) : CastSnareSpellAction(botAI, "concussive shot") {}
    /// Its target is the value "current target".
    Value<Unit*>* GetTargetValue() override;
    /// Its name: "concussive shot on enemy".
    std::string const getName() override { return "concussive shot on enemy"; }
    /// Yes when the enemy can still run.
    bool isUseful() override;
};

/// Intimidation: the next attack of the pet stuns.
class CastIntimidationAction : public CastBuffSpellAction
{
public:
    /// For the spell "intimidation".
    CastIntimidationAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "intimidation", false, 5000) {}
    /// Its target is the value "pet target".
    std::string const GetTargetName() override { return "pet target"; }
};

// Threat Spells

/// The bot puts Misdirection on the main tank.
class CastMisdirectionOnMainTankAction : public BuffOnMainTankAction
{
public:
    /// For the spell "misdirection".
    CastMisdirectionOnMainTankAction(PlayerbotAI* botAI) : BuffOnMainTankAction(botAI, "misdirection", true) {}
};

/// The hunter lies down as if it is dead.
class CastFeignDeathAction : public CastBuffSpellAction
{
public:
    /// For the spell "feign death".
    CastFeignDeathAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "feign death") {}
};

// Pet Spells

/// Makes the pet happy, without food.
class FeedPetAction : public Action
{
public:
    /// The action "feed pet" of a bot.
    FeedPetAction(PlayerbotAI* botAI) : Action(botAI, "feed pet") {}
    /// Sets its happiness to the highest.
    bool Execute(Event event) override;
};

/// Calls the pet, when the bot has one that is not here.
class CastCallPetAction : public CastBuffSpellAction
{
public:
    /// For the spell "call pet".
    CastCallPetAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "call pet") {}
    /// Yes when there is one in the stable to call.
    bool isUseful() override;
};

/// Mend Pet heals the pet.
class CastMendPetAction : public CastAuraSpellAction
{
public:
    /// For the spell "mend pet".
    CastMendPetAction(PlayerbotAI* botAI) : CastAuraSpellAction(botAI, "mend pet") {}
    /// Its target is the value "pet target".
    std::string const GetTargetName() override { return "pet target"; }
};

/// The hunter brings its pet back to life.
class CastRevivePetAction : public CastBuffSpellAction
{
public:
    /// For the spell "revive pet".
    CastRevivePetAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "revive pet") {}
};

/// Kill Command for the pet.
class CastKillCommandAction : public CastBuffSpellAction
{
public:
    /// For the spell "kill command".
    CastKillCommandAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "kill command", false, 5000) {}
    /// Its target is the value "pet target".
    std::string const GetTargetName() override { return "pet target"; }
};

/// Bestial Wrath for the pet.
class CastBestialWrathAction : public CastBuffSpellAction
{
public:
    /// For the spell "bestial wrath".
    CastBestialWrathAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "bestial wrath", false, 5000) {}
    /// Its target is the value "pet target".
    std::string const GetTargetName() override { return "pet target"; }
};

// Direct Damage Spells

/// Auto Shot, when the bot does not shoot yet.
class CastAutoShotAction : public CastSpellAction
{
public:
    /// For the spell "auto shot".
    CastAutoShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "auto shot") {}
    /// It makes no threat.
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
    /// Takes the bow or gun in its hands first.
    bool Execute(Event event) override;
    /// Yes when it does not shoot at this enemy yet, or stands too far away.
    bool isUseful() override;
};

/// Arcane Shot, when the bot has no better shot.
class CastArcaneShotAction : public CastSpellAction
{
public:
    /// For the spell "arcane shot".
    CastArcaneShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "arcane shot") {}
    /// Yes without Explosive Shot, and without too much armor penetration.
    bool isUseful() override;
};

/// The bot casts Aimed Shot on its enemy.
class CastAimedShotAction : public CastSpellAction
{
public:
    /// For the spell "aimed shot".
    CastAimedShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "aimed shot") {}
};

/// The bot casts Chimera Shot on its enemy.
class CastChimeraShotAction : public CastSpellAction
{
public:
    /// For the spell "chimera shot".
    CastChimeraShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "chimera shot") {}
};

/// The bot casts Steady Shot on its enemy.
class CastSteadyShotAction : public CastSpellAction
{
public:
    /// For the spell "steady shot".
    CastSteadyShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "steady shot") {}
};

/// The bot casts Kill Shot on its enemy.
class CastKillShotAction : public CastSpellAction
{
public:
    /// For the spell "kill shot".
    CastKillShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "kill shot") {}
};

// DoT/Debuff Spells

/// Hunter's Mark, also when the enemy dies soon.
class CastHuntersMarkAction : public CastDebuffSpellAction
{
public:
    /// For the spell "hunter's mark".
    CastHuntersMarkAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "hunter's mark") {}
    /// Yes when the enemy does not have it.
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

/// The bot casts Tranquilizing Shot on its enemy.
class CastTranquilizingShotAction : public CastSpellAction
{
public:
    /// For the spell "tranquilizing shot".
    CastTranquilizingShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "tranquilizing shot") {}
};

/// Viper Sting, when the bot needs mana and the enemy has it.
class CastViperStingAction : public CastDebuffSpellAction
{
public:
    /// For the spell "viper sting".
    CastViperStingAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "viper sting", true) {}
    /// Yes with less than half of its mana, when the enemy has some.
    bool isUseful() override;
};

/// Serpent Sting, when the enemy has no other sting of the bot.
class CastSerpentStingAction : public CastDebuffSpellAction
{
public:
    /// For the spell "serpent sting".
    CastSerpentStingAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "serpent sting", true) {}
    /// Yes when it has none and lives long enough.
    bool isUseful() override;
};

/// The bot puts Serpent Sting on an attacker that does not have it.
class CastSerpentStingOnAttackerAction : public CastDebuffSpellOnAttackerAction
{
public:
    /// For the spell "serpent sting".
    CastSerpentStingOnAttackerAction(PlayerbotAI* botAI) : CastDebuffSpellOnAttackerAction(botAI, "serpent sting", true)
    {
    }
    /// Yes when the attacker does not have it, also when it dies soon.
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

/// Immolation Trap, until the bot knows Explosive Trap. Not against players.
class CastImmolationTrapAction : public CastSpellAction
{
public:
    /// For the spell "immolation trap".
    CastImmolationTrapAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "immolation trap") {}
    /// Yes when it does not know the better one.
    bool isUseful() override;
};

/// Frost Trap, when at least two enemies attack the bot.
class CastFrostTrapAction : public CastSpellAction
{
public:
    /// For the spell "frost trap".
    CastFrostTrapAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "frost trap") {}
    /// Yes when there are two.
    bool isUseful() override;
};

/// Explosive Trap, but not when it would wake up somebody who sleeps.
class CastExplosiveTrapAction : public CastSpellAction
{
public:
    /// For the spell "explosive trap".
    CastExplosiveTrapAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "explosive trap") {}
    /// Yes against creatures, and against players when three of them attack.
    bool isUseful() override;
};

/// It has a cooldown of its own. The snakes slow and poison the enemies next to the hunter.
class CastSnakeTrapAction : public CastSpellAction
{
public:
    /// For the spell "snake trap".
    CastSnakeTrapAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "snake trap") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes against a player, or when two enemies attack the bot.
    bool isUseful() override;
    /// Puts it down.
    bool Execute(Event event) override;
};

/// Black Arrow. Not with "trap weave", which needs the same cooldown.
class CastBlackArrowAction : public CastDebuffSpellAction
{
public:
    /// For the spell "black arrow".
    CastBlackArrowAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "black arrow", true) {}
    /// Yes when the enemy does not have it, also when it dies soon.
    bool isUseful() override
    {
        if (botAI->HasStrategy("trap weave", BOT_STATE_COMBAT))
        {
            return false;
        }
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

/// The bot puts Explosive Shot on its enemy.
class CastExplosiveShotBaseAction : public CastDebuffSpellAction
{
public:
    /// For the spell "explosive shot".
    CastExplosiveShotBaseAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "explosive shot", true, 0.0f) {}
};

/// Rank 4 of Explosive Shot.
class CastExplosiveShotRank4Action : public CastExplosiveShotBaseAction
{
public:
    /// For one bot.
    CastExplosiveShotRank4Action(PlayerbotAI* botAI) : CastExplosiveShotBaseAction(botAI) {}
    /// Casts it.
    bool Execute(Event /*event*/) override { return botAI->CastSpell(60053, GetTarget()); }
    /// Yes when the enemy does not have it.
    bool isUseful() override
    {
        Unit* target = GetTarget();
        if (!target)
        {
            return false;
        }

        return !target->HasAura(60053);
    }
};

/// Rank 3 of Explosive Shot.
class CastExplosiveShotRank3Action : public CastExplosiveShotBaseAction
{
public:
    /// For one bot.
    CastExplosiveShotRank3Action(PlayerbotAI* botAI) : CastExplosiveShotBaseAction(botAI) {}
    /// Casts it.
    bool Execute(Event /*event*/) override { return botAI->CastSpell(60052, GetTarget()); }
    /// Yes when the enemy does not have it.
    bool isUseful() override
    {
        Unit* target = GetTarget();
        if (!target)
        {
            return false;
        }

        return !target->HasAura(60052);
    }
};

/// Rank 2 of Explosive Shot.
class CastExplosiveShotRank2Action : public CastExplosiveShotBaseAction
{
public:
    /// For one bot.
    CastExplosiveShotRank2Action(PlayerbotAI* botAI) : CastExplosiveShotBaseAction(botAI) {}
    /// Casts it.
    bool Execute(Event /*event*/) override { return botAI->CastSpell(60051, GetTarget()); }
    /// Yes when the enemy does not have it.
    bool isUseful() override
    {
        Unit* target = GetTarget();
        if (!target)
        {
            return false;
        }

        return !target->HasAura(60051);
    }
};

/// Rank 1 of Explosive Shot.
class CastExplosiveShotRank1Action : public CastExplosiveShotBaseAction
{
public:
    /// For one bot.
    CastExplosiveShotRank1Action(PlayerbotAI* botAI) : CastExplosiveShotBaseAction(botAI) {}
    /// Casts it.
    bool Execute(Event /*event*/) override { return botAI->CastSpell(53301, GetTarget()); }
    /// Yes when the enemy does not have it.
    bool isUseful() override
    {
        Unit* target = GetTarget();
        if (!target)
        {
            return false;
        }

        return !target->HasAura(53301);
    }
};

// Melee Spells

/// Wing Clip slows down an enemy that is close.
class CastWingClipAction : public CastSpellAction
{
public:
    /// For the spell "wing clip".
    CastWingClipAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "wing clip") {}
    /// Yes when the enemy does not have it.
    bool isUseful() override;
    /// Nothing: the bot does not walk to its enemy for it.
    std::vector<NextAction> getPrerequisites() override;
};

/// The bot casts Raptor Strike on its enemy.
class CastRaptorStrikeAction : public CastSpellAction
{
public:
    /// For the spell "raptor strike".
    CastRaptorStrikeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "raptor strike") {}
};

/// The bot casts Mongoose Bite on its enemy.
class CastMongooseBiteAction : public CastSpellAction
{
public:
    /// For the spell "mongoose bite".
    CastMongooseBiteAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "mongoose bite") {}
};

// AoE Spells

/// The bot casts Multi-shot on its enemy.
class CastMultiShotAction : public CastSpellAction
{
public:
    /// For the spell "multi-shot".
    CastMultiShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "multi-shot") {}
};

/// Volley on several enemies.
class CastVolleyAction : public CastSpellAction
{
public:
    /// For the spell "volley".
    CastVolleyAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "volley") {}
    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

#endif
