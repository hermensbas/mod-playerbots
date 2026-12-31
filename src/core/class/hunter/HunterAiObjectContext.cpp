/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "HunterAiObjectContext.h"
#include "BeastMasteryHunterStrategy.h"
#include "GenericHunterNonCombatStrategy.h"
#include "GenericHunterStrategy.h"
#include "HunterActions.h"
#include "HunterBuffStrategies.h"
#include "HunterTriggers.h"
#include "MarksmanshipHunterStrategy.h"
#include "NamedObjectContext.h"
#include "Playerbots.h"
#include "PullStrategy.h"
#include "SurvivalHunterStrategy.h"

/// The strategies of a hunter, by name.
class HunterStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    HunterStrategyFactoryInternal()
    {
        creators["nc"] = &HunterStrategyFactoryInternal::nc;
        creators["pet"] = &HunterStrategyFactoryInternal::pet;
        creators["cc"] = &HunterStrategyFactoryInternal::cc;
        creators["trap weave"] = &HunterStrategyFactoryInternal::trap_weave;
        creators["bm"] = &HunterStrategyFactoryInternal::beast_mastery;
        creators["mm"] = &HunterStrategyFactoryInternal::marksmanship;
        creators["surv"] = &HunterStrategyFactoryInternal::survival;
        creators["aoe"] = &HunterStrategyFactoryInternal::aoe;
        creators["pull"] = &HunterStrategyFactoryInternal::pull;
    }

private:
    /// Makes the strategy "nc".
    static Strategy* nc(PlayerbotAI* botAI) { return new GenericHunterNonCombatStrategy(botAI); }
    /// Makes the strategy "pet".
    static Strategy* pet(PlayerbotAI* botAI) { return new HunterPetStrategy(botAI); }
    /// Makes the strategy "pull".
    static Strategy* pull(PlayerbotAI* botAI)
    {
        return new PullStrategy(botAI, botAI->HasSpell("steady shot") ? "steady shot" : "arcane shot",
                                "misdirection on main tank");
    }
    /// Makes the strategy "cc".
    static Strategy* cc(PlayerbotAI* botAI) { return new HunterCcStrategy(botAI); }
    /// Makes the strategy "trap weave".
    static Strategy* trap_weave(PlayerbotAI* botAI) { return new HunterTrapWeaveStrategy(botAI); }
    /// Makes the strategy "bm".
    static Strategy* beast_mastery(PlayerbotAI* botAI) { return new BeastMasteryHunterStrategy(botAI); }
    /// Makes the strategy "mm".
    static Strategy* marksmanship(PlayerbotAI* botAI) { return new MarksmanshipHunterStrategy(botAI); }
    /// Makes the strategy "surv".
    static Strategy* survival(PlayerbotAI* botAI) { return new SurvivalHunterStrategy(botAI); }
    /// Makes the strategy "aoe".
    static Strategy* aoe(PlayerbotAI* botAI) { return new AoEHunterStrategy(botAI); }
};

/// Strategies of a hunter: only one of these at a time.
class HunterBuffStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    HunterBuffStrategyFactoryInternal() : NamedObjectContext<Strategy>(false, true)
    {
        creators["bspeed"] = &HunterBuffStrategyFactoryInternal::bspeed;
        creators["bdps"] = &HunterBuffStrategyFactoryInternal::bdps;
        creators["rnature"] = &HunterBuffStrategyFactoryInternal::rnature;
    }

private:
    /// Makes the strategy "bspeed".
    static Strategy* bspeed(PlayerbotAI* botAI) { return new HunterBuffSpeedStrategy(botAI); }
    /// Makes the strategy "bdps".
    static Strategy* bdps(PlayerbotAI* botAI) { return new HunterBuffDpsStrategy(botAI); }
    /// Makes the strategy "rnature".
    static Strategy* rnature(PlayerbotAI* botAI) { return new HunterNatureResistanceStrategy(botAI); }
};

/// The triggers of a hunter, by name.
class HunterTriggerFactoryInternal : public NamedObjectContext<Trigger>
{
public:
    /// Fills the list of names.
    HunterTriggerFactoryInternal()
    {
        creators["black arrow"] = &HunterTriggerFactoryInternal::black_arrow;
        creators["no stings"] = &HunterTriggerFactoryInternal::NoStings;
        creators["hunters pet dead"] = &HunterTriggerFactoryInternal::hunters_pet_dead;
        creators["hunters pet low health"] = &HunterTriggerFactoryInternal::hunters_pet_low_health;
        creators["hunters pet medium health"] = &HunterTriggerFactoryInternal::hunters_pet_medium_health;
        creators["hunter's mark"] = &HunterTriggerFactoryInternal::hunters_mark;
        creators["freezing trap"] = &HunterTriggerFactoryInternal::freezing_trap;
        creators["rapid fire"] = &HunterTriggerFactoryInternal::rapid_fire;
        creators["aspect of the pack"] = &HunterTriggerFactoryInternal::aspect_of_the_pack;
        creators["aspect of the dragonhawk"] = &HunterTriggerFactoryInternal::aspect_of_the_dragonhawk;
        creators["aspect of the wild"] = &HunterTriggerFactoryInternal::aspect_of_the_wild;
        creators["aspect of the viper"] = &HunterTriggerFactoryInternal::aspect_of_the_viper;
        creators["trueshot aura"] = &HunterTriggerFactoryInternal::trueshot_aura;
        creators["no track"] = &HunterTriggerFactoryInternal::no_track;
        creators["serpent sting on attacker"] = &HunterTriggerFactoryInternal::serpent_sting_on_attacker;
        creators["pet not happy"] = &HunterTriggerFactoryInternal::pet_not_happy;
        creators["concussive shot on snare target"] = &HunterTriggerFactoryInternal::concussive_shot_on_snare_target;
        creators["scare beast"] = &HunterTriggerFactoryInternal::scare_beast;
        creators["low ammo"] = &HunterTriggerFactoryInternal::low_ammo;
        creators["no ammo"] = &HunterTriggerFactoryInternal::no_ammo;
        creators["tranquilizing shot enrage"] = &HunterTriggerFactoryInternal::remove_enrage;
        creators["tranquilizing shot magic"] = &HunterTriggerFactoryInternal::remove_magic;
        creators["immolation trap no cd"] = &HunterTriggerFactoryInternal::immolation_trap_no_cd;
        creators["kill command"] = &HunterTriggerFactoryInternal::kill_command;
        creators["explosive shot"] = &HunterTriggerFactoryInternal::explosive_shot;
        creators["lock and load"] = &HunterTriggerFactoryInternal::lock_and_load;
        creators["silencing shot"] = &HunterTriggerFactoryInternal::silencing_shot;
        creators["silencing shot on enemy healer"] = &HunterTriggerFactoryInternal::silencing_shot_on_enemy_healer;
        creators["stealthed nearby"] = &HunterTriggerFactoryInternal::stealthed_nearby;
        creators["master's call"] = &HunterTriggerFactoryInternal::masters_call;
        creators["switch to melee"] = &HunterTriggerFactoryInternal::switch_to_melee;
        creators["switch to ranged"] = &HunterTriggerFactoryInternal::switch_to_ranged;
        creators["cheetah with flag"] = &HunterTriggerFactoryInternal::cheetah_with_flag;
        creators["cheetah without flag"] = &HunterTriggerFactoryInternal::cheetah_without_flag;
        creators["feign death over"] = &HunterTriggerFactoryInternal::feign_death_over;
        creators["no pet to call"] = &HunterTriggerFactoryInternal::no_pet_to_call;
        creators["wyvern sting"] = &HunterTriggerFactoryInternal::wyvern_sting;
        creators["intimidation"] = &HunterTriggerFactoryInternal::intimidation;
        creators["volley channel check"] = &HunterTriggerFactoryInternal::volley_channel_check;
    }

private:
    /// Makes the trigger "auto shot".
    static Trigger* auto_shot(PlayerbotAI* botAI) { return new AutoShotTrigger(botAI); }
    /// Makes the trigger "scare beast".
    static Trigger* scare_beast(PlayerbotAI* botAI) { return new ScareBeastTrigger(botAI); }
    /// Makes the trigger "concussive shot on snare target".
    static Trigger* concussive_shot_on_snare_target(PlayerbotAI* botAI)
    {
        return new ConcussiveShotOnSnareTargetTrigger(botAI);
    }
    /// Makes the trigger "pet not happy".
    static Trigger* pet_not_happy(PlayerbotAI* botAI) { return new HunterPetNotHappy(botAI); }
    /// Makes the trigger "serpent sting on attacker".
    static Trigger* serpent_sting_on_attacker(PlayerbotAI* botAI) { return new SerpentStingOnAttackerTrigger(botAI); }
    /// Makes the trigger "trueshot aura".
    static Trigger* trueshot_aura(PlayerbotAI* botAI) { return new TrueshotAuraTrigger(botAI); }
    /// Makes the trigger "no track".
    static Trigger* no_track(PlayerbotAI* botAI) { return new NoTrackTrigger(botAI); }
    /// Makes the trigger "aspect of the viper".
    static Trigger* aspect_of_the_viper(PlayerbotAI* botAI) { return new HunterAspectOfTheViperTrigger(botAI); }
    /// Makes the trigger "black arrow".
    static Trigger* black_arrow(PlayerbotAI* botAI) { return new BlackArrowTrigger(botAI); }
    /// Makes the trigger "no stings".
    static Trigger* NoStings(PlayerbotAI* botAI) { return new HunterNoStingsActiveTrigger(botAI); }
    /// Makes the trigger "hunters pet dead".
    static Trigger* hunters_pet_dead(PlayerbotAI* botAI) { return new HuntersPetDeadTrigger(botAI); }
    /// Makes the trigger "hunters pet low health".
    static Trigger* hunters_pet_low_health(PlayerbotAI* botAI) { return new HuntersPetLowHealthTrigger(botAI); }
    /// Makes the trigger "hunters pet medium health".
    static Trigger* hunters_pet_medium_health(PlayerbotAI* botAI) { return new HuntersPetMediumHealthTrigger(botAI); }
    /// Makes the trigger "hunter's mark".
    static Trigger* hunters_mark(PlayerbotAI* botAI) { return new HuntersMarkTrigger(botAI); }
    /// Makes the trigger "freezing trap".
    static Trigger* freezing_trap(PlayerbotAI* botAI) { return new FreezingTrapTrigger(botAI); }
    /// Makes the trigger "master's call".
    static Trigger* masters_call(PlayerbotAI* botAI) { return new MastersCallTrigger(botAI); }
    /// Makes the trigger "aspect of the pack".
    static Trigger* aspect_of_the_pack(PlayerbotAI* botAI) { return new HunterAspectOfThePackTrigger(botAI); }
    /// Makes the trigger "rapid fire".
    static Trigger* rapid_fire(PlayerbotAI* botAI) { return new RapidFireTrigger(botAI); }
    /// Makes the trigger "aspect of the dragonhawk".
    static Trigger* aspect_of_the_dragonhawk(PlayerbotAI* botAI)
    {
        return new HunterAspectOfTheDragonhawkTrigger(botAI);
    }
    /// Makes the trigger "aspect of the wild".
    static Trigger* aspect_of_the_wild(PlayerbotAI* botAI) { return new HunterAspectOfTheWildTrigger(botAI); }
    /// Makes the trigger "low ammo".
    static Trigger* low_ammo(PlayerbotAI* botAI) { return new HunterLowAmmoTrigger(botAI); }
    /// Makes the trigger "no ammo".
    static Trigger* no_ammo(PlayerbotAI* botAI) { return new HunterNoAmmoTrigger(botAI); }
    /// Makes the trigger "tranquilizing shot enrage".
    static Trigger* remove_enrage(PlayerbotAI* botAI) { return new TargetRemoveEnrageTrigger(botAI); }
    /// Makes the trigger "tranquilizing shot magic".
    static Trigger* remove_magic(PlayerbotAI* botAI) { return new TargetRemoveMagicTrigger(botAI); }
    /// Makes the trigger "immolation trap no cd".
    static Trigger* immolation_trap_no_cd(PlayerbotAI* botAI) { return new ImmolationTrapNoCdTrigger(botAI); }
    /// Makes the trigger "kill command".
    static Trigger* kill_command(PlayerbotAI* botAI) { return new KillCommandTrigger(botAI); }
    /// Makes the trigger "explosive shot".
    static Trigger* explosive_shot(PlayerbotAI* botAI) { return new ExplosiveShotTrigger(botAI); }
    /// Makes the trigger "lock and load".
    static Trigger* lock_and_load(PlayerbotAI* botAI) { return new LockAndLoadTrigger(botAI); }
    /// Makes the trigger "silencing shot".
    static Trigger* silencing_shot(PlayerbotAI* botAI) { return new SilencingShotTrigger(botAI); }
    /// Makes the trigger "silencing shot on enemy healer".
    static Trigger* silencing_shot_on_enemy_healer(PlayerbotAI* botAI)
    {
        return new SilencingShotOnEnemyHealerTrigger(botAI);
    }
    /// Makes the trigger "stealthed nearby".
    static Trigger* stealthed_nearby(PlayerbotAI* botAI) { return new StealthedNearbyTrigger(botAI); }
    /// Makes the trigger "switch to melee".
    static Trigger* switch_to_melee(PlayerbotAI* botAI) { return new SwitchToMeleeTrigger(botAI); }
    /// Makes the trigger "switch to ranged".
    static Trigger* switch_to_ranged(PlayerbotAI* botAI) { return new SwitchToRangedTrigger(botAI); }
    /// Makes the trigger "cheetah with flag".
    static Trigger* cheetah_with_flag(PlayerbotAI* botAI) { return new CheetahWithFlagTrigger(botAI); }
    /// Makes the trigger "cheetah without flag".
    static Trigger* cheetah_without_flag(PlayerbotAI* botAI) { return new CheetahWithoutFlagTrigger(botAI); }
    /// Makes the trigger "feign death over".
    static Trigger* feign_death_over(PlayerbotAI* botAI) { return new FeignDeathOverTrigger(botAI); }
    /// Makes the trigger "no pet to call".
    static Trigger* no_pet_to_call(PlayerbotAI* botAI) { return new NoPetToCallTrigger(botAI); }
    /// Makes the trigger "wyvern sting".
    static Trigger* wyvern_sting(PlayerbotAI* botAI) { return new WyvernStingTrigger(botAI); }
    /// Makes the trigger "intimidation".
    static Trigger* intimidation(PlayerbotAI* botAI) { return new IntimidationTrigger(botAI); }
    /// Makes the trigger "volley channel check".
    static Trigger* volley_channel_check(PlayerbotAI* botAI) { return new VolleyChannelCheckTrigger(botAI); }
};

/// The actions of a hunter, by name.
class HunterAiObjectContextInternal : public NamedObjectContext<Action>
{
public:
    /// Fills the list of names.
    HunterAiObjectContextInternal()
    {
        creators["auto shot"] = &HunterAiObjectContextInternal::auto_shot;
        creators["aimed shot"] = &HunterAiObjectContextInternal::aimed_shot;
        creators["chimera shot"] = &HunterAiObjectContextInternal::chimera_shot;
        creators["arcane shot"] = &HunterAiObjectContextInternal::arcane_shot;
        creators["concussive shot"] = &HunterAiObjectContextInternal::concussive_shot;
        creators["concussive shot on enemy"] = &HunterAiObjectContextInternal::concussive_shot_on_enemy;
        creators["multi-shot"] = &HunterAiObjectContextInternal::multi_shot;
        creators["volley"] = &HunterAiObjectContextInternal::volley;
        creators["serpent sting"] = &HunterAiObjectContextInternal::serpent_sting;
        creators["serpent sting on attacker"] = &HunterAiObjectContextInternal::serpent_sting_on_attacker;
        creators["wyvern sting on cc"] = &HunterAiObjectContextInternal::wyvern_sting_on_cc;
        creators["viper sting"] = &HunterAiObjectContextInternal::viper_sting;
        creators["hunter's mark"] = &HunterAiObjectContextInternal::hunters_mark;
        creators["mend pet"] = &HunterAiObjectContextInternal::mend_pet;
        creators["kill command"] = &HunterAiObjectContextInternal::kill_command;
        creators["revive pet"] = &HunterAiObjectContextInternal::revive_pet;
        creators["call pet"] = &HunterAiObjectContextInternal::call_pet;
        creators["black arrow"] = &HunterAiObjectContextInternal::black_arrow;
        creators["freezing trap"] = &HunterAiObjectContextInternal::freezing_trap;
        creators["freezing trap in place"] = &HunterAiObjectContextInternal::freezing_trap_in_place;
        creators["frost trap"] = &HunterAiObjectContextInternal::frost_trap;
        creators["rapid fire"] = &HunterAiObjectContextInternal::rapid_fire;
        creators["deterrence"] = &HunterAiObjectContextInternal::deterrence;
        creators["readiness"] = &HunterAiObjectContextInternal::readiness;
        creators["aspect of the hawk"] = &HunterAiObjectContextInternal::aspect_of_the_hawk;
        creators["aspect of the dragonhawk"] = &HunterAiObjectContextInternal::aspect_of_the_dragonhawk;
        creators["aspect of the monkey"] = &HunterAiObjectContextInternal::aspect_of_the_monkey;
        creators["aspect of the wild"] = &HunterAiObjectContextInternal::aspect_of_the_wild;
        creators["aspect of the viper"] = &HunterAiObjectContextInternal::aspect_of_the_viper;
        creators["aspect of the pack"] = &HunterAiObjectContextInternal::aspect_of_the_pack;
        creators["aspect of the cheetah"] = &HunterAiObjectContextInternal::aspect_of_the_cheetah;
        creators["trueshot aura"] = &HunterAiObjectContextInternal::trueshot_aura;
        creators["track humanoids"] = &HunterAiObjectContextInternal::track_humanoids;
        creators["feign death"] = &HunterAiObjectContextInternal::feign_death;
        creators["end feign death"] = &HunterAiObjectContextInternal::end_feign_death;
        creators["tame beast"] = &HunterAiObjectContextInternal::tame_beast;
        creators["wing clip"] = &HunterAiObjectContextInternal::wing_clip;
        creators["scatter shot"] = &HunterAiObjectContextInternal::scatter_shot;
        creators["counterattack"] = &HunterAiObjectContextInternal::counterattack;
        creators["raptor strike"] = &HunterAiObjectContextInternal::raptor_strike;
        creators["mongoose bite"] = &HunterAiObjectContextInternal::mongoose_bite;
        creators["feed pet"] = &HunterAiObjectContextInternal::feed_pet;
        creators["bestial wrath"] = &HunterAiObjectContextInternal::bestial_wrath;
        creators["scare beast on cc"] = &HunterAiObjectContextInternal::scare_beast_on_cc;
        creators["tranquilizing shot"] = &HunterAiObjectContextInternal::tranquilizing_shot;
        creators["steady shot"] = &HunterAiObjectContextInternal::steady_shot;
        creators["kill shot"] = &HunterAiObjectContextInternal::kill_shot;
        creators["misdirection on main tank"] = &HunterAiObjectContextInternal::misdirection_on_main_tank;
        creators["silencing shot"] = &HunterAiObjectContextInternal::silencing_shot;
        creators["silencing shot on enemy healer"] = &HunterAiObjectContextInternal::silencing_shot_on_enemy_healer;
        creators["flare"] = &HunterAiObjectContextInternal::flare;
        creators["master's call"] = &HunterAiObjectContextInternal::masters_call;
        creators["snake trap"] = &HunterAiObjectContextInternal::snake_trap;
        creators["switch to melee"] = &HunterAiObjectContextInternal::switch_to_melee;
        creators["switch to ranged"] = &HunterAiObjectContextInternal::switch_to_ranged;
        creators["remove aspect of the cheetah"] = &HunterAiObjectContextInternal::remove_aspect_of_the_cheetah;
        creators["disengage"] = &HunterAiObjectContextInternal::disengage;
        creators["immolation trap"] = &HunterAiObjectContextInternal::immolation_trap;
        creators["explosive trap"] = &HunterAiObjectContextInternal::explosive_trap;
        creators["explosive shot"] = &HunterAiObjectContextInternal::explosive_shot_base;
        creators["explosive shot rank 4"] = &HunterAiObjectContextInternal::explosive_shot_rank_4;
        creators["explosive shot rank 3"] = &HunterAiObjectContextInternal::explosive_shot_rank_3;
        creators["explosive shot rank 2"] = &HunterAiObjectContextInternal::explosive_shot_rank_2;
        creators["explosive shot rank 1"] = &HunterAiObjectContextInternal::explosive_shot_rank_1;
        creators["intimidation"] = &HunterAiObjectContextInternal::intimidation;
    }

private:
    /// Makes the action "scare beast on cc".
    static Action* scare_beast_on_cc(PlayerbotAI* botAI) { return new CastScareBeastCcAction(botAI); }
    /// Makes the action "bestial wrath".
    static Action* bestial_wrath(PlayerbotAI* botAI) { return new CastBestialWrathAction(botAI); }
    /// Makes the action "feed pet".
    static Action* feed_pet(PlayerbotAI* botAI) { return new FeedPetAction(botAI); }
    /// Makes the action "feign death".
    static Action* feign_death(PlayerbotAI* botAI) { return new CastFeignDeathAction(botAI); }
    /// Makes the action "end feign death".
    static Action* end_feign_death(PlayerbotAI* botAI) { return new EndFeignDeathAction(botAI); }
    /// Makes the action "tame beast".
    static Action* tame_beast(PlayerbotAI* botAI) { return new CastTameBeastAction(botAI); }
    /// Makes the action "trueshot aura".
    static Action* trueshot_aura(PlayerbotAI* botAI) { return new CastTrueshotAuraAction(botAI); }
    /// Makes the action "track humanoids".
    static Action* track_humanoids(PlayerbotAI* botAI) { return new CastBuffSpellAction(botAI, "track humanoids"); }
    /// Makes the action "auto shot".
    static Action* auto_shot(PlayerbotAI* botAI) { return new CastAutoShotAction(botAI); }
    /// Makes the action "aimed shot".
    static Action* aimed_shot(PlayerbotAI* botAI) { return new CastAimedShotAction(botAI); }
    /// Makes the action "chimera shot".
    static Action* chimera_shot(PlayerbotAI* botAI) { return new CastChimeraShotAction(botAI); }
    /// Makes the action "arcane shot".
    static Action* arcane_shot(PlayerbotAI* botAI) { return new CastArcaneShotAction(botAI); }
    /// Makes the action "concussive shot".
    static Action* concussive_shot(PlayerbotAI* botAI) { return new CastConcussiveShotAction(botAI); }
    /// Makes the action "concussive shot on enemy".
    static Action* concussive_shot_on_enemy(PlayerbotAI* botAI) { return new CastConcussiveShotOnEnemyAction(botAI); }
    /// Makes the action "multi-shot".
    static Action* multi_shot(PlayerbotAI* botAI) { return new CastMultiShotAction(botAI); }
    /// Makes the action "volley".
    static Action* volley(PlayerbotAI* botAI) { return new CastVolleyAction(botAI); }
    /// Makes the action "serpent sting".
    static Action* serpent_sting(PlayerbotAI* botAI) { return new CastSerpentStingAction(botAI); }
    /// Makes the action "serpent sting on attacker".
    static Action* serpent_sting_on_attacker(PlayerbotAI* botAI) { return new CastSerpentStingOnAttackerAction(botAI); }
    /// Makes the action "wyvern sting on cc".
    static Action* wyvern_sting_on_cc(PlayerbotAI* botAI) { return new CastWyvernStingCcAction(botAI); }
    /// Makes the action "viper sting".
    static Action* viper_sting(PlayerbotAI* botAI) { return new CastViperStingAction(botAI); }
    /// Makes the action "hunter's mark".
    static Action* hunters_mark(PlayerbotAI* botAI) { return new CastHuntersMarkAction(botAI); }
    /// Makes the action "mend pet".
    static Action* mend_pet(PlayerbotAI* botAI) { return new CastMendPetAction(botAI); }
    /// Makes the action "kill command".
    static Action* kill_command(PlayerbotAI* botAI) { return new CastKillCommandAction(botAI); }
    /// Makes the action "revive pet".
    static Action* revive_pet(PlayerbotAI* botAI) { return new CastRevivePetAction(botAI); }
    /// Makes the action "call pet".
    static Action* call_pet(PlayerbotAI* botAI) { return new CastCallPetAction(botAI); }
    /// Makes the action "black arrow".
    static Action* black_arrow(PlayerbotAI* botAI) { return new CastBlackArrowAction(botAI); }
    /// Makes the action "frost trap".
    static Action* frost_trap(PlayerbotAI* botAI) { return new CastFrostTrapAction(botAI); }
    /// Makes the action "freezing trap".
    static Action* freezing_trap(PlayerbotAI* botAI) { return new CastFreezingTrap(botAI); }
    /// Makes the action "freezing trap in place".
    static Action* freezing_trap_in_place(PlayerbotAI* botAI) { return new CastFreezingTrapInPlaceAction(botAI); }
    /// Makes the action "rapid fire".
    static Action* rapid_fire(PlayerbotAI* botAI) { return new CastRapidFireAction(botAI); }
    /// Makes the action "deterrence".
    static Action* deterrence(PlayerbotAI* botAI) { return new CastDeterrenceAction(botAI); }
    /// Makes the action "readiness".
    static Action* readiness(PlayerbotAI* botAI) { return new CastReadinessAction(botAI); }
    /// Makes the action "aspect of the hawk".
    static Action* aspect_of_the_hawk(PlayerbotAI* botAI) { return new CastAspectOfTheHawkAction(botAI); }
    /// Makes the action "aspect of the dragonhawk".
    static Action* aspect_of_the_dragonhawk(PlayerbotAI* botAI) { return new CastAspectOfTheDragonhawkAction(botAI); }
    /// Makes the action "aspect of the monkey".
    static Action* aspect_of_the_monkey(PlayerbotAI* botAI) { return new CastAspectOfTheMonkeyAction(botAI); }
    /// Makes the action "aspect of the wild".
    static Action* aspect_of_the_wild(PlayerbotAI* botAI) { return new CastAspectOfTheWildAction(botAI); }
    /// Makes the action "aspect of the viper".
    static Action* aspect_of_the_viper(PlayerbotAI* botAI) { return new CastAspectOfTheViperAction(botAI); }
    /// Makes the action "aspect of the pack".
    static Action* aspect_of_the_pack(PlayerbotAI* botAI) { return new CastAspectOfThePackAction(botAI); }
    /// Makes the action "aspect of the cheetah".
    static Action* aspect_of_the_cheetah(PlayerbotAI* botAI) { return new CastAspectOfTheCheetahAction(botAI); }
    /// Makes the action "wing clip".
    static Action* wing_clip(PlayerbotAI* botAI) { return new CastWingClipAction(botAI); }
    /// Makes the action "scatter shot".
    static Action* scatter_shot(PlayerbotAI* botAI) { return new CastScatterShotAction(botAI); }
    /// Makes the action "counterattack".
    static Action* counterattack(PlayerbotAI* botAI) { return new CastCounterattackAction(botAI); }
    /// Makes the action "raptor strike".
    static Action* raptor_strike(PlayerbotAI* botAI) { return new CastRaptorStrikeAction(botAI); }
    /// Makes the action "mongoose bite".
    static Action* mongoose_bite(PlayerbotAI* botAI) { return new CastMongooseBiteAction(botAI); }
    /// Makes the action "tranquilizing shot".
    static Action* tranquilizing_shot(PlayerbotAI* botAI) { return new CastTranquilizingShotAction(botAI); }
    /// Makes the action "steady shot".
    static Action* steady_shot(PlayerbotAI* botAI) { return new CastSteadyShotAction(botAI); }
    /// Makes the action "kill shot".
    static Action* kill_shot(PlayerbotAI* botAI) { return new CastKillShotAction(botAI); }
    /// Makes the action "misdirection on main tank".
    static Action* misdirection_on_main_tank(PlayerbotAI* botAI) { return new CastMisdirectionOnMainTankAction(botAI); }
    /// Makes the action "silencing shot".
    static Action* silencing_shot(PlayerbotAI* botAI) { return new CastSilencingShotAction(botAI); }
    /// Makes the action "silencing shot on enemy healer".
    static Action* silencing_shot_on_enemy_healer(PlayerbotAI* botAI)
    {
        return new CastSilencingShotOnEnemyHealerAction(botAI);
    }
    /// Makes the action "flare".
    static Action* flare(PlayerbotAI* botAI) { return new CastFlareAction(botAI); }
    /// Makes the action "master's call".
    static Action* masters_call(PlayerbotAI* botAI) { return new CastMastersCallAction(botAI); }
    /// Makes the action "snake trap".
    static Action* snake_trap(PlayerbotAI* botAI) { return new CastSnakeTrapAction(botAI); }
    /// Makes the action "switch to melee".
    static Action* switch_to_melee(PlayerbotAI* botAI) { return new SwitchToMeleeAction(botAI); }
    /// Makes the action "switch to ranged".
    static Action* switch_to_ranged(PlayerbotAI* botAI) { return new SwitchToRangedAction(botAI); }
    /// Makes the action "remove aspect of the cheetah".
    static Action* remove_aspect_of_the_cheetah(PlayerbotAI* botAI)
    {
        return new RemoveAspectOfTheCheetahAction(botAI);
    }
    /// Makes the action "disengage".
    static Action* disengage(PlayerbotAI* botAI) { return new CastDisengageAction(botAI); }
    /// Makes the action "immolation trap".
    static Action* immolation_trap(PlayerbotAI* botAI) { return new CastImmolationTrapAction(botAI); }
    /// Makes the action "explosive trap".
    static Action* explosive_trap(PlayerbotAI* botAI) { return new CastExplosiveTrapAction(botAI); }
    /// Makes the action "explosive shot".
    static Action* explosive_shot_base(PlayerbotAI* botAI) { return new CastExplosiveShotBaseAction(botAI); }
    /// Makes the action "explosive shot rank 4".
    static Action* explosive_shot_rank_4(PlayerbotAI* botAI) { return new CastExplosiveShotRank4Action(botAI); }
    /// Makes the action "explosive shot rank 3".
    static Action* explosive_shot_rank_3(PlayerbotAI* botAI) { return new CastExplosiveShotRank3Action(botAI); }
    /// Makes the action "explosive shot rank 2".
    static Action* explosive_shot_rank_2(PlayerbotAI* botAI) { return new CastExplosiveShotRank2Action(botAI); }
    /// Makes the action "explosive shot rank 1".
    static Action* explosive_shot_rank_1(PlayerbotAI* botAI) { return new CastExplosiveShotRank1Action(botAI); }
    /// Makes the action "intimidation".
    static Action* intimidation(PlayerbotAI* botAI) { return new CastIntimidationAction(botAI); }
};

SharedNamedObjectContextList<Strategy> HunterAiObjectContext::sharedStrategyContexts;
SharedNamedObjectContextList<Action> HunterAiObjectContext::sharedActionContexts;
SharedNamedObjectContextList<Trigger> HunterAiObjectContext::sharedTriggerContexts;
SharedNamedObjectContextList<UntypedValue> HunterAiObjectContext::sharedValueContexts;

HunterAiObjectContext::HunterAiObjectContext(PlayerbotAI* botAI)
    : AiObjectContext(botAI, sharedStrategyContexts, sharedActionContexts, sharedTriggerContexts, sharedValueContexts)
{
}

void HunterAiObjectContext::BuildSharedContexts()
{
    BuildSharedStrategyContexts(sharedStrategyContexts);
    BuildSharedActionContexts(sharedActionContexts);
    BuildSharedTriggerContexts(sharedTriggerContexts);
    BuildSharedValueContexts(sharedValueContexts);
}

void HunterAiObjectContext::BuildSharedStrategyContexts(SharedNamedObjectContextList<Strategy>& strategyContexts)
{
    AiObjectContext::BuildSharedStrategyContexts(strategyContexts);
    strategyContexts.Add(new HunterStrategyFactoryInternal());
    strategyContexts.Add(new HunterBuffStrategyFactoryInternal());
}

void HunterAiObjectContext::BuildSharedActionContexts(SharedNamedObjectContextList<Action>& actionContexts)
{
    AiObjectContext::BuildSharedActionContexts(actionContexts);
    actionContexts.Add(new HunterAiObjectContextInternal());
}

void HunterAiObjectContext::BuildSharedTriggerContexts(SharedNamedObjectContextList<Trigger>& triggerContexts)
{
    AiObjectContext::BuildSharedTriggerContexts(triggerContexts);
    triggerContexts.Add(new HunterTriggerFactoryInternal());
}

void HunterAiObjectContext::BuildSharedValueContexts(SharedNamedObjectContextList<UntypedValue>& valueContexts)
{
    AiObjectContext::BuildSharedValueContexts(valueContexts);
}
