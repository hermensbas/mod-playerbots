/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "RogueAiObjectContext.h"
#include "AiObjectContext.h"
#include "AssassinationRogueStrategy.h"
#include "CombatRogueStrategy.h"
#include "GenericRogueNonCombatStrategy.h"
#include "GenericRogueStrategy.h"
#include "LockpickAction.h"
#include "NamedObjectContext.h"
#include "Playerbots.h"
#include "PullStrategy.h"
#include "RogueActions.h"
#include "RogueComboActions.h"
#include "RogueFinishingActions.h"
#include "RogueOpeningActions.h"
#include "RogueTriggers.h"
#include "SubtletyRogueStrategy.h"

/// The strategies of a rogue, by name.
class RogueStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    RogueStrategyFactoryInternal()
    {
        creators["nc"] = &RogueStrategyFactoryInternal::nc;
        creators["pull"] = &RogueStrategyFactoryInternal::pull;
        creators["aoe"] = &RogueStrategyFactoryInternal::aoe;
        creators["boost"] = &RogueStrategyFactoryInternal::boost;
        creators["stealthed"] = &RogueStrategyFactoryInternal::stealthed;
        creators["stealth"] = &RogueStrategyFactoryInternal::stealth;
        creators["cc"] = &RogueStrategyFactoryInternal::cc;
    }

private:
    /// Makes the strategy "boost".
    static Strategy* boost(PlayerbotAI* botAI) { return new RogueBoostStrategy(botAI); }
    /// Makes the strategy "aoe".
    static Strategy* aoe(PlayerbotAI* botAI) { return new RogueAoeStrategy(botAI); }
    /// Makes the strategy "nc".
    static Strategy* nc(PlayerbotAI* botAI) { return new GenericRogueNonCombatStrategy(botAI); }
    /// Makes the strategy "pull".
    static Strategy* pull(PlayerbotAI* botAI) { return new PullStrategy(botAI, "shoot"); }
    /// Makes the strategy "stealthed".
    static Strategy* stealthed(PlayerbotAI* botAI) { return new StealthedRogueStrategy(botAI); }
    /// Makes the strategy "stealth".
    static Strategy* stealth(PlayerbotAI* botAI) { return new StealthStrategy(botAI); }
    /// Makes the strategy "cc".
    static Strategy* cc(PlayerbotAI* botAI) { return new RogueCcStrategy(botAI); }
};

/// Strategies of a rogue: only one of these at a time.
class RogueCombatStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    RogueCombatStrategyFactoryInternal() : NamedObjectContext<Strategy>(false, true)
    {
        creators["combat"] = &RogueCombatStrategyFactoryInternal::combat;
        creators["assassin"] = &RogueCombatStrategyFactoryInternal::assassin;
        creators["subtlety"] = &RogueCombatStrategyFactoryInternal::subtlety;
    }

private:
    /// Makes the strategy "combat".
    static Strategy* combat(PlayerbotAI* botAI) { return new CombatRogueStrategy(botAI); }
    /// Makes the strategy "assassin".
    static Strategy* assassin(PlayerbotAI* botAI) { return new AssassinationRogueStrategy(botAI); }
    /// Makes the strategy "subtlety".
    static Strategy* subtlety(PlayerbotAI* botAI) { return new SubtletyRogueStrategy(botAI); }
};

/// The triggers of a rogue, by name.
class RogueTriggerFactoryInternal : public NamedObjectContext<Trigger>
{
public:
    /// Fills the list of names.
    RogueTriggerFactoryInternal()
    {
        creators["kick"] = &RogueTriggerFactoryInternal::kick;
        creators["cloak of shadows"] = &RogueTriggerFactoryInternal::cloak_of_shadows;
        creators["dismantle"] = &RogueTriggerFactoryInternal::dismantle;
        creators["riposte"] = &RogueTriggerFactoryInternal::riposte;
        creators["slice and dice"] = &RogueTriggerFactoryInternal::slice_and_dice;
        creators["hunger for blood"] = &RogueTriggerFactoryInternal::hunger_for_blood;
        creators["rupture for hunger"] = &RogueTriggerFactoryInternal::rupture_for_hunger;
        creators["expose armor"] = &RogueTriggerFactoryInternal::expose_armor;
        creators["kick on enemy healer"] = &RogueTriggerFactoryInternal::kick_on_enemy_healer;
        creators["unstealth"] = &RogueTriggerFactoryInternal::unstealth;
        creators["sap"] = &RogueTriggerFactoryInternal::sap;
        creators["gouge on attacker"] = &RogueTriggerFactoryInternal::gouge_on_attacker;
        creators["deadly throw"] = &RogueTriggerFactoryInternal::deadly_throw;
        creators["shiv"] = &RogueTriggerFactoryInternal::shiv;
        creators["no stealth"] = &RogueTriggerFactoryInternal::no_stealth;
        creators["stealth"] = &RogueTriggerFactoryInternal::stealth;
        creators["sprint"] = &RogueTriggerFactoryInternal::sprint;
        creators["main hand weapon no enchant"] = &RogueTriggerFactoryInternal::main_hand_weapon_no_enchant;
        creators["off hand weapon no enchant"] = &RogueTriggerFactoryInternal::off_hand_weapon_no_enchant;
        creators["adrenaline rush"] = &RogueTriggerFactoryInternal::adrenaline_rush;
        creators["blade flurry"] = &RogueTriggerFactoryInternal::blade_flurry;
        creators["lockpick target"] = &RogueTriggerFactoryInternal::lockpick_target;
        creators["shadow dance"] = &RogueTriggerFactoryInternal::shadow_dance;
        creators["premeditation"] = &RogueTriggerFactoryInternal::premeditation;
        creators["preparation"] = &RogueTriggerFactoryInternal::preparation;
        creators["cheap shot on player"] = &RogueTriggerFactoryInternal::cheap_shot_on_player;
        creators["kidney shot on player"] = &RogueTriggerFactoryInternal::kidney_shot_on_player;
    }

private:
    /// Makes the trigger "kick".
    static Trigger* kick(PlayerbotAI* botAI) { return new KickInterruptSpellTrigger(botAI); }
    /// Makes the trigger "cloak of shadows".
    static Trigger* cloak_of_shadows(PlayerbotAI* botAI) { return new CloakOfShadowsTrigger(botAI); }
    /// Makes the trigger "dismantle".
    static Trigger* dismantle(PlayerbotAI* botAI) { return new DismantleTrigger(botAI); }
    /// Makes the trigger "riposte".
    static Trigger* riposte(PlayerbotAI* botAI) { return new RiposteAvailableTrigger(botAI); }
    /// Makes the trigger "slice and dice".
    static Trigger* slice_and_dice(PlayerbotAI* botAI) { return new SliceAndDiceTrigger(botAI); }
    /// Makes the trigger "hunger for blood".
    static Trigger* hunger_for_blood(PlayerbotAI* botAI) { return new HungerForBloodTrigger(botAI); }
    /// Makes the trigger "rupture for hunger".
    static Trigger* rupture_for_hunger(PlayerbotAI* botAI) { return new RuptureForHungerTrigger(botAI); }
    /// Makes the trigger "expose armor".
    static Trigger* expose_armor(PlayerbotAI* botAI) { return new ExposeArmorTrigger(botAI); }
    /// Makes the trigger "kick on enemy healer".
    static Trigger* kick_on_enemy_healer(PlayerbotAI* botAI) { return new KickInterruptEnemyHealerSpellTrigger(botAI); }
    /// Makes the trigger "unstealth".
    static Trigger* unstealth(PlayerbotAI* botAI) { return new UnstealthTrigger(botAI); }
    /// Makes the trigger "sap".
    static Trigger* sap(PlayerbotAI* botAI) { return new SapTrigger(botAI); }
    /// Makes the trigger "gouge on attacker".
    static Trigger* gouge_on_attacker(PlayerbotAI* botAI) { return new GougeOnAttackerTrigger(botAI); }
    /// Makes the trigger "deadly throw".
    static Trigger* deadly_throw(PlayerbotAI* botAI) { return new DeadlyThrowTrigger(botAI); }
    /// Makes the trigger "shiv".
    static Trigger* shiv(PlayerbotAI* botAI) { return new ShivTrigger(botAI); }
    /// Makes the trigger "no stealth".
    static Trigger* no_stealth(PlayerbotAI* botAI) { return new NoStealthTrigger(botAI); }
    /// Makes the trigger "stealth".
    static Trigger* stealth(PlayerbotAI* botAI) { return new StealthTrigger(botAI); }
    /// Makes the trigger "sprint".
    static Trigger* sprint(PlayerbotAI* botAI) { return new SprintTrigger(botAI); }
    /// Makes the trigger "main hand weapon no enchant".
    static Trigger* main_hand_weapon_no_enchant(PlayerbotAI* botAI)
    {
        return new MainHandWeaponNoEnchantTrigger(botAI);
    }
    /// Makes the trigger "off hand weapon no enchant".
    static Trigger* off_hand_weapon_no_enchant(PlayerbotAI* botAI) { return new OffHandWeaponNoEnchantTrigger(botAI); }
    /// Makes the trigger "adrenaline rush".
    static Trigger* adrenaline_rush(PlayerbotAI* botAI) { return new AdrenalineRushTrigger(botAI); }
    /// Makes the trigger "blade flurry".
    static Trigger* blade_flurry(PlayerbotAI* botAI) { return new BladeFlurryTrigger(botAI); }
    /// Makes the trigger "lockpick target".
    static Trigger* lockpick_target(PlayerbotAI* botAI) { return new LockpickTargetTrigger(botAI); }
    /// Makes the trigger "shadow dance".
    static Trigger* shadow_dance(PlayerbotAI* botAI) { return new ShadowDanceTrigger(botAI); }
    /// Makes the trigger "premeditation".
    static Trigger* premeditation(PlayerbotAI* botAI) { return new PremeditationTrigger(botAI); }
    /// Makes the trigger "preparation".
    static Trigger* preparation(PlayerbotAI* botAI) { return new PreparationTrigger(botAI); }
    /// Makes the trigger "cheap shot on player".
    static Trigger* cheap_shot_on_player(PlayerbotAI* botAI) { return new StunPlayerTrigger(botAI, "cheap shot", 0); }
    /// Makes the trigger "kidney shot on player".
    static Trigger* kidney_shot_on_player(PlayerbotAI* botAI) { return new StunPlayerTrigger(botAI, "kidney shot", 4); }
};

/// The actions of a rogue, by name.
class RogueAiObjectContextInternal : public NamedObjectContext<Action>
{
public:
    /// Fills the list of names.
    RogueAiObjectContextInternal()
    {
        creators["riposte"] = &RogueAiObjectContextInternal::riposte;
        creators["mutilate"] = &RogueAiObjectContextInternal::mutilate;
        creators["sinister strike"] = &RogueAiObjectContextInternal::sinister_strike;
        creators["gouge"] = &RogueAiObjectContextInternal::gouge;
        creators["kidney shot"] = &RogueAiObjectContextInternal::kidney_shot;
        creators["rupture"] = &RogueAiObjectContextInternal::rupture;
        creators["slice and dice"] = &RogueAiObjectContextInternal::slice_and_dice;
        creators["hunger for blood"] = &RogueAiObjectContextInternal::hunger_for_blood;
        creators["eviscerate"] = &RogueAiObjectContextInternal::eviscerate;
        creators["vanish"] = &RogueAiObjectContextInternal::vanish;
        creators["evasion"] = &RogueAiObjectContextInternal::evasion;
        creators["cloak of shadows"] = &RogueAiObjectContextInternal::cloak_of_shadows;
        creators["dismantle"] = &RogueAiObjectContextInternal::dismantle;
        creators["kick"] = &RogueAiObjectContextInternal::kick;
        creators["feint"] = &RogueAiObjectContextInternal::feint;
        creators["backstab"] = &RogueAiObjectContextInternal::backstab;
        creators["expose armor"] = &RogueAiObjectContextInternal::expose_armor;
        creators["kick on enemy healer"] = &RogueAiObjectContextInternal::kick_on_enemy_healer;
        creators["blade flurry"] = &RogueAiObjectContextInternal::blade_flurry;
        creators["adrenaline rush"] = &RogueAiObjectContextInternal::adrenaline_rush;
        creators["ambush"] = &RogueAiObjectContextInternal::ambush;
        creators["stealth"] = &RogueAiObjectContextInternal::stealth;
        creators["sprint"] = &RogueAiObjectContextInternal::sprint;
        creators["garrote"] = &RogueAiObjectContextInternal::garrote;
        creators["cheap shot"] = &RogueAiObjectContextInternal::cheap_shot;
        creators["blind"] = &RogueAiObjectContextInternal::blind;
        creators["unstealth"] = &RogueAiObjectContextInternal::unstealth;
        creators["sap"] = &RogueAiObjectContextInternal::sap;
        creators["gouge on attacker"] = &RogueAiObjectContextInternal::gouge_on_attacker;
        creators["deadly throw"] = &RogueAiObjectContextInternal::deadly_throw;
        creators["shiv"] = &RogueAiObjectContextInternal::shiv;
        creators["check stealth"] = &RogueAiObjectContextInternal::check_stealth;
        creators["envenom"] = &RogueAiObjectContextInternal::envenom;
        creators["tricks of the trade on main tank"] = &RogueAiObjectContextInternal::tricks_of_the_trade_on_main_tank;
        creators["use best main hand poison"] = &RogueAiObjectContextInternal::use_best_main_hand_poison;
        creators["use best off hand poison"] = &RogueAiObjectContextInternal::use_best_off_hand_poison;
        creators["fan of knives"] = &RogueAiObjectContextInternal::fan_of_knives;
        creators["killing spree"] = &RogueAiObjectContextInternal::killing_spree;
        creators["cold blood"] = &RogueAiObjectContextInternal::cold_blood;
        creators["pick lock target"] = &RogueAiObjectContextInternal::pick_lock_target;
        creators["hemorrhage"] = &RogueAiObjectContextInternal::hemorrhage;
        creators["ghostly strike"] = &RogueAiObjectContextInternal::ghostly_strike;
        creators["shadowstep"] = &RogueAiObjectContextInternal::shadowstep;
        creators["premeditation"] = &RogueAiObjectContextInternal::premeditation;
        creators["shadow dance"] = &RogueAiObjectContextInternal::shadow_dance;
        creators["preparation"] = &RogueAiObjectContextInternal::preparation;
    }

private:
    /// Makes the action "adrenaline rush".
    static Action* adrenaline_rush(PlayerbotAI* botAI) { return new CastAdrenalineRushAction(botAI); }
    /// Makes the action "blade flurry".
    static Action* blade_flurry(PlayerbotAI* botAI) { return new CastBladeFlurryAction(botAI); }
    /// Makes the action "riposte".
    static Action* riposte(PlayerbotAI* botAI) { return new CastRiposteAction(botAI); }
    /// Makes the action "mutilate".
    static Action* mutilate(PlayerbotAI* botAI) { return new CastMutilateAction(botAI); }
    /// Makes the action "sinister strike".
    static Action* sinister_strike(PlayerbotAI* botAI) { return new CastSinisterStrikeAction(botAI); }
    /// Makes the action "gouge".
    static Action* gouge(PlayerbotAI* botAI) { return new CastGougeAction(botAI); }
    /// Makes the action "kidney shot".
    static Action* kidney_shot(PlayerbotAI* botAI) { return new CastKidneyShotAction(botAI); }
    /// Makes the action "rupture".
    static Action* rupture(PlayerbotAI* botAI) { return new CastRuptureAction(botAI); }
    /// Makes the action "slice and dice".
    static Action* slice_and_dice(PlayerbotAI* botAI) { return new CastSliceAndDiceAction(botAI); }
    /// Makes the action "hunger for blood".
    static Action* hunger_for_blood(PlayerbotAI* botAI) { return new CastHungerForBloodAction(botAI); }
    /// Makes the action "eviscerate".
    static Action* eviscerate(PlayerbotAI* botAI) { return new CastEviscerateAction(botAI); }
    /// Makes the action "vanish".
    static Action* vanish(PlayerbotAI* botAI) { return new CastVanishAction(botAI); }
    /// Makes the action "evasion".
    static Action* evasion(PlayerbotAI* botAI) { return new CastEvasionAction(botAI); }
    /// Makes the action "cloak of shadows".
    static Action* cloak_of_shadows(PlayerbotAI* botAI) { return new CastCloakOfShadowsAction(botAI); }
    /// Makes the action "kick".
    static Action* kick(PlayerbotAI* botAI) { return new CastKickAction(botAI); }
    /// Makes the action "dismantle".
    static Action* dismantle(PlayerbotAI* botAI) { return new CastDismantleAction(botAI); }
    /// Makes the action "feint".
    static Action* feint(PlayerbotAI* botAI) { return new CastFeintAction(botAI); }
    /// Makes the action "backstab".
    static Action* backstab(PlayerbotAI* botAI) { return new CastBackstabAction(botAI); }
    /// Makes the action "expose armor".
    static Action* expose_armor(PlayerbotAI* botAI) { return new CastExposeArmorAction(botAI); }
    /// Makes the action "kick on enemy healer".
    static Action* kick_on_enemy_healer(PlayerbotAI* botAI) { return new CastKickOnEnemyHealerAction(botAI); }
    /// Makes the action "ambush".
    static Action* ambush(PlayerbotAI* botAI) { return new CastAmbushAction(botAI); }
    /// Makes the action "stealth".
    static Action* stealth(PlayerbotAI* botAI) { return new CastStealthAction(botAI); }
    /// Makes the action "sprint".
    static Action* sprint(PlayerbotAI* botAI) { return new CastSprintAction(botAI); }
    /// Makes the action "garrote".
    static Action* garrote(PlayerbotAI* botAI) { return new CastGarroteAction(botAI); }
    /// Makes the action "cheap shot".
    static Action* cheap_shot(PlayerbotAI* botAI) { return new CastCheapShotAction(botAI); }
    /// Makes the action "blind".
    static Action* blind(PlayerbotAI* botAI) { return new CastBlindAction(botAI); }
    /// Makes the action "check stealth".
    static Action* check_stealth(PlayerbotAI* botAI) { return new CheckStealthAction(botAI); }
    /// Makes the action "sap".
    static Action* sap(PlayerbotAI* botAI) { return new CastSapAction(botAI); }
    /// Makes the action "gouge on attacker".
    static Action* gouge_on_attacker(PlayerbotAI* botAI) { return new CastGougeOnAttackerAction(botAI); }
    /// Makes the action "deadly throw".
    static Action* deadly_throw(PlayerbotAI* botAI) { return new CastDeadlyThrowAction(botAI); }
    /// Makes the action "shiv".
    static Action* shiv(PlayerbotAI* botAI) { return new CastShivAction(botAI); }
    /// Makes the action "unstealth".
    static Action* unstealth(PlayerbotAI* botAI) { return new UnstealthAction(botAI); }
    /// Makes the action "envenom".
    static Action* envenom(PlayerbotAI* botAI) { return new CastEnvenomAction(botAI); }
    /// Makes the action "tricks of the trade on main tank".
    static Action* tricks_of_the_trade_on_main_tank(PlayerbotAI* botAI)
    {
        return new CastTricksOfTheTradeOnMainTankAction(botAI);
    }
    /// Makes the action "use best main hand poison".
    static Action* use_best_main_hand_poison(PlayerbotAI* botAI) { return new UseBestMainHandPoisonAction(botAI); }
    /// Makes the action "use best off hand poison".
    static Action* use_best_off_hand_poison(PlayerbotAI* botAI) { return new UseBestOffHandPoisonAction(botAI); }
    /// Makes the action "fan of knives".
    static Action* fan_of_knives(PlayerbotAI* botAI) { return new FanOfKnivesAction(botAI); }
    /// Makes the action "killing spree".
    static Action* killing_spree(PlayerbotAI* botAI) { return new CastKillingSpreeAction(botAI); }
    /// Makes the action "cold blood".
    static Action* cold_blood(PlayerbotAI* botAI) { return new CastColdBloodAction(botAI); }
    /// Makes the action "pick lock target".
    static Action* pick_lock_target(PlayerbotAI* botAI) { return new PickLockTargetAction(botAI); }
    /// Makes the action "hemorrhage".
    static Action* hemorrhage(PlayerbotAI* botAI) { return new CastHemorrhageAction(botAI); }
    /// Makes the action "ghostly strike".
    static Action* ghostly_strike(PlayerbotAI* botAI) { return new CastGhostlyStrikeAction(botAI); }
    /// Makes the action "shadowstep".
    static Action* shadowstep(PlayerbotAI* botAI) { return new CastShadowstepAction(botAI); }
    /// Makes the action "premeditation".
    static Action* premeditation(PlayerbotAI* botAI) { return new CastPremeditationAction(botAI); }
    /// Makes the action "shadow dance".
    static Action* shadow_dance(PlayerbotAI* botAI) { return new CastShadowDanceAction(botAI); }
    /// Makes the action "preparation".
    static Action* preparation(PlayerbotAI* botAI) { return new CastPreparationAction(botAI); }
};

SharedNamedObjectContextList<Strategy> RogueAiObjectContext::sharedStrategyContexts;
SharedNamedObjectContextList<Action> RogueAiObjectContext::sharedActionContexts;
SharedNamedObjectContextList<Trigger> RogueAiObjectContext::sharedTriggerContexts;
SharedNamedObjectContextList<UntypedValue> RogueAiObjectContext::sharedValueContexts;

RogueAiObjectContext::RogueAiObjectContext(PlayerbotAI* botAI)
    : AiObjectContext(botAI, sharedStrategyContexts, sharedActionContexts, sharedTriggerContexts, sharedValueContexts)
{
}

void RogueAiObjectContext::BuildSharedContexts()
{
    BuildSharedStrategyContexts(sharedStrategyContexts);
    BuildSharedActionContexts(sharedActionContexts);
    BuildSharedTriggerContexts(sharedTriggerContexts);
    BuildSharedValueContexts(sharedValueContexts);
}

void RogueAiObjectContext::BuildSharedStrategyContexts(SharedNamedObjectContextList<Strategy>& strategyContexts)
{
    AiObjectContext::BuildSharedStrategyContexts(strategyContexts);
    strategyContexts.Add(new RogueStrategyFactoryInternal());
    strategyContexts.Add(new RogueCombatStrategyFactoryInternal());
}

void RogueAiObjectContext::BuildSharedActionContexts(SharedNamedObjectContextList<Action>& actionContexts)
{
    AiObjectContext::BuildSharedActionContexts(actionContexts);
    actionContexts.Add(new RogueAiObjectContextInternal());
}

void RogueAiObjectContext::BuildSharedTriggerContexts(SharedNamedObjectContextList<Trigger>& triggerContexts)
{
    AiObjectContext::BuildSharedTriggerContexts(triggerContexts);
    triggerContexts.Add(new RogueTriggerFactoryInternal());
}

void RogueAiObjectContext::BuildSharedValueContexts(SharedNamedObjectContextList<UntypedValue>& valueContexts)
{
    AiObjectContext::BuildSharedValueContexts(valueContexts);
}
