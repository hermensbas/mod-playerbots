/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "WarriorAiObjectContext.h"
#include "ArmsWarriorStrategy.h"
#include "FuryWarriorStrategy.h"
#include "GenericWarriorNonCombatStrategy.h"
#include "NamedObjectContext.h"
#include "Playerbots.h"
#include "TankWarriorStrategy.h"
#include "WarriorActions.h"
#include "WarriorPullStrategy.h"
#include "WarriorTriggers.h"

/// The strategies of a warrior, by name.
class WarriorStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    WarriorStrategyFactoryInternal()
    {
        creators["nc"] = &WarriorStrategyFactoryInternal::nc;
        creators["pull"] = &WarriorStrategyFactoryInternal::pull;
        creators["aoe"] = &WarriorStrategyFactoryInternal::warrior_aoe;
    }

private:
    /// Makes the strategy "nc".
    static Strategy* nc(PlayerbotAI* botAI) { return new GenericWarriorNonCombatStrategy(botAI); }
    /// Makes the strategy "aoe".
    static Strategy* warrior_aoe(PlayerbotAI* botAI) { return new WarriorAoeStrategy(botAI); }
    /// Makes the strategy "pull".
    static Strategy* pull(PlayerbotAI* botAI) { return new WarriorPullStrategy(botAI); }
};

/// Strategies of a warrior: only one of these at a time.
class WarriorCombatStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    WarriorCombatStrategyFactoryInternal() : NamedObjectContext<Strategy>(false, true)
    {
        creators["prot"] = &WarriorCombatStrategyFactoryInternal::prot;
        creators["tank"] = &WarriorCombatStrategyFactoryInternal::prot;
        creators["arms"] = &WarriorCombatStrategyFactoryInternal::arms;
        creators["fury"] = &WarriorCombatStrategyFactoryInternal::fury;
    }

private:
    /// Makes the strategy "prot" and "tank".
    static Strategy* prot(PlayerbotAI* botAI) { return new TankWarriorStrategy(botAI); }
    /// Makes the strategy "arms".
    static Strategy* arms(PlayerbotAI* botAI) { return new ArmsWarriorStrategy(botAI); }
    /// Makes the strategy "fury".
    static Strategy* fury(PlayerbotAI* botAI) { return new FuryWarriorStrategy(botAI); }
};

/// The triggers of a warrior, by name.
class WarriorTriggerFactoryInternal : public NamedObjectContext<Trigger>
{
public:
    /// Fills the list of names.
    WarriorTriggerFactoryInternal()
    {
        creators["hamstring"] = &WarriorTriggerFactoryInternal::hamstring;
        creators["victory rush"] = &WarriorTriggerFactoryInternal::victory_rush;
        creators["death wish"] = &WarriorTriggerFactoryInternal::death_wish;
        creators["recklessness"] = &WarriorTriggerFactoryInternal::recklessness;
        creators["battle shout"] = &WarriorTriggerFactoryInternal::battle_shout;
        creators["rend"] = &WarriorTriggerFactoryInternal::rend;
        creators["rend on attacker"] = &WarriorTriggerFactoryInternal::rend_on_attacker;
        creators["bloodrage"] = &WarriorTriggerFactoryInternal::bloodrage;
        creators["shield bash"] = &WarriorTriggerFactoryInternal::shield_bash;
        creators["disarm"] = &WarriorTriggerFactoryInternal::disarm;
        creators["concussion blow"] = &WarriorTriggerFactoryInternal::concussion_blow;
        creators["sword and board"] = &WarriorTriggerFactoryInternal::SwordAndBoard;
        creators["shield bash on enemy healer"] = &WarriorTriggerFactoryInternal::shield_bash_on_enemy_healer;
        creators["battle stance"] = &WarriorTriggerFactoryInternal::battle_stance;
        creators["defensive stance"] = &WarriorTriggerFactoryInternal::defensive_stance;
        creators["berserker stance"] = &WarriorTriggerFactoryInternal::berserker_stance;
        creators["shield block"] = &WarriorTriggerFactoryInternal::shield_block;
        creators["sunder armor"] = &WarriorTriggerFactoryInternal::sunder_armor;
        creators["revenge"] = &WarriorTriggerFactoryInternal::revenge;
        creators["overpower"] = &WarriorTriggerFactoryInternal::overpower;
        creators["mortal strike"] = &WarriorTriggerFactoryInternal::mortal_strike;
        creators["thunder clap"] = &WarriorTriggerFactoryInternal::thunder_clap;
        creators["bloodthirst"] = &WarriorTriggerFactoryInternal::bloodthirst;
        creators["whirlwind"] = &WarriorTriggerFactoryInternal::whirlwind;
        creators["pummel on enemy healer"] = &WarriorTriggerFactoryInternal::pummel_on_enemy_healer;
        creators["pummel"] = &WarriorTriggerFactoryInternal::pummel;
        creators["taunt on snare target"] = &WarriorTriggerFactoryInternal::taunt_on_snare_target;
        creators["commanding shout"] = &WarriorTriggerFactoryInternal::commanding_shout;
        creators["intercept on snare target"] = &WarriorTriggerFactoryInternal::intercept_on_snare_target;
        creators["spell reflection"] = &WarriorTriggerFactoryInternal::spell_reflection;
        creators["sudden death"] = &WarriorTriggerFactoryInternal::sudden_death;
        creators["instant slam"] = &WarriorTriggerFactoryInternal::instant_slam;
        creators["shockwave on snare target"] = &WarriorTriggerFactoryInternal::shockwave_on_snare_target;
        creators["taste for blood"] = &WarriorTriggerFactoryInternal::taste_for_blood;
        creators["thunder clap and rage"] = &WarriorTriggerFactoryInternal::thunderclap_and_rage;
        // creators["slam"] = &WarriorTriggerFactoryInternal::slam;
        creators["vigilance"] = &WarriorTriggerFactoryInternal::vigilance;
        creators["heroic fury"] = &WarriorTriggerFactoryInternal::heroic_fury;
        creators["heroic strike"] = &WarriorTriggerFactoryInternal::heroic_strike;
        creators["shattering throw trigger"] = &WarriorTriggerFactoryInternal::shattering_throw_trigger;
    }

private:
    /// Makes the trigger "heroic fury".
    static Trigger* heroic_fury(PlayerbotAI* botAI) { return new HeroicFuryTrigger(botAI); }
    /// Makes the trigger "heroic strike".
    static Trigger* heroic_strike(PlayerbotAI* botAI) { return new HeroicStrikeTrigger(botAI); }
    /// Makes the trigger "shield block".
    static Trigger* shield_block(PlayerbotAI* botAI) { return new ShieldBlockTrigger(botAI); }
    /// Makes the trigger "defensive stance".
    static Trigger* defensive_stance(PlayerbotAI* botAI) { return new DefensiveStanceTrigger(botAI); }
    /// Makes the trigger "berserker stance".
    static Trigger* berserker_stance(PlayerbotAI* botAI) { return new BerserkerStanceTrigger(botAI); }
    /// Makes the trigger "battle stance".
    static Trigger* battle_stance(PlayerbotAI* botAI) { return new BattleStanceTrigger(botAI); }
    /// Makes the trigger "hamstring".
    static Trigger* hamstring(PlayerbotAI* botAI) { return new HamstringTrigger(botAI); }
    /// Makes the trigger "victory rush".
    static Trigger* victory_rush(PlayerbotAI* botAI) { return new VictoryRushTrigger(botAI); }
    /// Makes the trigger "death wish".
    static Trigger* death_wish(PlayerbotAI* botAI) { return new DeathWishTrigger(botAI); }
    /// Makes the trigger "recklessness".
    static Trigger* recklessness(PlayerbotAI* botAI) { return new RecklessnessTrigger(botAI); }
    /// Makes the trigger "battle shout".
    static Trigger* battle_shout(PlayerbotAI* botAI) { return new BattleShoutTrigger(botAI); }
    /// Makes the trigger "rend".
    static Trigger* rend(PlayerbotAI* botAI) { return new RendDebuffTrigger(botAI); }
    /// Makes the trigger "rend on attacker".
    static Trigger* rend_on_attacker(PlayerbotAI* botAI) { return new RendDebuffOnAttackerTrigger(botAI); }
    /// Makes the trigger "bloodrage".
    static Trigger* bloodrage(PlayerbotAI* botAI) { return new BloodrageBuffTrigger(botAI); }
    /// Makes the trigger "shield bash".
    static Trigger* shield_bash(PlayerbotAI* botAI) { return new ShieldBashInterruptSpellTrigger(botAI); }
    /// Makes the trigger "disarm".
    static Trigger* disarm(PlayerbotAI* botAI) { return new DisarmDebuffTrigger(botAI); }
    /// Makes the trigger "concussion blow".
    static Trigger* concussion_blow(PlayerbotAI* botAI) { return new ConcussionBlowTrigger(botAI); }
    /// Makes the trigger "sword and board".
    static Trigger* SwordAndBoard(PlayerbotAI* botAI) { return new SwordAndBoardTrigger(botAI); }
    /// Makes the trigger "shield bash on enemy healer".
    static Trigger* shield_bash_on_enemy_healer(PlayerbotAI* botAI)
    {
        return new ShieldBashInterruptEnemyHealerSpellTrigger(botAI);
    }
    /// Makes the trigger "thunder clap and rage".
    static Trigger* thunderclap_and_rage(PlayerbotAI* botAI)
    {
        return new TwoTriggers(botAI, "thunder clap", "light rage available");
    }
    /// Makes the trigger "intercept on snare target".
    static Trigger* intercept_on_snare_target(PlayerbotAI* botAI) { return new InterceptSnareTrigger(botAI); }
    /// Makes the trigger "spell reflection".
    static Trigger* spell_reflection(PlayerbotAI* botAI) { return new SpellReflectionTrigger(botAI); }
    /// Makes the trigger "taste for blood".
    static Trigger* taste_for_blood(PlayerbotAI* botAI) { return new TasteForBloodTrigger(botAI); }
    /// Makes the trigger "shockwave on snare target".
    static Trigger* shockwave_on_snare_target(PlayerbotAI* botAI) { return new ShockwaveSnareTrigger(botAI); }
    /// Makes the trigger "instant slam".
    static Trigger* instant_slam(PlayerbotAI* botAI) { return new SlamInstantTrigger(botAI); }
    /// Makes the trigger "sudden death".
    static Trigger* sudden_death(PlayerbotAI* botAI) { return new SuddenDeathTrigger(botAI); }
    /// Makes the trigger "commanding shout".
    static Trigger* commanding_shout(PlayerbotAI* botAI) { return new CommandingShoutTrigger(botAI); }
    /// Makes the trigger "taunt on snare target".
    static Trigger* taunt_on_snare_target(PlayerbotAI* botAI) { return new TauntSnareTrigger(botAI); }
    /// Makes the trigger "pummel".
    static Trigger* pummel(PlayerbotAI* botAI) { return new PummelInterruptSpellTrigger(botAI); }
    /// Makes the trigger "pummel on enemy healer".
    static Trigger* pummel_on_enemy_healer(PlayerbotAI* botAI)
    {
        return new PummelInterruptEnemyHealerSpellTrigger(botAI);
    }
    /// Makes the trigger "bloodthirst".
    static Trigger* bloodthirst(PlayerbotAI* botAI) { return new BloodthirstBuffTrigger(botAI); }
    /// Makes the trigger "whirlwind".
    static Trigger* whirlwind(PlayerbotAI* botAI) { return new WhirlwindTrigger(botAI); }
    /// Makes the trigger "thunder clap".
    static Trigger* thunder_clap(PlayerbotAI* botAI) { return new ThunderClapTrigger(botAI); }
    /// Makes the trigger "mortal strike".
    static Trigger* mortal_strike(PlayerbotAI* botAI) { return new MortalStrikeTrigger(botAI); }
    /// Makes the trigger "overpower".
    static Trigger* overpower(PlayerbotAI* botAI) { return new OverpowerAvailableTrigger(botAI); }
    /// Makes the trigger "revenge".
    static Trigger* revenge(PlayerbotAI* botAI) { return new RevengeAvailableTrigger(botAI); }
    /// Makes the trigger "sunder armor".
    static Trigger* sunder_armor(PlayerbotAI* botAI) { return new SunderArmorDebuffTrigger(botAI); }
    // static Trigger* slam(PlayerbotAI* botAI) { return new SlamTrigger(botAI); }
    /// Makes the trigger "vigilance".
    static Trigger* vigilance(PlayerbotAI* botAI) { return new VigilanceTrigger(botAI); }
    /// Makes the trigger "shattering throw trigger".
    static Trigger* shattering_throw_trigger(PlayerbotAI* botAI) { return new ShatteringThrowTrigger(botAI); }
};

/// The actions of a warrior, by name.
class WarriorAiObjectContextInternal : public NamedObjectContext<Action>
{
public:
    /// Fills the list of names.
    WarriorAiObjectContextInternal()
    {
        creators["devastate"] = &WarriorAiObjectContextInternal::devastate;
        creators["overpower"] = &WarriorAiObjectContextInternal::overpower;
        creators["charge"] = &WarriorAiObjectContextInternal::charge;
        creators["bloodthirst"] = &WarriorAiObjectContextInternal::bloodthirst;
        creators["rend"] = &WarriorAiObjectContextInternal::rend;
        creators["rend on attacker"] = &WarriorAiObjectContextInternal::rend_on_attacker;
        creators["mocking blow"] = &WarriorAiObjectContextInternal::mocking_blow;
        creators["intervene"] = &WarriorAiObjectContextInternal::intervene;
        creators["death wish"] = &WarriorAiObjectContextInternal::death_wish;
        creators["recklessness"] = &WarriorAiObjectContextInternal::recklessness;
        creators["berserker rage"] = &WarriorAiObjectContextInternal::berserker_rage;
        creators["victory rush"] = &WarriorAiObjectContextInternal::victory_rush;
        creators["execute"] = &WarriorAiObjectContextInternal::execute;
        creators["defensive stance"] = &WarriorAiObjectContextInternal::defensive_stance;
        creators["hamstring"] = &WarriorAiObjectContextInternal::hamstring;
        creators["shield bash"] = &WarriorAiObjectContextInternal::shield_bash;
        creators["shield block"] = &WarriorAiObjectContextInternal::shield_block;
        creators["bloodrage"] = &WarriorAiObjectContextInternal::bloodrage;
        creators["battle stance"] = &WarriorAiObjectContextInternal::battle_stance;
        creators["heroic strike"] = &WarriorAiObjectContextInternal::heroic_strike;
        creators["intimidating shout"] = &WarriorAiObjectContextInternal::intimidating_shout;
        creators["demoralizing shout"] = &WarriorAiObjectContextInternal::demoralizing_shout;
        creators["demoralizing shout without life time check"] =
            &WarriorAiObjectContextInternal::demoralizing_shout_without_life_time_check;
        creators["challenging shout"] = &WarriorAiObjectContextInternal::challenging_shout;
        creators["shield wall"] = &WarriorAiObjectContextInternal::shield_wall;
        creators["battle shout"] = &WarriorAiObjectContextInternal::battle_shout;
        creators["thunder clap"] = &WarriorAiObjectContextInternal::thunder_clap;
        creators["taunt"] = &WarriorAiObjectContextInternal::taunt;
        creators["revenge"] = &WarriorAiObjectContextInternal::revenge;
        creators["slam"] = &WarriorAiObjectContextInternal::slam;
        creators["shield slam"] = &WarriorAiObjectContextInternal::shield_slam;
        creators["disarm"] = &WarriorAiObjectContextInternal::disarm;
        creators["sunder armor"] = &WarriorAiObjectContextInternal::sunder_armor;
        creators["last stand"] = &WarriorAiObjectContextInternal::last_stand;
        creators["shockwave on snare target"] = &WarriorAiObjectContextInternal::shockwave_on_snare_target;
        creators["shockwave"] = &WarriorAiObjectContextInternal::shockwave;
        creators["cleave"] = &WarriorAiObjectContextInternal::cleave;
        creators["concussion blow"] = &WarriorAiObjectContextInternal::concussion_blow;
        creators["shield bash on enemy healer"] = &WarriorAiObjectContextInternal::shield_bash_on_enemy_healer;
        creators["berserker stance"] = &WarriorAiObjectContextInternal::berserker_stance;
        creators["commanding shout"] = &WarriorAiObjectContextInternal::commanding_shout;
        creators["retaliation"] = &WarriorAiObjectContextInternal::retaliation;
        creators["mortal strike"] = &WarriorAiObjectContextInternal::mortal_strike;
        creators["sweeping strikes"] = &WarriorAiObjectContextInternal::sweeping_strikes;
        creators["intercept"] = &WarriorAiObjectContextInternal::intercept;
        creators["whirlwind"] = &WarriorAiObjectContextInternal::whirlwind;
        creators["pummel"] = &WarriorAiObjectContextInternal::pummel;
        creators["pummel on enemy healer"] = &WarriorAiObjectContextInternal::pummel_on_enemy_healer;
        creators["piercing howl"] = &WarriorAiObjectContextInternal::piercing_howl;
        creators["spell reflection"] = &WarriorAiObjectContextInternal::spell_reflection;
        creators["taunt on snare target"] = &WarriorAiObjectContextInternal::taunt_on_snare_target;
        creators["intercept on snare target"] = &WarriorAiObjectContextInternal::intercept_on_snare_target;
        creators["bladestorm"] = &WarriorAiObjectContextInternal::bladestorm;
        creators["heroic throw"] = &WarriorAiObjectContextInternal::heroic_throw;
        creators["heroic throw on snare target"] = &WarriorAiObjectContextInternal::heroic_throw_on_snare_target;
        creators["shattering throw"] = &WarriorAiObjectContextInternal::shattering_throw;
        creators["vigilance"] = &WarriorAiObjectContextInternal::vigilance;
        creators["enraged regeneration"] = &WarriorAiObjectContextInternal::enraged_regeneration;
        creators["heroic fury"] = &WarriorAiObjectContextInternal::heroic_fury;
    }

private:
    /// Makes the action "devastate".
    static Action* devastate(PlayerbotAI* botAI) { return new CastDevastateAction(botAI); }
    /// Makes the action "last stand".
    static Action* last_stand(PlayerbotAI* botAI) { return new CastLastStandAction(botAI); }
    /// Makes the action "shockwave".
    static Action* shockwave(PlayerbotAI* botAI) { return new CastShockwaveAction(botAI); }
    /// Makes the action "shockwave on snare target".
    static Action* shockwave_on_snare_target(PlayerbotAI* botAI) { return new CastShockwaveSnareAction(botAI); }
    /// Makes the action "cleave".
    static Action* cleave(PlayerbotAI* botAI) { return new CastCleaveAction(botAI); }
    /// Makes the action "concussion blow".
    static Action* concussion_blow(PlayerbotAI* botAI) { return new CastConcussionBlowAction(botAI); }
    /// Makes the action "taunt".
    static Action* taunt(PlayerbotAI* botAI) { return new CastTauntAction(botAI); }
    /// Makes the action "revenge".
    static Action* revenge(PlayerbotAI* botAI) { return new CastRevengeAction(botAI); }
    /// Makes the action "slam".
    static Action* slam(PlayerbotAI* botAI) { return new CastSlamAction(botAI); }
    /// Makes the action "shield slam".
    static Action* shield_slam(PlayerbotAI* botAI) { return new CastShieldSlamAction(botAI); }
    /// Makes the action "disarm".
    static Action* disarm(PlayerbotAI* botAI) { return new CastDisarmAction(botAI); }
    /// Makes the action "sunder armor".
    static Action* sunder_armor(PlayerbotAI* botAI) { return new CastSunderArmorAction(botAI); }
    /// Makes the action "overpower".
    static Action* overpower(PlayerbotAI* botAI) { return new CastOverpowerAction(botAI); }
    /// Makes the action "charge".
    static Action* charge(PlayerbotAI* botAI) { return new CastChargeAction(botAI); }
    /// Makes the action "bloodthirst".
    static Action* bloodthirst(PlayerbotAI* botAI) { return new CastBloodthirstAction(botAI); }
    /// Makes the action "rend".
    static Action* rend(PlayerbotAI* botAI) { return new CastRendAction(botAI); }
    /// Makes the action "rend on attacker".
    static Action* rend_on_attacker(PlayerbotAI* botAI) { return new CastRendOnAttackerAction(botAI); }
    /// Makes the action "mocking blow".
    static Action* mocking_blow(PlayerbotAI* botAI) { return new CastMockingBlowAction(botAI); }
    /// Makes the action "death wish".
    static Action* death_wish(PlayerbotAI* botAI) { return new CastDeathWishAction(botAI); }
    /// Makes the action "recklessness".
    static Action* recklessness(PlayerbotAI* botAI) { return new CastRecklessnessAction(botAI); }
    /// Makes the action "berserker rage".
    static Action* berserker_rage(PlayerbotAI* botAI) { return new CastBerserkerRageAction(botAI); }
    /// Makes the action "victory rush".
    static Action* victory_rush(PlayerbotAI* botAI) { return new CastVictoryRushAction(botAI); }
    /// Makes the action "execute".
    static Action* execute(PlayerbotAI* botAI) { return new CastExecuteAction(botAI); }
    /// Makes the action "defensive stance".
    static Action* defensive_stance(PlayerbotAI* botAI) { return new CastDefensiveStanceAction(botAI); }
    /// Makes the action "hamstring".
    static Action* hamstring(PlayerbotAI* botAI) { return new CastHamstringAction(botAI); }
    /// Makes the action "shield bash".
    static Action* shield_bash(PlayerbotAI* botAI) { return new CastShieldBashAction(botAI); }
    /// Makes the action "shield block".
    static Action* shield_block(PlayerbotAI* botAI) { return new CastShieldBlockAction(botAI); }
    /// Makes the action "bloodrage".
    static Action* bloodrage(PlayerbotAI* botAI) { return new CastBloodrageAction(botAI); }
    /// Makes the action "battle stance".
    static Action* battle_stance(PlayerbotAI* botAI) { return new CastBattleStanceAction(botAI); }
    /// Makes the action "heroic strike".
    static Action* heroic_strike(PlayerbotAI* botAI) { return new CastHeroicStrikeAction(botAI); }
    /// Makes the action "intimidating shout".
    static Action* intimidating_shout(PlayerbotAI* botAI) { return new CastIntimidatingShoutAction(botAI); }
    /// Makes the action "demoralizing shout".
    static Action* demoralizing_shout(PlayerbotAI* botAI) { return new CastDemoralizingShoutAction(botAI); }
    /// Makes the action "demoralizing shout without life time check".
    static Action* demoralizing_shout_without_life_time_check(PlayerbotAI* botAI)
    {
        return new CastDemoralizingShoutWithoutLifeTimeCheckAction(botAI);
    }
    /// Makes the action "challenging shout".
    static Action* challenging_shout(PlayerbotAI* botAI) { return new CastChallengingShoutAction(botAI); }
    /// Makes the action "shield wall".
    static Action* shield_wall(PlayerbotAI* botAI) { return new CastShieldWallAction(botAI); }
    /// Makes the action "battle shout".
    static Action* battle_shout(PlayerbotAI* botAI) { return new CastBattleShoutAction(botAI); }
    /// Makes the action "thunder clap".
    static Action* thunder_clap(PlayerbotAI* botAI) { return new CastThunderClapAction(botAI); }
    /// Makes the action "shield bash on enemy healer".
    static Action* shield_bash_on_enemy_healer(PlayerbotAI* botAI)
    {
        return new CastShieldBashOnEnemyHealerAction(botAI);
    }
    /// Makes the action "intercept on snare target".
    static Action* intercept_on_snare_target(PlayerbotAI* botAI) { return new CastInterceptOnSnareTargetAction(botAI); }
    /// Makes the action "taunt on snare target".
    static Action* taunt_on_snare_target(PlayerbotAI* botAI) { return new CastTauntOnSnareTargetAction(botAI); }
    /// Makes the action "berserker stance".
    static Action* berserker_stance(PlayerbotAI* botAI) { return new CastBerserkerStanceAction(botAI); }
    /// Makes the action "commanding shout".
    static Action* commanding_shout(PlayerbotAI* botAI) { return new CastCommandingShoutAction(botAI); }
    /// Makes the action "retaliation".
    static Action* retaliation(PlayerbotAI* botAI) { return new CastRetaliationAction(botAI); }
    /// Makes the action "mortal strike".
    static Action* mortal_strike(PlayerbotAI* botAI) { return new CastMortalStrikeAction(botAI); }
    /// Makes the action "sweeping strikes".
    static Action* sweeping_strikes(PlayerbotAI* botAI) { return new CastSweepingStrikesAction(botAI); }
    /// Makes the action "intercept".
    static Action* intercept(PlayerbotAI* botAI) { return new CastInterceptAction(botAI); }
    /// Makes the action "whirlwind".
    static Action* whirlwind(PlayerbotAI* botAI) { return new CastWhirlwindAction(botAI); }
    /// Makes the action "pummel".
    static Action* pummel(PlayerbotAI* botAI) { return new CastPummelAction(botAI); }
    /// Makes the action "pummel on enemy healer".
    static Action* pummel_on_enemy_healer(PlayerbotAI* botAI) { return new CastPummelOnEnemyHealerAction(botAI); }
    /// Makes the action "piercing howl".
    static Action* piercing_howl(PlayerbotAI* botAI) { return new CastPiercingHowlAction(botAI); }
    /// Makes the action "spell reflection".
    static Action* spell_reflection(PlayerbotAI* botAI) { return new CastSpellReflectionAction(botAI); }
    /// Makes the action "shattering throw".
    static Action* shattering_throw(PlayerbotAI* botAI) { return new CastShatteringThrowAction(botAI); }
    /// Makes the action "heroic throw on snare target".
    static Action* heroic_throw_on_snare_target(PlayerbotAI* botAI) { return new CastHeroicThrowSnareAction(botAI); }
    /// Makes the action "heroic throw".
    static Action* heroic_throw(PlayerbotAI* botAI) { return new CastHeroicThrowAction(botAI); }
    /// Makes the action "bladestorm".
    static Action* bladestorm(PlayerbotAI* botAI) { return new CastBladestormAction(botAI); }
    /// Makes the action "vigilance".
    static Action* vigilance(PlayerbotAI* botAI) { return new CastVigilanceAction(botAI); }
    /// Makes the action "intervene".
    static Action* intervene(PlayerbotAI* botAI) { return new CastInterveneAction(botAI); }
    /// Makes the action "enraged regeneration".
    static Action* enraged_regeneration(PlayerbotAI* botAI) { return new CastEnragedRegenerationAction(botAI); }
    /// Makes the action "heroic fury".
    static Action* heroic_fury(PlayerbotAI* botAI) { return new CastHeroicFuryAction(botAI); }
};

SharedNamedObjectContextList<Strategy> WarriorAiObjectContext::sharedStrategyContexts;
SharedNamedObjectContextList<Action> WarriorAiObjectContext::sharedActionContexts;
SharedNamedObjectContextList<Trigger> WarriorAiObjectContext::sharedTriggerContexts;
SharedNamedObjectContextList<UntypedValue> WarriorAiObjectContext::sharedValueContexts;

WarriorAiObjectContext::WarriorAiObjectContext(PlayerbotAI* botAI)
    : AiObjectContext(botAI, sharedStrategyContexts, sharedActionContexts, sharedTriggerContexts, sharedValueContexts)
{
}

void WarriorAiObjectContext::BuildSharedContexts()
{
    BuildSharedStrategyContexts(sharedStrategyContexts);
    BuildSharedActionContexts(sharedActionContexts);
    BuildSharedTriggerContexts(sharedTriggerContexts);
    BuildSharedValueContexts(sharedValueContexts);
}

void WarriorAiObjectContext::BuildSharedStrategyContexts(SharedNamedObjectContextList<Strategy>& strategyContexts)
{
    AiObjectContext::BuildSharedStrategyContexts(strategyContexts);
    strategyContexts.Add(new WarriorStrategyFactoryInternal());
    strategyContexts.Add(new WarriorCombatStrategyFactoryInternal());
}

void WarriorAiObjectContext::BuildSharedActionContexts(SharedNamedObjectContextList<Action>& actionContexts)
{
    AiObjectContext::BuildSharedActionContexts(actionContexts);
    actionContexts.Add(new WarriorAiObjectContextInternal());
}

void WarriorAiObjectContext::BuildSharedTriggerContexts(SharedNamedObjectContextList<Trigger>& triggerContexts)
{
    AiObjectContext::BuildSharedTriggerContexts(triggerContexts);
    triggerContexts.Add(new WarriorTriggerFactoryInternal());
}

void WarriorAiObjectContext::BuildSharedValueContexts(SharedNamedObjectContextList<UntypedValue>& valueContexts)
{
    AiObjectContext::BuildSharedValueContexts(valueContexts);
}
