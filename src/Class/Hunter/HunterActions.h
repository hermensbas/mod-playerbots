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
    CastTrueshotAuraAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "trueshot aura") {}
};

/// The bot casts Aspect of the Dragonhawk on itself.
class CastAspectOfTheDragonhawkAction : public CastBuffSpellAction
{
public:
    CastAspectOfTheDragonhawkAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aspect of the dragonhawk") {}
};

/// Aspect of the Hawk, when the bot does not know the one of the dragonhawk.
class CastAspectOfTheHawkAction : public CastBuffSpellAction
{
public:
    CastAspectOfTheHawkAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aspect of the hawk") {}
    bool isUseful() override;
};

/// The bot casts Aspect of the Monkey on itself.
class CastAspectOfTheMonkeyAction : public CastBuffSpellAction
{
public:
    CastAspectOfTheMonkeyAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aspect of the monkey") {}
};

/// The bot casts Aspect of the Wild on itself.
class CastAspectOfTheWildAction : public CastBuffSpellAction
{
public:
    CastAspectOfTheWildAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aspect of the wild") {}
};

/// Aspect of the Cheetah, when nobody attacks the bot.
class CastAspectOfTheCheetahAction : public CastBuffSpellAction
{
public:
    CastAspectOfTheCheetahAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aspect of the cheetah") {}

    bool isUseful() override;
};

/// Aspect of the Pack, when nobody attacks the group.
class CastAspectOfThePackAction : public CastBuffSpellAction
{
public:
    CastAspectOfThePackAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aspect of the pack") {}

    bool isUseful() override;
};

/// The bot casts Aspect of the Viper on itself.
class CastAspectOfTheViperAction : public CastBuffSpellAction
{
public:
    CastAspectOfTheViperAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "aspect of the viper") {}
};

// Cooldown Spells

/// The bot casts Rapid Fire on itself.
class CastRapidFireAction : public CastBuffSpellAction
{
public:
    CastRapidFireAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "rapid fire") {}
};

/// The bot casts Deterrence on itself.
class CastDeterrenceAction : public CastBuffSpellAction
{
public:
    CastDeterrenceAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "deterrence") {}
};

/// The bot casts Readiness on itself.
class CastReadinessAction : public CastBuffSpellAction
{
public:
    CastReadinessAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "readiness") {}
};

/// The enemy next to the hunter stands still for 4 seconds (cmangos): time to get away.
class CastScatterShotAction : public CastSpellAction
{
public:
    CastScatterShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "scatter shot") {}
    bool isUseful() override;
};

/// Works after a parry, and holds the enemy for 5 seconds (cmangos).
class CastCounterattackAction : public CastMeleeSpellAction
{
public:
    CastCounterattackAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "counterattack") {}
};

/// The hunter jumps back from an enemy that is close.
class CastDisengageAction : public CastSpellAction
{
public:
    CastDisengageAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "disengage") {}
    bool Execute(Event event) override;
    bool isUseful() override;
};

// CC Spells

/// Scare Beast on the beast that should be out of the fight.
class CastScareBeastCcAction : public CastSpellAction
{
public:
    CastScareBeastCcAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "scare beast") {}
    Value<Unit*>* GetTargetValue() override;
    bool Execute(Event event) override;
};

/// Wyvern Sting: a second enemy sleeps.
class CastWyvernStingCcAction : public CastCrowdControlSpellAction
{
public:
    CastWyvernStingCcAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "wyvern sting") {}
};

/// A freezing trap under the bot, or with an arrow under the enemy.
class CastFreezingTrap : public CastDebuffSpellAction
{
public:
    CastFreezingTrap(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "freezing trap") {}
    Value<Unit*>* GetTargetValue() override;
    // With Freezing Arrow the trap lies under the enemy, and not under the hunter.
    bool Execute(Event event) override;
};

/// At the feet of the hunter, for the enemy that stands there.
class CastFreezingTrapInPlaceAction : public CastSpellAction
{
public:
    CastFreezingTrapInPlaceAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "freezing trap") {}
    std::string const getName() override { return "freezing trap in place"; }
    std::string const GetTargetName() override { return "self target"; }
};

/// The bot casts Silencing Shot on its enemy.
class CastSilencingShotAction : public CastSpellAction
{
public:
    CastSilencingShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "silencing shot") {}
};

ENEMY_HEALER_ACTION(CastSilencingShotOnEnemyHealerAction, "silencing shot");

/// Within its light nobody can go into stealth again.
class CastFlareAction : public CastSpellAction
{
public:
    CastFlareAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "flare") {}

    std::string const GetTargetName() override { return "nearest stealthed unit"; }
    bool Execute(Event event) override;
};

/// Swings its weapon while the enemy is too close for the bow (from cmangos).
class SwitchToMeleeAction : public Action
{
public:
    SwitchToMeleeAction(PlayerbotAI* botAI) : Action(botAI, "switch to melee") {}

    bool Execute(Event event) override;
};

/// The hunter goes back from its weapon to its bow or gun.
class SwitchToRangedAction : public Action
{
public:
    SwitchToRangedAction(PlayerbotAI* botAI) : Action(botAI, "switch to ranged") {}

    bool Execute(Event event) override;
};

/// Ends Aspect of the Cheetah.
class RemoveAspectOfTheCheetahAction : public Action
{
public:
    RemoveAspectOfTheCheetahAction(PlayerbotAI* botAI) : Action(botAI, "remove aspect of the cheetah") {}

    bool Execute(Event event) override;
};

/// The bot uses Tame Beast.
class CastTameBeastAction : public CastSpellAction
{
public:
    CastTameBeastAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "tame beast") {}
};

/// The hunter stands up again.
class EndFeignDeathAction : public Action
{
public:
    EndFeignDeathAction(PlayerbotAI* botAI) : Action(botAI, "end feign death") {}

    bool Execute(Event event) override;
};

/// The pet frees the hunter or a member of its group from roots and slows.
class CastMastersCallAction : public CastSpellAction
{
public:
    CastMastersCallAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "master's call") {}

    Unit* GetTarget() override { return FindTarget(botAI); }
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
    bool Execute(Event event) override;

    static Unit* FindTarget(PlayerbotAI* botAI);
};

/// The bot slows an enemy down with Concussive Shot.
class CastConcussiveShotAction : public CastSnareSpellAction
{
public:
    CastConcussiveShotAction(PlayerbotAI* botAI) : CastSnareSpellAction(botAI, "concussive shot") {}
};

/// From cmangos: for the enemy that the hunter fights, when it comes close.
class CastConcussiveShotOnEnemyAction : public CastSnareSpellAction
{
public:
    CastConcussiveShotOnEnemyAction(PlayerbotAI* botAI) : CastSnareSpellAction(botAI, "concussive shot") {}
    Value<Unit*>* GetTargetValue() override;
    std::string const getName() override { return "concussive shot on enemy"; }
    bool isUseful() override;
};

/// Intimidation: the next attack of the pet stuns.
class CastIntimidationAction : public CastBuffSpellAction
{
public:
    CastIntimidationAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "intimidation", false, 5000) {}
    std::string const GetTargetName() override { return "pet target"; }
};

// Threat Spells

/// The bot puts Misdirection on the main tank.
class CastMisdirectionOnMainTankAction : public BuffOnMainTankAction
{
public:
    CastMisdirectionOnMainTankAction(PlayerbotAI* botAI) : BuffOnMainTankAction(botAI, "misdirection", true) {}
};

/// The hunter lies down as if it is dead.
class CastFeignDeathAction : public CastBuffSpellAction
{
public:
    CastFeignDeathAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "feign death") {}
};

// Pet Spells

/// Makes the pet happy, without food.
class FeedPetAction : public Action
{
public:
    FeedPetAction(PlayerbotAI* botAI) : Action(botAI, "feed pet") {}
    bool Execute(Event event) override;
};

/// Calls the pet, when the bot has one that is not here.
class CastCallPetAction : public CastBuffSpellAction
{
public:
    CastCallPetAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "call pet") {}
    bool isUseful() override;
};

/// Mend Pet heals the pet.
class CastMendPetAction : public CastAuraSpellAction
{
public:
    CastMendPetAction(PlayerbotAI* botAI) : CastAuraSpellAction(botAI, "mend pet") {}
    std::string const GetTargetName() override { return "pet target"; }
};

/// The hunter brings its pet back to life.
class CastRevivePetAction : public CastBuffSpellAction
{
public:
    CastRevivePetAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "revive pet") {}
};

/// Kill Command for the pet.
class CastKillCommandAction : public CastBuffSpellAction
{
public:
    CastKillCommandAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "kill command", false, 5000) {}
    std::string const GetTargetName() override { return "pet target"; }
};

/// Bestial Wrath for the pet.
class CastBestialWrathAction : public CastBuffSpellAction
{
public:
    CastBestialWrathAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "bestial wrath", false, 5000) {}
    std::string const GetTargetName() override { return "pet target"; }
};

// Direct Damage Spells

/// Auto Shot, when the bot does not shoot yet.
class CastAutoShotAction : public CastSpellAction
{
public:
    CastAutoShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "auto shot") {}
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
    bool Execute(Event event) override;
    bool isUseful() override;
};

/// Arcane Shot, when the bot has no better shot.
class CastArcaneShotAction : public CastSpellAction
{
public:
    CastArcaneShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "arcane shot") {}
    bool isUseful() override;
};

/// The bot casts Aimed Shot on its enemy.
class CastAimedShotAction : public CastSpellAction
{
public:
    CastAimedShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "aimed shot") {}
};

/// The bot casts Chimera Shot on its enemy.
class CastChimeraShotAction : public CastSpellAction
{
public:
    CastChimeraShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "chimera shot") {}
};

/// The bot casts Steady Shot on its enemy.
class CastSteadyShotAction : public CastSpellAction
{
public:
    CastSteadyShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "steady shot") {}
};

/// The bot casts Kill Shot on its enemy.
class CastKillShotAction : public CastSpellAction
{
public:
    CastKillShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "kill shot") {}
};

// DoT/Debuff Spells

/// Hunter's Mark, also when the enemy dies soon.
class CastHuntersMarkAction : public CastDebuffSpellAction
{
public:
    CastHuntersMarkAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "hunter's mark") {}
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
    CastTranquilizingShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "tranquilizing shot") {}
};

/// Viper Sting, when the bot needs mana and the enemy has it.
class CastViperStingAction : public CastDebuffSpellAction
{
public:
    CastViperStingAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "viper sting", true) {}
    bool isUseful() override;
};

/// Serpent Sting, when the enemy has no other sting of the bot.
class CastSerpentStingAction : public CastDebuffSpellAction
{
public:
    CastSerpentStingAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "serpent sting", true) {}
    bool isUseful() override;
};

/// The bot puts Serpent Sting on an attacker that does not have it.
class CastSerpentStingOnAttackerAction : public CastDebuffSpellOnAttackerAction
{
public:
    CastSerpentStingOnAttackerAction(PlayerbotAI* botAI) : CastDebuffSpellOnAttackerAction(botAI, "serpent sting", true)
    {
    }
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
    CastImmolationTrapAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "immolation trap") {}
    bool isUseful() override;
};

/// Frost Trap, when at least two enemies attack the bot.
class CastFrostTrapAction : public CastSpellAction
{
public:
    CastFrostTrapAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "frost trap") {}
    bool isUseful() override;
};

/// Explosive Trap, but not when it would wake up somebody who sleeps.
class CastExplosiveTrapAction : public CastSpellAction
{
public:
    CastExplosiveTrapAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "explosive trap") {}
    bool isUseful() override;
};

/// It has a cooldown of its own. The snakes slow and poison the enemies next to the hunter.
class CastSnakeTrapAction : public CastSpellAction
{
public:
    CastSnakeTrapAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "snake trap") {}

    std::string const GetTargetName() override { return "self target"; }
    bool isUseful() override;
    bool Execute(Event event) override;
};

/// Black Arrow. Not with "trap weave", which needs the same cooldown.
class CastBlackArrowAction : public CastDebuffSpellAction
{
public:
    CastBlackArrowAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "black arrow", true) {}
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
    CastExplosiveShotBaseAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "explosive shot", true, 0.0f) {}
};

/// Rank 4 of Explosive Shot.
class CastExplosiveShotRank4Action : public CastExplosiveShotBaseAction
{
public:
    CastExplosiveShotRank4Action(PlayerbotAI* botAI) : CastExplosiveShotBaseAction(botAI) {}
    bool Execute(Event /*event*/) override { return botAI->CastSpell(60053, GetTarget()); }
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
    CastExplosiveShotRank3Action(PlayerbotAI* botAI) : CastExplosiveShotBaseAction(botAI) {}
    bool Execute(Event /*event*/) override { return botAI->CastSpell(60052, GetTarget()); }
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
    CastExplosiveShotRank2Action(PlayerbotAI* botAI) : CastExplosiveShotBaseAction(botAI) {}
    bool Execute(Event /*event*/) override { return botAI->CastSpell(60051, GetTarget()); }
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
    CastExplosiveShotRank1Action(PlayerbotAI* botAI) : CastExplosiveShotBaseAction(botAI) {}
    bool Execute(Event /*event*/) override { return botAI->CastSpell(53301, GetTarget()); }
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
    CastWingClipAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "wing clip") {}
    bool isUseful() override;
    std::vector<NextAction> getPrerequisites() override;
};

/// The bot casts Raptor Strike on its enemy.
class CastRaptorStrikeAction : public CastSpellAction
{
public:
    CastRaptorStrikeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "raptor strike") {}
};

/// The bot casts Mongoose Bite on its enemy.
class CastMongooseBiteAction : public CastSpellAction
{
public:
    CastMongooseBiteAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "mongoose bite") {}
};

// AoE Spells

/// The bot casts Multi-shot on its enemy.
class CastMultiShotAction : public CastSpellAction
{
public:
    CastMultiShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "multi-shot") {}
};

/// Volley on several enemies.
class CastVolleyAction : public CastSpellAction
{
public:
    CastVolleyAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "volley") {}
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

#endif
