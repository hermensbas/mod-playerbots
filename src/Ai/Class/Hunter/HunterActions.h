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
#include "InventoryAction.h"
#include "Unit.h"

class PlayerbotAI;
class Unit;

/// Takes the best ammunition of the bags that fits the weapon. With the cheat "item" the bot gets some if it has none.
class EquipAmmoAction : public InventoryAction
{
public:
    explicit EquipAmmoAction(PlayerbotAI* botAI) : InventoryAction(botAI, "equip ammo") {}
    bool Execute(Event event) override;
};

// Buff and Out of Combat Spells

class CastTrueshotAuraAction : public CastBuffSpellAction
{
public:
    CastTrueshotAuraAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "trueshot aura") {}
};

class CastAspectOfTheDragonhawkAction : public CastBuffSpellAction
{
public:
    CastAspectOfTheDragonhawkAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "aspect of the dragonhawk") {}
};

class CastAspectOfTheHawkAction : public CastBuffSpellAction
{
public:
    CastAspectOfTheHawkAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "aspect of the hawk") {}
    bool isUseful() override;
};

class CastAspectOfTheMonkeyAction : public CastBuffSpellAction
{
public:
    CastAspectOfTheMonkeyAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "aspect of the monkey") {}
};

class CastAspectOfTheWildAction : public CastBuffSpellAction
{
public:
    CastAspectOfTheWildAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "aspect of the wild") {}
};

class CastAspectOfTheCheetahAction : public CastBuffSpellAction
{
public:
    CastAspectOfTheCheetahAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "aspect of the cheetah") {}

    bool isUseful() override;
};

class CastAspectOfThePackAction : public CastBuffSpellAction
{
public:
    CastAspectOfThePackAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "aspect of the pack") {}

    bool isUseful() override;
};

class CastAspectOfTheViperAction : public CastBuffSpellAction
{
public:
    CastAspectOfTheViperAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "aspect of the viper") {}
};

// Cooldown Spells

class CastRapidFireAction : public CastBuffSpellAction
{
public:
    CastRapidFireAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "rapid fire") {}
};

class CastDeterrenceAction : public CastBuffSpellAction
{
public:
    CastDeterrenceAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "deterrence") {}
};

class CastReadinessAction : public CastBuffSpellAction
{
public:
    CastReadinessAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "readiness") {}
};

// The enemy next to the hunter stands still for 4 seconds (cmangos): time to get away.
class CastScatterShotAction : public CastSpellAction
{
public:
    CastScatterShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "scatter shot") {}
    bool isUseful() override;
};

// Works after a parry, and holds the enemy for 5 seconds (cmangos).
class CastCounterattackAction : public CastMeleeSpellAction
{
public:
    CastCounterattackAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "counterattack") {}
};

class CastDisengageAction : public CastSpellAction
{
public:
    CastDisengageAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "disengage") {}
    bool Execute(Event event) override;
    bool isUseful() override;
};

// CC Spells

class CastScareBeastAction : public CastSpellAction
{
public:
    CastScareBeastAction(PlayerbotAI* botAI) :
        CastSpellAction(botAI, "scare beast") {}
};

class CastScareBeastCcAction : public CastSpellAction
{
public:
    CastScareBeastCcAction(PlayerbotAI* botAI) :
        CastSpellAction(botAI, "scare beast") {}
    Value<Unit*>* GetTargetValue() override;
    bool Execute(Event event) override;
};

// Survival: a second enemy sleeps.
class CastWyvernStingCcAction : public CastCrowdControlSpellAction
{
public:
    CastWyvernStingCcAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "wyvern sting") {}
};

class CastFreezingTrap : public CastDebuffSpellAction
{
public:
    CastFreezingTrap(PlayerbotAI* botAI) :
        CastDebuffSpellAction(botAI, "freezing trap") {}
    Value<Unit*>* GetTargetValue() override;
    // With Freezing Arrow the trap lies under the enemy, and not under the hunter.
    bool Execute(Event event) override;
};

// At the feet of the hunter, for the enemy that stands there.
class CastFreezingTrapInPlaceAction : public CastSpellAction
{
public:
    CastFreezingTrapInPlaceAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "freezing trap") {}
    std::string const getName() override { return "freezing trap in place"; }
    std::string const GetTargetName() override { return "self target"; }
};

class CastWyvernStingAction : public CastDebuffSpellAction
{
public:
    CastWyvernStingAction(PlayerbotAI* botAI) :
        CastDebuffSpellAction(botAI, "wyvern sting", true) {}
};

class CastSilencingShotAction : public CastSpellAction
{
public:
    CastSilencingShotAction(PlayerbotAI* botAI) :
        CastSpellAction(botAI, "silencing shot") {}
};

ENEMY_HEALER_ACTION(CastSilencingShotOnEnemyHealerAction, "silencing shot");

// Within its light nobody can go into stealth again.
class CastFlareAction : public CastSpellAction
{
public:
    CastFlareAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "flare") {}

    std::string const GetTargetName() override { return "nearest stealthed unit"; }
    bool Execute(Event event) override;
};

// Swings its weapon while the enemy is too close for the bow (from cmangos).
class SwitchToMeleeAction : public Action
{
public:
    SwitchToMeleeAction(PlayerbotAI* botAI) : Action(botAI, "switch to melee") {}

    bool Execute(Event event) override;
};

class SwitchToRangedAction : public Action
{
public:
    SwitchToRangedAction(PlayerbotAI* botAI) : Action(botAI, "switch to ranged") {}

    bool Execute(Event event) override;
};

class RemoveAspectOfTheCheetahAction : public Action
{
public:
    RemoveAspectOfTheCheetahAction(PlayerbotAI* botAI) : Action(botAI, "remove aspect of the cheetah") {}

    bool Execute(Event event) override;
};

class CastTameBeastAction : public CastSpellAction
{
public:
    CastTameBeastAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "tame beast") {}
};

class EndFeignDeathAction : public Action
{
public:
    EndFeignDeathAction(PlayerbotAI* botAI) : Action(botAI, "end feign death") {}

    bool Execute(Event event) override;
};

// The pet frees the hunter or a member of its group from roots and slows.
class CastMastersCallAction : public CastSpellAction
{
public:
    CastMastersCallAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "master's call") {}

    Unit* GetTarget() override { return FindTarget(botAI); }
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
    bool Execute(Event event) override;

    static Unit* FindTarget(PlayerbotAI* botAI);
};

class CastConcussiveShotAction : public CastSnareSpellAction
{
public:
    CastConcussiveShotAction(PlayerbotAI* botAI) :
        CastSnareSpellAction(botAI, "concussive shot") {}
};

// From cmangos: for the enemy that the hunter fights, when it comes close.
class CastConcussiveShotOnEnemyAction : public CastSnareSpellAction
{
public:
    CastConcussiveShotOnEnemyAction(PlayerbotAI* botAI) : CastSnareSpellAction(botAI, "concussive shot") {}
    Value<Unit*>* GetTargetValue() override;
    std::string const getName() override { return "concussive shot on enemy"; }
    bool isUseful() override;
};

class CastIntimidationAction : public CastBuffSpellAction
{
public:
    CastIntimidationAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "intimidation", false, 5000) {}
    std::string const GetTargetName() override
    {
        return "pet target";
    }
};

// Threat Spells

class CastDistractingShotAction : public CastSpellAction
{
public:
    CastDistractingShotAction(PlayerbotAI* botAI) :
        CastSpellAction(botAI, "distracting shot") {}
};

class CastMisdirectionOnMainTankAction : public BuffOnMainTankAction
{
public:
    CastMisdirectionOnMainTankAction(PlayerbotAI* botAI) :
        BuffOnMainTankAction(botAI, "misdirection", true) {}
};

class CastFeignDeathAction : public CastBuffSpellAction
{
public:
    CastFeignDeathAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "feign death") {}
};

// Pet Spells

class FeedPetAction : public Action
{
public:
    FeedPetAction(PlayerbotAI* botAI) : Action(botAI, "feed pet") {}
    bool Execute(Event event) override;
};

class CastCallPetAction : public CastBuffSpellAction
{
public:
    CastCallPetAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "call pet") {}
    bool isUseful() override;
};

class CastMendPetAction : public CastAuraSpellAction
{
public:
    CastMendPetAction(PlayerbotAI* botAI) : CastAuraSpellAction(botAI, "mend pet") {}
    std::string const GetTargetName() override
    {
        return "pet target";
    }
};

class CastRevivePetAction : public CastBuffSpellAction
{
public:
    CastRevivePetAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "revive pet") {}
};

class CastKillCommandAction : public CastBuffSpellAction
{
public:
    CastKillCommandAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "kill command", false, 5000) {}
    std::string const GetTargetName() override
    {
        return "pet target";
    }
};

class CastBestialWrathAction : public CastBuffSpellAction
{
public:
    CastBestialWrathAction(PlayerbotAI* botAI) :
        CastBuffSpellAction(botAI, "bestial wrath", false, 5000) {}
    std::string const GetTargetName() override
    {
        return "pet target";
    }
};

// Direct Damage Spells

class CastAutoShotAction : public CastSpellAction
{
public:
    CastAutoShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "auto shot") {}
    ActionThreatType getThreatType() override
    {
        return ActionThreatType::None;
    }
    bool Execute(Event event) override;
    bool isUseful() override;
};

class CastArcaneShotAction : public CastSpellAction
{
public:
    CastArcaneShotAction(PlayerbotAI* botAI) :
        CastSpellAction(botAI, "arcane shot") {}
    bool isUseful() override;
};

class CastAimedShotAction : public CastSpellAction
{
public:
    CastAimedShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "aimed shot") {}
};

class CastChimeraShotAction : public CastSpellAction
{
public:
    CastChimeraShotAction(PlayerbotAI* botAI) :
        CastSpellAction(botAI, "chimera shot") {}
};

class CastSteadyShotAction : public CastSpellAction
{
public:
    CastSteadyShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "steady shot") {}
};

class CastKillShotAction : public CastSpellAction
{
public:
    CastKillShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "kill shot") {}
};

// DoT/Debuff Spells

class CastHuntersMarkAction : public CastDebuffSpellAction
{
public:
    CastHuntersMarkAction(PlayerbotAI* botAI) :
        CastDebuffSpellAction(botAI, "hunter's mark") {}
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

class CastTranquilizingShotAction : public CastSpellAction
{
public:
    CastTranquilizingShotAction(PlayerbotAI* botAI) :
        CastSpellAction(botAI, "tranquilizing shot") {}
};

class CastViperStingAction : public CastDebuffSpellAction
{
public:
    CastViperStingAction(PlayerbotAI* botAI) :
        CastDebuffSpellAction(botAI, "viper sting", true) {}
    bool isUseful() override;
};

class CastSerpentStingAction : public CastDebuffSpellAction
{
public:
    CastSerpentStingAction(PlayerbotAI* botAI) :
        CastDebuffSpellAction(botAI, "serpent sting", true) {}
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

class CastScorpidStingAction : public CastDebuffSpellAction
{
public:
    CastScorpidStingAction(PlayerbotAI* botAI) :
        CastDebuffSpellAction(botAI, "scorpid sting", true) {}
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

class CastSerpentStingOnAttackerAction : public CastDebuffSpellOnAttackerAction
{
public:
    CastSerpentStingOnAttackerAction(PlayerbotAI* botAI)
        : CastDebuffSpellOnAttackerAction(botAI, "serpent sting", true) {}
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

class CastImmolationTrapAction : public CastSpellAction
{
public:
    CastImmolationTrapAction(PlayerbotAI* botAI) :
        CastSpellAction(botAI, "immolation trap") {}
    bool isUseful() override;
};

class CastFrostTrapAction : public CastSpellAction
{
public:
    CastFrostTrapAction(PlayerbotAI* botAI) :
        CastSpellAction(botAI, "frost trap") {}
    bool isUseful() override;
};

class CastExplosiveTrapAction : public CastSpellAction
{
public:
    CastExplosiveTrapAction(PlayerbotAI* botAI) :
        CastSpellAction(botAI, "explosive trap") {}
    bool isUseful() override;
};

// It has a cooldown of its own. The snakes slow and poison the enemies next to the hunter.
class CastSnakeTrapAction : public CastSpellAction
{
public:
    CastSnakeTrapAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "snake trap") {}

    std::string const GetTargetName() override { return "self target"; }
    bool isUseful() override;
    bool Execute(Event event) override;
};

class CastBlackArrowAction : public CastDebuffSpellAction
{
public:
    CastBlackArrowAction(PlayerbotAI* botAI) :
        CastDebuffSpellAction(botAI, "black arrow", true) {}
    bool isUseful() override
    {
        if (botAI->HasStrategy("trap weave", BOT_STATE_COMBAT))
            return false;
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

class CastExplosiveShotBaseAction : public CastDebuffSpellAction
{
public:
    CastExplosiveShotBaseAction(PlayerbotAI* botAI)
        : CastDebuffSpellAction(botAI, "explosive shot", true, 0.0f) {}
};

// Rank 4
class CastExplosiveShotRank4Action : public CastExplosiveShotBaseAction
{
public:
    CastExplosiveShotRank4Action(PlayerbotAI* botAI) :
        CastExplosiveShotBaseAction(botAI) {}
    bool Execute(Event /*event*/) override
    {
        return botAI->CastSpell(60053, GetTarget());
    }
    bool isUseful() override
    {
        Unit* target = GetTarget();
        if (!target)
            return false;

        return !target->HasAura(60053);
    }
};

// Rank 3
class CastExplosiveShotRank3Action : public CastExplosiveShotBaseAction
{
public:
    CastExplosiveShotRank3Action(PlayerbotAI* botAI) :
        CastExplosiveShotBaseAction(botAI) {}
    bool Execute(Event /*event*/) override
    {
        return botAI->CastSpell(60052, GetTarget());
    }
    bool isUseful() override
    {
        Unit* target = GetTarget();
        if (!target)
            return false;

        return !target->HasAura(60052);
    }
};

// Rank 2
class CastExplosiveShotRank2Action : public CastExplosiveShotBaseAction
{
public:
    CastExplosiveShotRank2Action(PlayerbotAI* botAI) :
        CastExplosiveShotBaseAction(botAI) {}
    bool Execute(Event /*event*/) override
    {
        return botAI->CastSpell(60051, GetTarget());
    }
    bool isUseful() override
    {
        Unit* target = GetTarget();
        if (!target)
            return false;

        return !target->HasAura(60051);
    }
};

// Rank 1
class CastExplosiveShotRank1Action : public CastExplosiveShotBaseAction
{
public:
    CastExplosiveShotRank1Action(PlayerbotAI* botAI) :
        CastExplosiveShotBaseAction(botAI) {}
    bool Execute(Event /*event*/) override
    {
        return botAI->CastSpell(53301, GetTarget());
    }
    bool isUseful() override
    {
        Unit* target = GetTarget();
        if (!target)
            return false;

        return !target->HasAura(53301);
    }
};

// Melee Spells

class CastWingClipAction : public CastSpellAction
{
public:
    CastWingClipAction(PlayerbotAI* botAI) :
        CastSpellAction(botAI, "wing clip") {}
    bool isUseful() override;
    std::vector<NextAction> getPrerequisites() override;
};

class CastRaptorStrikeAction : public CastSpellAction
{
public:
    CastRaptorStrikeAction(PlayerbotAI* botAI) :
        CastSpellAction(botAI, "raptor strike") {}
};

class CastMongooseBiteAction : public CastSpellAction
{
public:
    CastMongooseBiteAction(PlayerbotAI* botAI) :
        CastSpellAction(botAI, "mongoose bite") {}
};

// AoE Spells

class CastMultiShotAction : public CastSpellAction
{
public:
    CastMultiShotAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "multi-shot") {}
};

class CastVolleyAction : public CastSpellAction
{
public:
    CastVolleyAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "volley") {}
    ActionThreatType getThreatType() override
    {
        return ActionThreatType::Aoe;
    }
};

#endif
