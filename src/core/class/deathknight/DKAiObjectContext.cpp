/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "DKAiObjectContext.h"
#include "BloodDKStrategy.h"
#include "DKActions.h"
#include "DKRuneforge.h"
#include "DKTriggers.h"
#include "DeathKnightPullStrategy.h"
#include "FrostDKStrategy.h"
#include "GenericDKNonCombatStrategy.h"
#include "GenericTriggers.h"
#include "Playerbots.h"
#include "UnholyDKStrategy.h"

/// The strategies of a death knight, by name.
class DeathKnightStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    DeathKnightStrategyFactoryInternal()
    {
        creators["nc"] = &DeathKnightStrategyFactoryInternal::nc;
        creators["pull"] = &DeathKnightStrategyFactoryInternal::pull;
        creators["frost aoe"] = &DeathKnightStrategyFactoryInternal::frost_aoe;
        creators["unholy aoe"] = &DeathKnightStrategyFactoryInternal::unholy_aoe;
    }

private:
    /// Makes the strategy "nc".
    static Strategy* nc(PlayerbotAI* botAI) { return new GenericDKNonCombatStrategy(botAI); }
    /// Makes the strategy "pull".
    static Strategy* pull(PlayerbotAI* botAI) { return new DeathKnightPullStrategy(botAI); }
    /// Makes the strategy "frost aoe".
    static Strategy* frost_aoe(PlayerbotAI* botAI) { return new FrostDKAoeStrategy(botAI); }
    /// Makes the strategy "unholy aoe".
    static Strategy* unholy_aoe(PlayerbotAI* botAI) { return new UnholyDKAoeStrategy(botAI); }
};

/// Strategies of a death knight: only one of these at a time.
class DeathKnightCombatStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    DeathKnightCombatStrategyFactoryInternal() : NamedObjectContext<Strategy>(false, true)
    {
        creators["tank"] = &DeathKnightCombatStrategyFactoryInternal::blood;
        creators["blood"] = &DeathKnightCombatStrategyFactoryInternal::blood;
        creators["frost"] = &DeathKnightCombatStrategyFactoryInternal::frost_dps;
        creators["unholy"] = &DeathKnightCombatStrategyFactoryInternal::unholy_dps;
    }

private:
    /// The tree for a tank.
    static Strategy* tank(PlayerbotAI* botAI) { return new BloodDKStrategy(botAI); }
    /// Makes the strategy "tank" and "blood".
    static Strategy* blood(PlayerbotAI* botAI) { return new BloodDKStrategy(botAI); }
    /// Makes the strategy "frost".
    static Strategy* frost_dps(PlayerbotAI* botAI) { return new FrostDKStrategy(botAI); }
    /// Makes the strategy "unholy".
    static Strategy* unholy_dps(PlayerbotAI* botAI) { return new UnholyDKStrategy(botAI); }
};

/// The triggers of a death knight, by name.
class DeathKnightTriggerFactoryInternal : public NamedObjectContext<Trigger>
{
public:
    /// Fills the list of names.
    DeathKnightTriggerFactoryInternal()
    {
        creators["bone shield"] = &DeathKnightTriggerFactoryInternal::bone_shield;
        creators["pestilence glyph"] = &DeathKnightTriggerFactoryInternal::pestilence_glyph;
        creators["plague strike"] = &DeathKnightTriggerFactoryInternal::plague_strike;
        creators["icy touch"] = &DeathKnightTriggerFactoryInternal::icy_touch;
        creators["icy touch 3s"] = &DeathKnightTriggerFactoryInternal::icy_touch_3s;
        creators["dd cd and icy touch 3s"] = &DeathKnightTriggerFactoryInternal::dd_cd_and_icy_touch_3s;
        creators["death coil"] = &DeathKnightTriggerFactoryInternal::death_coil;
        creators["plague strike 3s"] = &DeathKnightTriggerFactoryInternal::plague_strike_3s;
        creators["dd cd and plague strike 3s"] = &DeathKnightTriggerFactoryInternal::dd_cd_and_plague_strike_3s;
        creators["horn of winter"] = &DeathKnightTriggerFactoryInternal::horn_of_winter;
        creators["can runeforge"] = &DeathKnightTriggerFactoryInternal::can_runeforge;
        creators["mind freeze"] = &DeathKnightTriggerFactoryInternal::mind_freeze;
        creators["anti-magic shell"] = &DeathKnightTriggerFactoryInternal::anti_magic_shell;
        creators["mind freeze on enemy healer"] = &DeathKnightTriggerFactoryInternal::mind_freeze_on_enemy_healer;
        creators["rune strike"] = &DeathKnightTriggerFactoryInternal::rune_strike;
        creators["strangulate"] = &DeathKnightTriggerFactoryInternal::strangulate;
        creators["strangulate on enemy healer"] = &DeathKnightTriggerFactoryInternal::strangulate_on_enemy_healer;
        creators["blood tap"] = &DeathKnightTriggerFactoryInternal::blood_tap;
        creators["raise dead"] = &DeathKnightTriggerFactoryInternal::raise_dead;
        creators["raise ally"] = &DeathKnightTriggerFactoryInternal::raise_ally;
        creators["chains of ice"] = &DeathKnightTriggerFactoryInternal::chains_of_ice;
        creators["death grip"] = &DeathKnightTriggerFactoryInternal::death_grip;
        creators["unbreakable armor"] = &DeathKnightTriggerFactoryInternal::unbreakable_armor;
        creators["deathchill"] = &DeathKnightTriggerFactoryInternal::deathchill;
        creators["hungering cold"] = &DeathKnightTriggerFactoryInternal::hungering_cold;
        creators["high blood rune"] = &DeathKnightTriggerFactoryInternal::high_blood_rune;
        creators["high frost rune"] = &DeathKnightTriggerFactoryInternal::high_frost_rune;
        creators["high unholy rune"] = &DeathKnightTriggerFactoryInternal::high_unholy_rune;
        creators["no rune"] = &DeathKnightTriggerFactoryInternal::no_rune;
        creators["freezing fog"] = &DeathKnightTriggerFactoryInternal::freezing_fog;
        creators["no desolation"] = &DeathKnightTriggerFactoryInternal::no_desolation;
        creators["dd cd and no desolation"] = &DeathKnightTriggerFactoryInternal::dd_cd_and_no_desolation;
        creators["death and decay cooldown"] = &DeathKnightTriggerFactoryInternal::death_and_decay_cooldown;
        creators["army of the dead"] = &DeathKnightTriggerFactoryInternal::army_of_the_dead;
        creators["hysteria"] = &DeathKnightTriggerFactoryInternal::hysteria;
    }

private:
    /// Makes the trigger "bone shield".
    static Trigger* bone_shield(PlayerbotAI* botAI) { return new BoneShieldTrigger(botAI); }
    /// Makes the trigger "pestilence glyph".
    static Trigger* pestilence_glyph(PlayerbotAI* botAI) { return new PestilenceGlyphTrigger(botAI); }
    /// Makes the trigger "plague strike".
    static Trigger* plague_strike(PlayerbotAI* botAI) { return new PlagueStrikeDebuffTrigger(botAI); }
    /// Makes the trigger "plague strike 3s".
    static Trigger* plague_strike_3s(PlayerbotAI* botAI) { return new PlagueStrike3sDebuffTrigger(botAI); }
    /// Makes the trigger "dd cd and plague strike 3s".
    static Trigger* dd_cd_and_plague_strike_3s(PlayerbotAI* botAI)
    {
        return new TwoTriggers(botAI, "death and decay cooldown", "plague strike 3s");
    }
    /// Makes the trigger "icy touch".
    static Trigger* icy_touch(PlayerbotAI* botAI) { return new IcyTouchDebuffTrigger(botAI); }
    /// Makes the trigger "icy touch 3s".
    static Trigger* icy_touch_3s(PlayerbotAI* botAI) { return new IcyTouch3sDebuffTrigger(botAI); }
    /// Makes the trigger "dd cd and icy touch 3s".
    static Trigger* dd_cd_and_icy_touch_3s(PlayerbotAI* botAI)
    {
        return new TwoTriggers(botAI, "death and decay cooldown", "icy touch 3s");
    }
    /// Makes the trigger "death coil".
    static Trigger* death_coil(PlayerbotAI* botAI) { return new DeathCoilTrigger(botAI); }
    /// Makes the trigger "horn of winter".
    static Trigger* horn_of_winter(PlayerbotAI* botAI) { return new HornOfWinterTrigger(botAI); }
    /// Makes the trigger "can runeforge".
    static Trigger* can_runeforge(PlayerbotAI* botAI) { return new CanRuneforgeTrigger(botAI); }
    /// Makes the trigger "mind freeze".
    static Trigger* mind_freeze(PlayerbotAI* botAI) { return new MindFreezeInterruptSpellTrigger(botAI); }
    /// Makes the trigger "anti-magic shell".
    static Trigger* anti_magic_shell(PlayerbotAI* botAI) { return new AntiMagicShellTrigger(botAI); }
    /// Makes the trigger "rune strike".
    static Trigger* rune_strike(PlayerbotAI* botAI) { return new RuneStrikeTrigger(botAI); }
    /// Makes the trigger "mind freeze on enemy healer".
    static Trigger* mind_freeze_on_enemy_healer(PlayerbotAI* botAI)
    {
        return new MindFreezeOnEnemyHealerTrigger(botAI);
    }
    /// Makes the trigger "strangulate".
    static Trigger* strangulate(PlayerbotAI* botAI) { return new StrangulateInterruptSpellTrigger(botAI); }
    /// Makes the trigger "strangulate on enemy healer".
    static Trigger* strangulate_on_enemy_healer(PlayerbotAI* botAI)
    {
        return new StrangulateOnEnemyHealerTrigger(botAI);
    }
    /// Makes the trigger "blood tap".
    static Trigger* blood_tap(PlayerbotAI* botAI) { return new BloodTapTrigger(botAI); }
    /// Makes the trigger "raise dead".
    static Trigger* raise_dead(PlayerbotAI* botAI) { return new RaiseDeadTrigger(botAI); }
    /// Makes the trigger "raise ally".
    static Trigger* raise_ally(PlayerbotAI* botAI) { return new RaiseAllyTrigger(botAI); }
    /// Makes the trigger "chains of ice".
    static Trigger* chains_of_ice(PlayerbotAI* botAI) { return new ChainsOfIceTrigger(botAI); }
    /// Makes the trigger "death grip".
    static Trigger* death_grip(PlayerbotAI* botAI) { return new DeathGripTrigger(botAI); }
    /// Makes the trigger "unbreakable armor".
    static Trigger* unbreakable_armor(PlayerbotAI* botAI) { return new UnbreakableArmorTrigger(botAI); }
    /// Makes the trigger "deathchill".
    static Trigger* deathchill(PlayerbotAI* botAI) { return new DeathchillTrigger(botAI); }
    /// Makes the trigger "hungering cold".
    static Trigger* hungering_cold(PlayerbotAI* botAI) { return new HungeringColdTrigger(botAI); }
    /// Makes the trigger "high blood rune".
    static Trigger* high_blood_rune(PlayerbotAI* botAI) { return new HighBloodRuneTrigger(botAI); }
    /// Makes the trigger "high frost rune".
    static Trigger* high_frost_rune(PlayerbotAI* botAI) { return new HighFrostRuneTrigger(botAI); }
    /// Makes the trigger "high unholy rune".
    static Trigger* high_unholy_rune(PlayerbotAI* botAI) { return new HighUnholyRuneTrigger(botAI); }
    /// Makes the trigger "no rune".
    static Trigger* no_rune(PlayerbotAI* botAI) { return new NoRuneTrigger(botAI); }
    /// Makes the trigger "freezing fog".
    static Trigger* freezing_fog(PlayerbotAI* botAI) { return new FreezingFogTrigger(botAI); }
    /// Makes the trigger "no desolation".
    static Trigger* no_desolation(PlayerbotAI* botAI) { return new DesolationTrigger(botAI); }
    /// Makes the trigger "dd cd and no desolation".
    static Trigger* dd_cd_and_no_desolation(PlayerbotAI* botAI)
    {
        return new TwoTriggers(botAI, "death and decay cooldown", "no desolation");
    }
    /// Makes the trigger "death and decay cooldown".
    static Trigger* death_and_decay_cooldown(PlayerbotAI* botAI) { return new DeathAndDecayCooldownTrigger(botAI); }
    /// Makes the trigger "army of the dead".
    static Trigger* army_of_the_dead(PlayerbotAI* botAI) { return new ArmyOfTheDeadTrigger(botAI); }
    /// Makes the trigger "hysteria".
    static Trigger* hysteria(PlayerbotAI* botAI) { return new HysteriaTrigger(botAI); }
};

/// The actions of a death knight, by name.
class DeathKnightAiObjectContextInternal : public NamedObjectContext<Action>
{
public:
    /// Fills the list of names.
    DeathKnightAiObjectContextInternal()
    {
        // Unholy
        creators["bone shield"] = &DeathKnightAiObjectContextInternal::bone_shield;
        creators["plague strike"] = &DeathKnightAiObjectContextInternal::plague_strike;
        creators["death grip"] = &DeathKnightAiObjectContextInternal::death_grip;
        creators["death coil"] = &DeathKnightAiObjectContextInternal::death_coil;
        creators["death strike"] = &DeathKnightAiObjectContextInternal::death_strike;
        creators["scourge strike"] = &DeathKnightAiObjectContextInternal::scourge_strike;
        creators["death and decay"] = &DeathKnightAiObjectContextInternal::death_and_decay;
        creators["unholy presence"] = &DeathKnightAiObjectContextInternal::unholy_presence;
        creators["raise dead"] = &DeathKnightAiObjectContextInternal::raise_dead;
        creators["raise ally"] = &DeathKnightAiObjectContextInternal::raise_ally;
        creators["army of the dead"] = &DeathKnightAiObjectContextInternal::army_of_the_dead;
        creators["summon gargoyle"] = &DeathKnightAiObjectContextInternal::summon_gargoyle;
        creators["anti-magic shell"] = &DeathKnightAiObjectContextInternal::anti_magic_shell;
        creators["anti-magic zone"] = &DeathKnightAiObjectContextInternal::anti_magic_zone;
        creators["ghoul frenzy"] = &DeathKnightAiObjectContextInternal::ghoul_frenzy;
        creators["corpse explosion"] = &DeathKnightAiObjectContextInternal::corpse_explosion;
        // Frost
        creators["icy touch"] = &DeathKnightAiObjectContextInternal::icy_touch;
        creators["obliterate"] = &DeathKnightAiObjectContextInternal::obliterate;
        creators["howling blast"] = &DeathKnightAiObjectContextInternal::howling_blast;
        creators["frost strike"] = &DeathKnightAiObjectContextInternal::frost_strike;
        creators["chains of ice"] = &DeathKnightAiObjectContextInternal::chains_of_ice;
        creators["rune strike"] = &DeathKnightAiObjectContextInternal::rune_strike;
        // creators["icy clutch"] = &DeathKnightAiObjectContextInternal::icy_clutch;
        creators["horn of winter"] = &DeathKnightAiObjectContextInternal::horn_of_winter;
        creators["runeforge"] = &DeathKnightAiObjectContextInternal::runeforge;
        creators["frost presence"] = &DeathKnightAiObjectContextInternal::frost_presence;
        creators["deathchill"] = &DeathKnightAiObjectContextInternal::deathchill;
        creators["icebound fortitude"] = &DeathKnightAiObjectContextInternal::icebound_fortitude;
        creators["mind freeze"] = &DeathKnightAiObjectContextInternal::mind_freeze;
        creators["mind freeze on enemy healer"] = &DeathKnightAiObjectContextInternal::mind_freeze_on_enemy_healer;
        creators["empower rune weapon"] = &DeathKnightAiObjectContextInternal::empower_rune_weapon;
        creators["hungering cold"] = &DeathKnightAiObjectContextInternal::hungering_cold;
        creators["lichborne"] = &DeathKnightAiObjectContextInternal::lichborne;
        creators["unbreakable armor"] = &DeathKnightAiObjectContextInternal::unbreakable_armor;
        // blood
        creators["blood strike"] = &DeathKnightAiObjectContextInternal::blood_strike;
        creators["blood tap"] = &DeathKnightAiObjectContextInternal::blood_tap;
        creators["pestilence"] = &DeathKnightAiObjectContextInternal::pestilence;
        creators["strangulate"] = &DeathKnightAiObjectContextInternal::strangulate;
        creators["strangulate on enemy healer"] = &DeathKnightAiObjectContextInternal::strangulate_on_enemy_healer;
        creators["blood boil"] = &DeathKnightAiObjectContextInternal::blood_boil;
        creators["heart strike"] = &DeathKnightAiObjectContextInternal::heart_strike;
        creators["mark of blood"] = &DeathKnightAiObjectContextInternal::mark_of_blood;
        creators["blood presence"] = &DeathKnightAiObjectContextInternal::blood_presence;
        creators["rune tap"] = &DeathKnightAiObjectContextInternal::rune_tap;
        creators["vampiric blood"] = &DeathKnightAiObjectContextInternal::vampiric_blood;
        creators["death pact"] = &DeathKnightAiObjectContextInternal::death_pact;
        creators["hysteria"] = &DeathKnightAiObjectContextInternal::hysteria;
        creators["dancing rune weapon"] = &DeathKnightAiObjectContextInternal::dancing_rune_weapon;
        creators["dark command"] = &DeathKnightAiObjectContextInternal::dark_command;
    }

private:
    // Unholy
    /// Makes the action "bone shield".
    static Action* bone_shield(PlayerbotAI* botAI) { return new CastBoneShieldAction(botAI); }
    /// Makes the action "plague strike".
    static Action* plague_strike(PlayerbotAI* botAI) { return new CastPlagueStrikeAction(botAI); }
    /// Makes the action "death grip".
    static Action* death_grip(PlayerbotAI* botAI) { return new CastDeathGripAction(botAI); }
    /// Makes the action "death coil".
    static Action* death_coil(PlayerbotAI* botAI) { return new CastDeathCoilAction(botAI); }
    /// Makes the action "death strike".
    static Action* death_strike(PlayerbotAI* botAI) { return new CastDeathStrikeAction(botAI); }
    /// Makes the action "scourge strike".
    static Action* scourge_strike(PlayerbotAI* botAI) { return new CastScourgeStrikeAction(botAI); }
    /// Makes the action "death and decay".
    static Action* death_and_decay(PlayerbotAI* botAI) { return new CastDeathAndDecayAction(botAI); }
    /// Makes the action "unholy presence".
    static Action* unholy_presence(PlayerbotAI* botAI) { return new CastUnholyPresenceAction(botAI); }
    /// Makes the action "raise dead".
    static Action* raise_dead(PlayerbotAI* botAI) { return new CastRaiseDeadAction(botAI); }
    /// Makes the action "raise ally".
    static Action* raise_ally(PlayerbotAI* botAI) { return new CastRaiseAllyAction(botAI); }
    /// Makes the action "army of the dead".
    static Action* army_of_the_dead(PlayerbotAI* botAI) { return new CastArmyOfTheDeadAction(botAI); }
    /// Makes the action "summon gargoyle".
    static Action* summon_gargoyle(PlayerbotAI* botAI) { return new CastSummonGargoyleAction(botAI); }
    /// Makes the action "anti-magic shell".
    static Action* anti_magic_shell(PlayerbotAI* botAI) { return new CastAntiMagicShellAction(botAI); }
    /// Makes the action "anti-magic zone".
    static Action* anti_magic_zone(PlayerbotAI* botAI) { return new CastAntiMagicZoneAction(botAI); }
    /// Makes the action "ghoul frenzy".
    static Action* ghoul_frenzy(PlayerbotAI* botAI) { return new CastGhoulFrenzyAction(botAI); }
    /// Makes the action "corpse explosion".
    static Action* corpse_explosion(PlayerbotAI* botAI) { return new CastCorpseExplosionAction(botAI); }
    // Frost
    /// Makes the action "icy touch".
    static Action* icy_touch(PlayerbotAI* botAI) { return new CastIcyTouchAction(botAI); }
    /// Makes the action "obliterate".
    static Action* obliterate(PlayerbotAI* botAI) { return new CastObliterateAction(botAI); }
    /// Makes the action "howling blast".
    static Action* howling_blast(PlayerbotAI* botAI) { return new CastHowlingBlastAction(botAI); }
    /// Makes the action "frost strike".
    static Action* frost_strike(PlayerbotAI* botAI) { return new CastFrostStrikeAction(botAI); }
    /// Makes the action "chains of ice".
    static Action* chains_of_ice(PlayerbotAI* botAI) { return new CastChainsOfIceAction(botAI); }
    /// Makes the action "rune strike".
    static Action* rune_strike(PlayerbotAI* botAI) { return new CastRuneStrikeAction(botAI); }
    // static Action* icy_clutch(PlayerbotAI* botAI) { return new CastIcyClutchAction(botAI); }
    /// Makes the action "horn of winter".
    static Action* horn_of_winter(PlayerbotAI* botAI) { return new CastHornOfWinterAction(botAI); }
    /// Makes the action "runeforge".
    static Action* runeforge(PlayerbotAI* botAI) { return new RuneforgeAction(botAI); }
    /// Makes the action "frost presence".
    static Action* frost_presence(PlayerbotAI* botAI) { return new CastFrostPresenceAction(botAI); }
    /// Makes the action "deathchill".
    static Action* deathchill(PlayerbotAI* botAI) { return new CastDeathchillAction(botAI); }
    /// Makes the action "icebound fortitude".
    static Action* icebound_fortitude(PlayerbotAI* botAI) { return new CastIceboundFortitudeAction(botAI); }
    /// Makes the action "mind freeze".
    static Action* mind_freeze(PlayerbotAI* botAI) { return new CastMindFreezeAction(botAI); }
    /// Makes the action "empower rune weapon".
    static Action* empower_rune_weapon(PlayerbotAI* botAI) { return new CastEmpowerRuneWeaponAction(botAI); }
    /// Makes the action "hungering cold".
    static Action* hungering_cold(PlayerbotAI* botAI) { return new CastHungeringColdAction(botAI); }
    /// Makes the action "lichborne".
    static Action* lichborne(PlayerbotAI* botAI) { return new CastLichborneAction(botAI); }
    /// Makes the action "unbreakable armor".
    static Action* unbreakable_armor(PlayerbotAI* botAI) { return new CastUnbreakableArmorAction(botAI); }
    // blood
    /// Makes the action "blood strike".
    static Action* blood_strike(PlayerbotAI* botAI) { return new CastBloodStrikeAction(botAI); }
    /// Makes the action "blood tap".
    static Action* blood_tap(PlayerbotAI* botAI) { return new CastBloodTapAction(botAI); }
    /// Makes the action "pestilence".
    static Action* pestilence(PlayerbotAI* botAI) { return new CastPestilenceAction(botAI); }
    /// Makes the action "strangulate".
    static Action* strangulate(PlayerbotAI* botAI) { return new CastStrangulateAction(botAI); }
    /// Makes the action "strangulate on enemy healer".
    static Action* strangulate_on_enemy_healer(PlayerbotAI* botAI)
    {
        return new CastStrangulateOnEnemyHealerAction(botAI);
    }
    /// Makes the action "blood boil".
    static Action* blood_boil(PlayerbotAI* botAI) { return new CastBloodBoilAction(botAI); }
    /// Makes the action "heart strike".
    static Action* heart_strike(PlayerbotAI* botAI) { return new CastHeartStrikeAction(botAI); }
    /// Makes the action "mark of blood".
    static Action* mark_of_blood(PlayerbotAI* botAI) { return new CastMarkOfBloodAction(botAI); }
    /// Makes the action "blood presence".
    static Action* blood_presence(PlayerbotAI* botAI) { return new CastBloodPresenceAction(botAI); }
    /// Makes the action "rune tap".
    static Action* rune_tap(PlayerbotAI* botAI) { return new CastRuneTapAction(botAI); }
    /// Makes the action "vampiric blood".
    static Action* vampiric_blood(PlayerbotAI* botAI) { return new CastVampiricBloodAction(botAI); }
    /// Makes the action "death pact".
    static Action* death_pact(PlayerbotAI* botAI) { return new CastDeathPactAction(botAI); }
    /// Makes the action "hysteria".
    static Action* hysteria(PlayerbotAI* botAI) { return new CastHysteriaAction(botAI); }
    /// Makes the action "dancing rune weapon".
    static Action* dancing_rune_weapon(PlayerbotAI* botAI) { return new CastDancingRuneWeaponAction(botAI); }
    /// Makes the action "dark command".
    static Action* dark_command(PlayerbotAI* botAI) { return new CastDarkCommandAction(botAI); }
    /// Makes the action "mind freeze on enemy healer".
    static Action* mind_freeze_on_enemy_healer(PlayerbotAI* botAI)
    {
        return new CastMindFreezeOnEnemyHealerAction(botAI);
    }
};

SharedNamedObjectContextList<Strategy> DKAiObjectContext::sharedStrategyContexts;
SharedNamedObjectContextList<Action> DKAiObjectContext::sharedActionContexts;
SharedNamedObjectContextList<Trigger> DKAiObjectContext::sharedTriggerContexts;
SharedNamedObjectContextList<UntypedValue> DKAiObjectContext::sharedValueContexts;

DKAiObjectContext::DKAiObjectContext(PlayerbotAI* botAI)
    : AiObjectContext(botAI, sharedStrategyContexts, sharedActionContexts, sharedTriggerContexts, sharedValueContexts)
{
}

void DKAiObjectContext::BuildSharedContexts()
{
    BuildSharedStrategyContexts(sharedStrategyContexts);
    BuildSharedActionContexts(sharedActionContexts);
    BuildSharedTriggerContexts(sharedTriggerContexts);
    BuildSharedValueContexts(sharedValueContexts);
}

void DKAiObjectContext::BuildSharedStrategyContexts(SharedNamedObjectContextList<Strategy>& strategyContexts)
{
    AiObjectContext::BuildSharedStrategyContexts(strategyContexts);
    strategyContexts.Add(new DeathKnightStrategyFactoryInternal());
    strategyContexts.Add(new DeathKnightCombatStrategyFactoryInternal());
}

void DKAiObjectContext::BuildSharedActionContexts(SharedNamedObjectContextList<Action>& actionContexts)
{
    AiObjectContext::BuildSharedActionContexts(actionContexts);
    actionContexts.Add(new DeathKnightAiObjectContextInternal());
}

void DKAiObjectContext::BuildSharedTriggerContexts(SharedNamedObjectContextList<Trigger>& triggerContexts)
{
    AiObjectContext::BuildSharedTriggerContexts(triggerContexts);
    triggerContexts.Add(new DeathKnightTriggerFactoryInternal());
}

void DKAiObjectContext::BuildSharedValueContexts(SharedNamedObjectContextList<UntypedValue>& valueContexts)
{
    AiObjectContext::BuildSharedValueContexts(valueContexts);
}
