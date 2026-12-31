/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "DruidAiObjectContext.h"
#include "BalanceDruidStrategy.h"
#include "BearDruidStrategy.h"
#include "CatDruidStrategy.h"
#include "DruidActions.h"
#include "DruidBearActions.h"
#include "DruidCatActions.h"
#include "DruidPullStrategy.h"
#include "DruidShapeshiftActions.h"
#include "DruidTriggers.h"
#include "GenericDruidNonCombatStrategy.h"
#include "GenericDruidStrategy.h"
#include "Playerbots.h"
#include "RestoDruidStrategy.h"

/// The strategies of a druid, by name.
class DruidStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    DruidStrategyFactoryInternal()
    {
        creators["nc"] = &DruidStrategyFactoryInternal::nc;
        creators["pull"] = &DruidStrategyFactoryInternal::pull;
        creators["aoe"] = &DruidStrategyFactoryInternal::aoe;
        creators["cure"] = &DruidStrategyFactoryInternal::cure;
        creators["buff"] = &DruidStrategyFactoryInternal::buff;
        creators["boost"] = &DruidStrategyFactoryInternal::boost;
        creators["cc"] = &DruidStrategyFactoryInternal::cc;
        creators["healer dps"] = &DruidStrategyFactoryInternal::healer_dps;
        creators["offheal"] = &DruidStrategyFactoryInternal::offheal;
        creators["blanketing"] = &DruidStrategyFactoryInternal::blanketing;
        creators["tranquility"] = &DruidStrategyFactoryInternal::tranquility;
        creators["feral charge"] = &DruidStrategyFactoryInternal::feral_charge;
    }

private:
    /// Makes the strategy "nc".
    static Strategy* nc(PlayerbotAI* botAI) { return new GenericDruidNonCombatStrategy(botAI); }
    /// Makes the strategy "pull".
    static Strategy* pull(PlayerbotAI* botAI) { return new DruidPullStrategy(botAI); }
    /// Makes the strategy "aoe".
    static Strategy* aoe(PlayerbotAI* botAI) { return new DruidAoeStrategy(botAI); }
    /// Makes the strategy "cure".
    static Strategy* cure(PlayerbotAI* botAI) { return new DruidCureStrategy(botAI); }
    /// Makes the strategy "buff".
    static Strategy* buff(PlayerbotAI* botAI) { return new GenericDruidBuffStrategy(botAI); }
    /// Makes the strategy "boost".
    static Strategy* boost(PlayerbotAI* botAI) { return new DruidBoostStrategy(botAI); }
    /// Makes the strategy "cc".
    static Strategy* cc(PlayerbotAI* botAI) { return new DruidCcStrategy(botAI); }
    /// Makes the strategy "healer dps".
    static Strategy* healer_dps(PlayerbotAI* botAI) { return new DruidHealerDpsStrategy(botAI); }
    /// Makes the strategy "offheal".
    static Strategy* offheal(PlayerbotAI* botAI) { return new CatOffhealStrategy(botAI); }
    /// Makes the strategy "blanketing".
    static Strategy* blanketing(PlayerbotAI* botAI) { return new DruidBlanketStrategy(botAI); }
    /// Makes the strategy "tranquility".
    static Strategy* tranquility(PlayerbotAI* botAI) { return new DruidTranquilityStrategy(botAI); }
    /// Makes the strategy "feral charge".
    static Strategy* feral_charge(PlayerbotAI* botAI) { return new FeralChargeDruidStrategy(botAI); }
};

/// Strategies of a druid: only one of these at a time.
class DruidDruidStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    DruidDruidStrategyFactoryInternal() : NamedObjectContext<Strategy>(false, true)
    {
        creators["bear"] = &DruidDruidStrategyFactoryInternal::bear;
        creators["tank"] = &DruidDruidStrategyFactoryInternal::bear;
        creators["cat"] = &DruidDruidStrategyFactoryInternal::cat;
        creators["dps"] = &DruidDruidStrategyFactoryInternal::cat;
        creators["balance"] = &DruidDruidStrategyFactoryInternal::balance;
        creators["resto"] = &DruidDruidStrategyFactoryInternal::resto;
        creators["heal"] = &DruidDruidStrategyFactoryInternal::resto;
    }

private:
    /// Makes the strategy "bear" and "tank".
    static Strategy* bear(PlayerbotAI* botAI) { return new BearDruidStrategy(botAI); }
    /// Makes the strategy "cat" and "dps".
    static Strategy* cat(PlayerbotAI* botAI) { return new CatDruidStrategy(botAI); }
    /// Makes the strategy "balance".
    static Strategy* balance(PlayerbotAI* botAI) { return new BalanceDruidStrategy(botAI); }
    /// Makes the strategy "resto" and "heal".
    static Strategy* resto(PlayerbotAI* botAI) { return new RestoDruidStrategy(botAI); }
};

/// The triggers of a druid, by name.
class DruidTriggerFactoryInternal : public NamedObjectContext<Trigger>
{
public:
    /// Fills the list of names.
    DruidTriggerFactoryInternal()
    {
        creators["clearcasting"] = &DruidTriggerFactoryInternal::clearcasting;
        creators["thorns"] = &DruidTriggerFactoryInternal::thorns;
        creators["thorns on main tank"] = &DruidTriggerFactoryInternal::thorns_on_main_tank;
        creators["bash"] = &DruidTriggerFactoryInternal::bash;
        creators["faerie fire (feral)"] = &DruidTriggerFactoryInternal::faerie_fire_feral;
        creators["faerie fire"] = &DruidTriggerFactoryInternal::faerie_fire;
        creators["insect swarm"] = &DruidTriggerFactoryInternal::insect_swarm;
        creators["insect swarm on attacker"] = &DruidTriggerFactoryInternal::insect_swarm_on_attacker;
        creators["moonfire"] = &DruidTriggerFactoryInternal::moonfire;
        creators["moonfire on attacker"] = &DruidTriggerFactoryInternal::moonfire_on_attacker;
        creators["berserk"] = &DruidTriggerFactoryInternal::berserk;
        creators["berserk active"] = &DruidTriggerFactoryInternal::berserk_active;
        creators["savage roar"] = &DruidTriggerFactoryInternal::savage_roar;
        creators["rake"] = &DruidTriggerFactoryInternal::rake;
        creators["mark of the wild"] = &DruidTriggerFactoryInternal::mark_of_the_wild;
        creators["mark of the wild on party"] = &DruidTriggerFactoryInternal::mark_of_the_wild_on_party;
        creators["party member cure poison"] = &DruidTriggerFactoryInternal::party_member_cure_poison;
        creators["entangling roots"] = &DruidTriggerFactoryInternal::entangling_roots;
        creators["entangling roots kite"] = &DruidTriggerFactoryInternal::entangling_roots_kite;
        creators["hibernate"] = &DruidTriggerFactoryInternal::hibernate;
        creators["bear form"] = &DruidTriggerFactoryInternal::bear_form;
        creators["cat form"] = &DruidTriggerFactoryInternal::cat_form;
        creators["eclipse (solar)"] = &DruidTriggerFactoryInternal::eclipse_solar;
        creators["eclipse (lunar)"] = &DruidTriggerFactoryInternal::eclipse_lunar;
        creators["bash on enemy healer"] = &DruidTriggerFactoryInternal::bash_on_enemy_healer;
        creators["nature's swiftness active"] = &DruidTriggerFactoryInternal::natures_swiftness_active;
        creators["party member remove curse"] = &DruidTriggerFactoryInternal::party_member_remove_curse;
        creators["mangle (bear)"] = &DruidTriggerFactoryInternal::mangle_bear_trigger;
        creators["lacerate"] = &DruidTriggerFactoryInternal::lacerate_trigger;
        creators["demoralizing roar"] = &DruidTriggerFactoryInternal::demoralize_roar;
        creators["mangle (cat)"] = &DruidTriggerFactoryInternal::mangle_cat;
        creators["ferocious bite time"] = &DruidTriggerFactoryInternal::ferocious_bite_time;
        creators["ferocious bite execute"] = &DruidTriggerFactoryInternal::ferocious_bite_execute;
        creators["hurricane channel check"] = &DruidTriggerFactoryInternal::hurricane_channel_check;
        creators["no healer dps strategy"] = &DruidTriggerFactoryInternal::no_healer_dps_strategy;
        creators["starfall"] = &DruidTriggerFactoryInternal::starfall;
        creators["force of nature"] = &DruidTriggerFactoryInternal::force_of_nature;
        creators["cyclone"] = &DruidTriggerFactoryInternal::cyclone;
        creators["cyclone on player"] = &DruidTriggerFactoryInternal::cyclone_on_player;
        creators["predator's swiftness"] = &DruidTriggerFactoryInternal::predators_swiftness;
        creators["predator's swiftness and cyclone"] = &DruidTriggerFactoryInternal::predators_swiftness_and_cyclone;
        creators["predator's swiftness and hibernate"] =
            &DruidTriggerFactoryInternal::predators_swiftness_and_hibernate;
        creators["predator's swiftness and entangling roots"] =
            &DruidTriggerFactoryInternal::predators_swiftness_and_entangling_roots;
        creators["predator's swiftness and combat party member dead"] =
            &DruidTriggerFactoryInternal::predators_swiftness_and_combat_party_member_dead;
        creators["clearcasting and medium aoe"] = &DruidTriggerFactoryInternal::clearcasting_and_medium_aoe;
        creators["prowl"] = &DruidTriggerFactoryInternal::prowl_trigger;
        creators["unstealth"] = &DruidTriggerFactoryInternal::unstealth;
        creators["rejuvenation blanket"] = &DruidTriggerFactoryInternal::rejuvenation_blanket;
        creators["wild growth blanket"] = &DruidTriggerFactoryInternal::wild_growth_blanket;
        creators["healer should attack and not blanketing"] =
            &DruidTriggerFactoryInternal::healer_should_attack_and_not_blanketing;
        creators["aquatic form"] = &DruidTriggerFactoryInternal::aquatic_form;
        creators["aquatic form in combat"] = &DruidTriggerFactoryInternal::aquatic_form_in_combat;
        creators["snared in form"] = &DruidTriggerFactoryInternal::snared_in_form;
    }

private:
    /// Makes the trigger "nature's swiftness active".
    static Trigger* natures_swiftness_active(PlayerbotAI* botAI) { return new NaturesSwiftnessActiveTrigger(botAI); }
    /// Makes the trigger "clearcasting".
    static Trigger* clearcasting(PlayerbotAI* botAI) { return new ClearcastingTrigger(botAI); }
    /// Makes the trigger "eclipse (solar)".
    static Trigger* eclipse_solar(PlayerbotAI* botAI) { return new EclipseSolarTrigger(botAI); }
    /// Makes the trigger "eclipse (lunar)".
    static Trigger* eclipse_lunar(PlayerbotAI* botAI) { return new EclipseLunarTrigger(botAI); }
    /// Makes the trigger "thorns".
    static Trigger* thorns(PlayerbotAI* botAI) { return new ThornsTrigger(botAI); }
    /// Makes the trigger "thorns on main tank".
    static Trigger* thorns_on_main_tank(PlayerbotAI* botAI) { return new ThornsOnMainTankTrigger(botAI); }
    /// Makes the trigger "bash".
    static Trigger* bash(PlayerbotAI* botAI) { return new BashInterruptSpellTrigger(botAI); }
    /// Makes the trigger "faerie fire (feral)".
    static Trigger* faerie_fire_feral(PlayerbotAI* botAI) { return new FaerieFireFeralTrigger(botAI); }
    /// Makes the trigger "insect swarm".
    static Trigger* insect_swarm(PlayerbotAI* botAI) { return new InsectSwarmTrigger(botAI); }
    /// Makes the trigger "insect swarm on attacker".
    static Trigger* insect_swarm_on_attacker(PlayerbotAI* botAI) { return new InsectSwarmOnAttackerTrigger(botAI); }
    /// Makes the trigger "moonfire".
    static Trigger* moonfire(PlayerbotAI* botAI) { return new MoonfireTrigger(botAI); }
    /// Makes the trigger "moonfire on attacker".
    static Trigger* moonfire_on_attacker(PlayerbotAI* botAI) { return new MoonfireOnAttackerTrigger(botAI); }
    /// Makes the trigger "faerie fire".
    static Trigger* faerie_fire(PlayerbotAI* botAI) { return new FaerieFireTrigger(botAI); }
    /// Makes the trigger "berserk".
    static Trigger* berserk(PlayerbotAI* botAI) { return new BerserkTrigger(botAI); }
    /// Makes the trigger "berserk active".
    static Trigger* berserk_active(PlayerbotAI* botAI) { return new BerserkActiveTrigger(botAI); }
    /// Makes the trigger "savage roar".
    static Trigger* savage_roar(PlayerbotAI* botAI) { return new SavageRoarTrigger(botAI); }
    /// Makes the trigger "rake".
    static Trigger* rake(PlayerbotAI* botAI) { return new RakeTrigger(botAI); }
    /// Makes the trigger "mark of the wild".
    static Trigger* mark_of_the_wild(PlayerbotAI* botAI) { return new MarkOfTheWildTrigger(botAI); }
    /// Makes the trigger "mark of the wild on party".
    static Trigger* mark_of_the_wild_on_party(PlayerbotAI* botAI) { return new MarkOfTheWildOnPartyTrigger(botAI); }
    /// Makes the trigger "party member cure poison".
    static Trigger* party_member_cure_poison(PlayerbotAI* botAI) { return new PartyMemberCurePoisonTrigger(botAI); }
    /// Makes the trigger "entangling roots".
    static Trigger* entangling_roots(PlayerbotAI* botAI) { return new EntanglingRootsTrigger(botAI); }
    /// Makes the trigger "entangling roots kite".
    static Trigger* entangling_roots_kite(PlayerbotAI* botAI) { return new EntanglingRootsKiteTrigger(botAI); }
    /// Makes the trigger "hibernate".
    static Trigger* hibernate(PlayerbotAI* botAI) { return new HibernateTrigger(botAI); }
    /// Makes the trigger "bear form".
    static Trigger* bear_form(PlayerbotAI* botAI) { return new BearFormTrigger(botAI); }
    /// Makes the trigger "cat form".
    static Trigger* cat_form(PlayerbotAI* botAI) { return new CatFormTrigger(botAI); }
    /// Makes the trigger "bash on enemy healer".
    static Trigger* bash_on_enemy_healer(PlayerbotAI* botAI) { return new BashInterruptEnemyHealerSpellTrigger(botAI); }
    /// Makes the trigger "party member remove curse".
    static Trigger* party_member_remove_curse(PlayerbotAI* botAI)
    {
        return new DruidPartyMemberRemoveCurseTrigger(botAI);
    }
    /// Makes the trigger "mangle (bear)".
    static Trigger* mangle_bear_trigger(PlayerbotAI* botAI) { return new MangleBearTrigger(botAI); }
    /// Makes the trigger "lacerate".
    static Trigger* lacerate_trigger(PlayerbotAI* botAI) { return new LacerateTrigger(botAI); }
    /// Makes the trigger "demoralizing roar".
    static Trigger* demoralize_roar(PlayerbotAI* botAI) { return new DemoralizeRoarTrigger(botAI); }
    /// Makes the trigger "mangle (cat)".
    static Trigger* mangle_cat(PlayerbotAI* botAI) { return new MangleCatTrigger(botAI); }
    /// Makes the trigger "ferocious bite time".
    static Trigger* ferocious_bite_time(PlayerbotAI* botAI) { return new FerociousBiteTimeTrigger(botAI); }
    /// Makes the trigger "ferocious bite execute".
    static Trigger* ferocious_bite_execute(PlayerbotAI* botAI) { return new FerociousBiteExecuteTrigger(botAI); }
    /// Makes the trigger "hurricane channel check".
    static Trigger* hurricane_channel_check(PlayerbotAI* botAI) { return new HurricaneChannelCheckTrigger(botAI); }
    /// Makes the trigger "no healer dps strategy".
    static Trigger* no_healer_dps_strategy(PlayerbotAI* botAI) { return new NoHealerDpsStrategyTrigger(botAI); }
    /// Makes the trigger "starfall".
    static Trigger* starfall(PlayerbotAI* botAI) { return new StarfallTrigger(botAI); }
    /// Makes the trigger "force of nature".
    static Trigger* force_of_nature(PlayerbotAI* botAI) { return new ForceOfNatureTrigger(botAI); }
    /// Makes the trigger "cyclone".
    static Trigger* cyclone(PlayerbotAI* botAI) { return new CycloneTrigger(botAI); }
    /// Makes the trigger "cyclone on player".
    static Trigger* cyclone_on_player(PlayerbotAI* botAI) { return new CyclonePlayerTrigger(botAI); }
    /// Makes the trigger "predator's swiftness".
    static Trigger* predators_swiftness(PlayerbotAI* botAI) { return new PredatorsSwiftnessTrigger(botAI); }
    /// Makes the trigger "predator's swiftness and cyclone".
    static Trigger* predators_swiftness_and_cyclone(PlayerbotAI* botAI)
    {
        return new TwoTriggers(botAI, "predator's swiftness", "cyclone");
    }
    /// Makes the trigger "predator's swiftness and hibernate".
    static Trigger* predators_swiftness_and_hibernate(PlayerbotAI* botAI)
    {
        return new TwoTriggers(botAI, "predator's swiftness", "hibernate");
    }
    /// Makes the trigger "predator's swiftness and entangling roots".
    static Trigger* predators_swiftness_and_entangling_roots(PlayerbotAI* botAI)
    {
        return new TwoTriggers(botAI, "predator's swiftness", "entangling roots");
    }
    /// Makes the trigger "predator's swiftness and combat party member dead".
    static Trigger* predators_swiftness_and_combat_party_member_dead(PlayerbotAI* botAI)
    {
        return new TwoTriggers(botAI, "predator's swiftness", "combat party member dead");
    }
    /// Makes the trigger "clearcasting and medium aoe".
    static Trigger* clearcasting_and_medium_aoe(PlayerbotAI* botAI)
    {
        return new TwoTriggers(botAI, "clearcasting", "medium aoe");
    }
    /// Makes the trigger "prowl".
    static Trigger* prowl_trigger(PlayerbotAI* botAI) { return new ProwlTrigger(botAI); }
    /// Makes the trigger "unstealth".
    static Trigger* unstealth(PlayerbotAI* botAI) { return new DruidUnstealthTrigger(botAI); }
    /// Makes the trigger "rejuvenation blanket".
    static Trigger* rejuvenation_blanket(PlayerbotAI* botAI)
    {
        return new BlanketHotTrigger(botAI, "rejuvenation blanket", "rejuvenation");
    }
    /// Makes the trigger "wild growth blanket".
    static Trigger* wild_growth_blanket(PlayerbotAI* botAI)
    {
        return new BlanketHotTrigger(botAI, "wild growth blanket", "wild growth");
    }
    /// Makes the trigger "healer should attack and not blanketing".
    static Trigger* healer_should_attack_and_not_blanketing(PlayerbotAI* botAI)
    {
        return new HealerShouldAttackAndNotBlanketingTrigger(botAI);
    }
    /// Makes the trigger "aquatic form".
    static Trigger* aquatic_form(PlayerbotAI* botAI) { return new AquaticFormTrigger(botAI); }
    /// Makes the trigger "aquatic form in combat".
    static Trigger* aquatic_form_in_combat(PlayerbotAI* botAI) { return new AquaticFormInCombatTrigger(botAI); }
    /// Makes the trigger "snared in form".
    static Trigger* snared_in_form(PlayerbotAI* botAI) { return new SnaredInFormTrigger(botAI); }
};

/// The actions of a druid, by name.
class DruidAiObjectContextInternal : public NamedObjectContext<Action>
{
public:
    /// Fills the list of names.
    DruidAiObjectContextInternal()
    {
        creators["feral charge - bear"] = &DruidAiObjectContextInternal::feral_charge_bear;
        creators["feral charge - cat"] = &DruidAiObjectContextInternal::feral_charge_cat;
        creators["swipe (bear)"] = &DruidAiObjectContextInternal::swipe_bear;
        creators["faerie fire (feral)"] = &DruidAiObjectContextInternal::faerie_fire_feral;
        creators["faerie fire"] = &DruidAiObjectContextInternal::faerie_fire;
        creators["bear form"] = &DruidAiObjectContextInternal::bear_form;
        creators["dire bear form"] = &DruidAiObjectContextInternal::dire_bear_form;
        creators["moonkin form"] = &DruidAiObjectContextInternal::moonkin_form;
        creators["cat form"] = &DruidAiObjectContextInternal::cat_form;
        creators["tree form"] = &DruidAiObjectContextInternal::tree_form;
        creators["travel form"] = &DruidAiObjectContextInternal::travel_form;
        creators["aquatic form"] = &DruidAiObjectContextInternal::aquatic_form;
        creators["caster form"] = &DruidAiObjectContextInternal::caster_form;
        creators["cancel tree form"] = &DruidAiObjectContextInternal::cancel_tree_form;
        creators["cancel travel form"] = &DruidAiObjectContextInternal::cancel_travel_form;
        creators["cancel bear form"] = &DruidAiObjectContextInternal::cancel_bear_form;
        creators["cancel dire bear form"] = &DruidAiObjectContextInternal::cancel_dire_bear_form;
        creators["cancel cat form"] = &DruidAiObjectContextInternal::cancel_cat_form;
        creators["cancel moonkin form"] = &DruidAiObjectContextInternal::cancel_moonkin_form;
        creators["cancel aquatic form"] = &DruidAiObjectContextInternal::cancel_aquatic_form;
        creators["mangle (bear)"] = &DruidAiObjectContextInternal::mangle_bear;
        creators["maul"] = &DruidAiObjectContextInternal::maul;
        creators["bash"] = &DruidAiObjectContextInternal::bash;
        creators["growl"] = &DruidAiObjectContextInternal::growl;
        creators["challenging roar"] = &DruidAiObjectContextInternal::challenging_roar;
        creators["demoralizing roar"] = &DruidAiObjectContextInternal::demoralizing_roar;
        creators["entangling roots"] = &DruidAiObjectContextInternal::entangling_roots;
        creators["entangling roots on cc"] = &DruidAiObjectContextInternal::entangling_roots_on_cc;
        creators["hibernate on cc"] = &DruidAiObjectContextInternal::hibernate_on_cc;
        creators["cyclone on cc"] = &DruidAiObjectContextInternal::cyclone_on_cc;
        creators["cyclone on player"] = &DruidAiObjectContextInternal::cyclone_on_player;
        creators["wrath"] = &DruidAiObjectContextInternal::wrath;
        creators["starfall"] = &DruidAiObjectContextInternal::starfall;
        creators["insect swarm"] = &DruidAiObjectContextInternal::insect_swarm;
        creators["moonfire"] = &DruidAiObjectContextInternal::moonfire;
        creators["starfire"] = &DruidAiObjectContextInternal::starfire;
        creators["nature's grasp"] = &DruidAiObjectContextInternal::natures_grasp;
        creators["claw"] = &DruidAiObjectContextInternal::claw;
        creators["mangle (cat)"] = &DruidAiObjectContextInternal::mangle_cat;
        creators["swipe (cat)"] = &DruidAiObjectContextInternal::swipe_cat;
        creators["rake"] = &DruidAiObjectContextInternal::rake;
        creators["ferocious bite"] = &DruidAiObjectContextInternal::ferocious_bite;
        creators["rip"] = &DruidAiObjectContextInternal::rip;
        creators["maim"] = &DruidAiObjectContextInternal::maim;
        creators["cower"] = &DruidAiObjectContextInternal::cower;
        creators["survival instincts"] = &DruidAiObjectContextInternal::survival_instincts;
        creators["frenzied regeneration"] = &DruidAiObjectContextInternal::frenzied_regeneration;
        creators["thorns"] = &DruidAiObjectContextInternal::thorns;
        creators["thorns on main tank"] = &DruidAiObjectContextInternal::thorns_on_main_tank;
        creators["lifebloom on main tank"] = &DruidAiObjectContextInternal::lifebloom_on_main_tank;
        creators["cure poison on party"] = &DruidAiObjectContextInternal::cure_poison_on_party;
        creators["abolish poison on party"] = &DruidAiObjectContextInternal::abolish_poison_on_party;
        creators["berserk"] = &DruidAiObjectContextInternal::berserk;
        creators["tiger's fury"] = &DruidAiObjectContextInternal::tigers_fury;
        creators["savage roar"] = &DruidAiObjectContextInternal::savage_roar;
        creators["mark of the wild"] = &DruidAiObjectContextInternal::mark_of_the_wild;
        creators["mark of the wild on party"] = &DruidAiObjectContextInternal::mark_of_the_wild_on_party;
        creators["regrowth"] = &DruidAiObjectContextInternal::regrowth;
        creators["healing touch"] = &DruidAiObjectContextInternal::healing_touch;
        creators["regrowth on party"] = &DruidAiObjectContextInternal::regrowth_on_party;
        creators["rejuvenation on party"] = &DruidAiObjectContextInternal::rejuvenation_on_party;
        creators["healing touch on party"] = &DruidAiObjectContextInternal::healing_touch_on_party;
        creators["rebirth"] = &DruidAiObjectContextInternal::rebirth;
        creators["revive"] = &DruidAiObjectContextInternal::revive;
        creators["barkskin"] = &DruidAiObjectContextInternal::barkskin;
        creators["lacerate"] = &DruidAiObjectContextInternal::lacerate;
        creators["hurricane"] = &DruidAiObjectContextInternal::hurricane;
        creators["innervate"] = &DruidAiObjectContextInternal::innervate;
        creators["innervate on healer"] = &DruidAiObjectContextInternal::innervate_on_healer;
        creators["tranquility"] = &DruidAiObjectContextInternal::tranquility;
        creators["bash on enemy healer"] = &DruidAiObjectContextInternal::bash_on_enemy_healer;
        creators["nature's swiftness"] = &DruidAiObjectContextInternal::natures_swiftness;
        creators["prowl"] = &DruidAiObjectContextInternal::prowl;
        creators["unstealth"] = &DruidAiObjectContextInternal::unstealth;
        creators["dash"] = &DruidAiObjectContextInternal::dash;
        creators["shred"] = &DruidAiObjectContextInternal::shred;
        creators["ravage"] = &DruidAiObjectContextInternal::ravage;
        creators["pounce"] = &DruidAiObjectContextInternal::pounce;
        creators["wild growth on party"] = &DruidAiObjectContextInternal::wild_growth_on_party;
        creators["swiftmend on party"] = &DruidAiObjectContextInternal::swiftmend_on_party;
        creators["nourish on party"] = &DruidAiObjectContextInternal::nourish_on_party;
        creators["remove curse on party"] = &DruidAiObjectContextInternal::remove_curse_on_party;
        creators["insect swarm on attacker"] = &DruidAiObjectContextInternal::insect_swarm_on_attacker;
        creators["moonfire on attacker"] = &DruidAiObjectContextInternal::moonfire_on_attacker;
        creators["enrage"] = &DruidAiObjectContextInternal::enrage;
        creators["force of nature"] = &DruidAiObjectContextInternal::force_of_nature;
        creators["typhoon"] = &DruidAiObjectContextInternal::typhoon;
        creators["rejuvenation blanket"] = &DruidAiObjectContextInternal::rejuvenation_blanket;
        creators["wild growth blanket"] = &DruidAiObjectContextInternal::wild_growth_blanket;
    }

private:
    /// Makes the action "nature's swiftness".
    static Action* natures_swiftness(PlayerbotAI* botAI) { return new CastNaturesSwiftnessAction(botAI); }
    /// Makes the action "tranquility".
    static Action* tranquility(PlayerbotAI* botAI) { return new CastTranquilityAction(botAI); }
    /// Makes the action "feral charge - bear".
    static Action* feral_charge_bear(PlayerbotAI* botAI) { return new CastFeralChargeBearAction(botAI); }
    /// Makes the action "feral charge - cat".
    static Action* feral_charge_cat(PlayerbotAI* botAI) { return new CastFeralChargeCatAction(botAI); }
    /// Makes the action "swipe (bear)".
    static Action* swipe_bear(PlayerbotAI* botAI) { return new CastSwipeBearAction(botAI); }
    /// Makes the action "faerie fire (feral)".
    static Action* faerie_fire_feral(PlayerbotAI* botAI) { return new CastFaerieFireFeralAction(botAI); }
    /// Makes the action "faerie fire".
    static Action* faerie_fire(PlayerbotAI* botAI) { return new CastFaerieFireAction(botAI); }
    /// Makes the action "bear form".
    static Action* bear_form(PlayerbotAI* botAI) { return new CastBearFormAction(botAI); }
    /// Makes the action "dire bear form".
    static Action* dire_bear_form(PlayerbotAI* botAI) { return new CastDireBearFormAction(botAI); }
    /// Makes the action "cat form".
    static Action* cat_form(PlayerbotAI* botAI) { return new CastCatFormAction(botAI); }
    /// Makes the action "tree form".
    static Action* tree_form(PlayerbotAI* botAI) { return new CastTreeFormAction(botAI); }
    /// Makes the action "travel form".
    static Action* travel_form(PlayerbotAI* botAI) { return new CastTravelFormAction(botAI); }
    /// Makes the action "aquatic form".
    static Action* aquatic_form(PlayerbotAI* botAI) { return new CastAquaticFormAction(botAI); }
    /// Makes the action "caster form".
    static Action* caster_form(PlayerbotAI* botAI) { return new CastCasterFormAction(botAI); }
    /// Makes the action "cancel tree form".
    static Action* cancel_tree_form(PlayerbotAI* botAI) { return new CastCancelTreeFormAction(botAI); }
    /// Makes the action "cancel travel form".
    static Action* cancel_travel_form(PlayerbotAI* botAI) { return new CastCancelTravelFormAction(botAI); }
    /// Makes the action "cancel bear form".
    static Action* cancel_bear_form(PlayerbotAI* botAI) { return new CastCancelBearFormAction(botAI); }
    /// Makes the action "cancel dire bear form".
    static Action* cancel_dire_bear_form(PlayerbotAI* botAI) { return new CastCancelDireBearFormAction(botAI); }
    /// Makes the action "cancel cat form".
    static Action* cancel_cat_form(PlayerbotAI* botAI) { return new CastCancelCatFormAction(botAI); }
    /// Makes the action "cancel moonkin form".
    static Action* cancel_moonkin_form(PlayerbotAI* botAI) { return new CastCancelMoonkinFormAction(botAI); }
    /// Makes the action "cancel aquatic form".
    static Action* cancel_aquatic_form(PlayerbotAI* botAI) { return new CastCancelAquaticFormAction(botAI); }
    /// Makes the action "mangle (bear)".
    static Action* mangle_bear(PlayerbotAI* botAI) { return new CastMangleBearAction(botAI); }
    /// Makes the action "maul".
    static Action* maul(PlayerbotAI* botAI) { return new CastMaulAction(botAI); }
    /// Makes the action "bash".
    static Action* bash(PlayerbotAI* botAI) { return new CastBashAction(botAI); }
    /// Makes the action "growl".
    static Action* growl(PlayerbotAI* botAI) { return new CastGrowlAction(botAI); }
    /// Makes the action "challenging roar".
    static Action* challenging_roar(PlayerbotAI* botAI) { return new CastChallengingRoarAction(botAI); }
    /// Makes the action "demoralizing roar".
    static Action* demoralizing_roar(PlayerbotAI* botAI) { return new CastDemoralizingRoarAction(botAI); }
    /// Makes the action "moonkin form".
    static Action* moonkin_form(PlayerbotAI* botAI) { return new CastMoonkinFormAction(botAI); }
    /// Makes the action "entangling roots".
    static Action* entangling_roots(PlayerbotAI* botAI) { return new CastEntanglingRootsAction(botAI); }
    /// Makes the action "hibernate on cc".
    static Action* hibernate_on_cc(PlayerbotAI* botAI) { return new CastHibernateCcAction(botAI); }
    /// Makes the action "entangling roots on cc".
    static Action* entangling_roots_on_cc(PlayerbotAI* botAI) { return new CastEntanglingRootsCcAction(botAI); }
    /// Makes the action "cyclone on cc".
    static Action* cyclone_on_cc(PlayerbotAI* botAI) { return new CastCycloneCcAction(botAI); }
    /// Makes the action "cyclone on player".
    static Action* cyclone_on_player(PlayerbotAI* botAI) { return new CastCyclonePlayerAction(botAI); }
    /// Makes the action "wrath".
    static Action* wrath(PlayerbotAI* botAI) { return new CastWrathAction(botAI); }
    /// Makes the action "starfall".
    static Action* starfall(PlayerbotAI* botAI) { return new CastStarfallAction(botAI); }
    /// Makes the action "insect swarm".
    static Action* insect_swarm(PlayerbotAI* botAI) { return new CastInsectSwarmAction(botAI); }
    /// Makes the action "moonfire".
    static Action* moonfire(PlayerbotAI* botAI) { return new CastMoonfireAction(botAI); }
    /// Makes the action "starfire".
    static Action* starfire(PlayerbotAI* botAI) { return new CastStarfireAction(botAI); }
    /// Makes the action "nature's grasp".
    static Action* natures_grasp(PlayerbotAI* botAI) { return new CastNaturesGraspAction(botAI); }
    /// Makes the action "claw".
    static Action* claw(PlayerbotAI* botAI) { return new CastClawAction(botAI); }
    /// Makes the action "mangle (cat)".
    static Action* mangle_cat(PlayerbotAI* botAI) { return new CastMangleCatAction(botAI); }
    /// Makes the action "swipe (cat)".
    static Action* swipe_cat(PlayerbotAI* botAI) { return new CastSwipeCatAction(botAI); }
    /// Makes the action "rake".
    static Action* rake(PlayerbotAI* botAI) { return new CastRakeAction(botAI); }
    /// Makes the action "ferocious bite".
    static Action* ferocious_bite(PlayerbotAI* botAI) { return new CastFerociousBiteAction(botAI); }
    /// Makes the action "rip".
    static Action* rip(PlayerbotAI* botAI) { return new CastRipAction(botAI); }
    /// Makes the action "maim".
    static Action* maim(PlayerbotAI* botAI) { return new CastMaimAction(botAI); }
    /// Makes the action "cower".
    static Action* cower(PlayerbotAI* botAI) { return new CastCowerAction(botAI); }
    /// Makes the action "survival instincts".
    static Action* survival_instincts(PlayerbotAI* botAI) { return new CastSurvivalInstinctsAction(botAI); }
    /// Makes the action "frenzied regeneration".
    static Action* frenzied_regeneration(PlayerbotAI* botAI) { return new CastFrenziedRegenerationAction(botAI); }
    /// Makes the action "thorns".
    static Action* thorns(PlayerbotAI* botAI) { return new CastThornsAction(botAI); }
    /// Makes the action "thorns on main tank".
    static Action* thorns_on_main_tank(PlayerbotAI* botAI) { return new CastThornsOnMainTankAction(botAI); }
    /// Makes the action "lifebloom on main tank".
    static Action* lifebloom_on_main_tank(PlayerbotAI* botAI) { return new CastLifebloomOnMainTankAction(botAI); }
    /// Makes the action "cure poison on party".
    static Action* cure_poison_on_party(PlayerbotAI* botAI) { return new CastCurePoisonOnPartyAction(botAI); }
    /// Makes the action "abolish poison on party".
    static Action* abolish_poison_on_party(PlayerbotAI* botAI) { return new CastAbolishPoisonOnPartyAction(botAI); }
    /// Makes the action "berserk".
    static Action* berserk(PlayerbotAI* botAI) { return new CastBerserkAction(botAI); }
    /// Makes the action "tiger's fury".
    static Action* tigers_fury(PlayerbotAI* botAI) { return new CastTigersFuryAction(botAI); }
    /// Makes the action "savage roar".
    static Action* savage_roar(PlayerbotAI* botAI) { return new CastSavageRoarAction(botAI); }
    /// Makes the action "mark of the wild".
    static Action* mark_of_the_wild(PlayerbotAI* botAI) { return new CastMarkOfTheWildAction(botAI); }
    /// Makes the action "mark of the wild on party".
    static Action* mark_of_the_wild_on_party(PlayerbotAI* botAI) { return new CastMarkOfTheWildOnPartyAction(botAI); }
    /// Makes the action "regrowth".
    static Action* regrowth(PlayerbotAI* botAI) { return new CastRegrowthAction(botAI); }
    /// Makes the action "healing touch".
    static Action* healing_touch(PlayerbotAI* botAI) { return new CastHealingTouchAction(botAI); }
    /// Makes the action "regrowth on party".
    static Action* regrowth_on_party(PlayerbotAI* botAI) { return new CastRegrowthOnPartyAction(botAI); }
    /// Makes the action "rejuvenation on party".
    static Action* rejuvenation_on_party(PlayerbotAI* botAI) { return new CastRejuvenationOnPartyAction(botAI); }
    /// Makes the action "healing touch on party".
    static Action* healing_touch_on_party(PlayerbotAI* botAI) { return new CastHealingTouchOnPartyAction(botAI); }
    /// Makes the action "rebirth".
    static Action* rebirth(PlayerbotAI* botAI) { return new CastRebirthAction(botAI); }
    /// Makes the action "revive".
    static Action* revive(PlayerbotAI* botAI) { return new CastReviveAction(botAI); }
    /// Makes the action "barkskin".
    static Action* barkskin(PlayerbotAI* botAI) { return new CastBarkskinAction(botAI); }
    /// Makes the action "lacerate".
    static Action* lacerate(PlayerbotAI* botAI) { return new CastLacerateAction(botAI); }
    /// Makes the action "hurricane".
    static Action* hurricane(PlayerbotAI* botAI) { return new CastHurricaneAction(botAI); }
    /// Makes the action "innervate".
    static Action* innervate(PlayerbotAI* botAI) { return new CastInnervateAction(botAI); }
    /// Makes the action "innervate on healer".
    static Action* innervate_on_healer(PlayerbotAI* botAI) { return new CastInnervateOnHealerAction(botAI); }
    /// Makes the action "bash on enemy healer".
    static Action* bash_on_enemy_healer(PlayerbotAI* botAI) { return new CastBashOnEnemyHealerAction(botAI); }
    /// Makes the action "ravage".
    static Action* ravage(PlayerbotAI* botAI) { return new CastRavageAction(botAI); }
    /// Makes the action "pounce".
    static Action* pounce(PlayerbotAI* botAI) { return new CastPounceAction(botAI); }
    /// Makes the action "prowl".
    static Action* prowl(PlayerbotAI* botAI) { return new CastProwlAction(botAI); }
    /// Makes the action "unstealth".
    static Action* unstealth(PlayerbotAI* botAI) { return new DruidUnstealthAction(botAI); }
    /// Makes the action "dash".
    static Action* dash(PlayerbotAI* botAI) { return new CastDashAction(botAI); }
    /// Makes the action "shred".
    static Action* shred(PlayerbotAI* botAI) { return new CastShredAction(botAI); }
    /// Makes the action "wild growth on party".
    static Action* wild_growth_on_party(PlayerbotAI* botAI) { return new CastWildGrowthOnPartyAction(botAI); }
    /// Makes the action "swiftmend on party".
    static Action* swiftmend_on_party(PlayerbotAI* botAI) { return new CastPartySwiftmendAction(botAI); }
    /// Makes the action "nourish on party".
    static Action* nourish_on_party(PlayerbotAI* botAI) { return new CastPartyNourishAction(botAI); }
    /// Makes the action "remove curse on party".
    static Action* remove_curse_on_party(PlayerbotAI* botAI) { return new CastDruidRemoveCurseOnPartyAction(botAI); }
    /// Makes the action "insect swarm on attacker".
    static Action* insect_swarm_on_attacker(PlayerbotAI* botAI) { return new CastInsectSwarmOnAttackerAction(botAI); }
    /// Makes the action "moonfire on attacker".
    static Action* moonfire_on_attacker(PlayerbotAI* botAI) { return new CastMoonfireOnAttackerAction(botAI); }
    /// Makes the action "enrage".
    static Action* enrage(PlayerbotAI* botAI) { return new CastEnrageAction(botAI); }
    /// Makes the action "force of nature".
    static Action* force_of_nature(PlayerbotAI* botAI) { return new CastForceOfNatureAction(botAI); }
    /// Makes the action "typhoon".
    static Action* typhoon(PlayerbotAI* botAI) { return new CastTyphoonAction(botAI); }
    /// Makes the action "rejuvenation blanket".
    static Action* rejuvenation_blanket(PlayerbotAI* botAI) { return new CastRejuvenationBlanketAction(botAI); }
    /// Makes the action "wild growth blanket".
    static Action* wild_growth_blanket(PlayerbotAI* botAI) { return new CastWildGrowthBlanketAction(botAI); }
};

SharedNamedObjectContextList<Strategy> DruidAiObjectContext::sharedStrategyContexts;
SharedNamedObjectContextList<Action> DruidAiObjectContext::sharedActionContexts;
SharedNamedObjectContextList<Trigger> DruidAiObjectContext::sharedTriggerContexts;
SharedNamedObjectContextList<UntypedValue> DruidAiObjectContext::sharedValueContexts;

DruidAiObjectContext::DruidAiObjectContext(PlayerbotAI* botAI)
    : AiObjectContext(botAI, sharedStrategyContexts, sharedActionContexts, sharedTriggerContexts, sharedValueContexts)
{
}

void DruidAiObjectContext::BuildSharedContexts()
{
    BuildSharedStrategyContexts(sharedStrategyContexts);
    BuildSharedActionContexts(sharedActionContexts);
    BuildSharedTriggerContexts(sharedTriggerContexts);
    BuildSharedValueContexts(sharedValueContexts);
}

void DruidAiObjectContext::BuildSharedStrategyContexts(SharedNamedObjectContextList<Strategy>& strategyContexts)
{
    AiObjectContext::BuildSharedStrategyContexts(strategyContexts);
    strategyContexts.Add(new DruidStrategyFactoryInternal());
    strategyContexts.Add(new DruidDruidStrategyFactoryInternal());
}

void DruidAiObjectContext::BuildSharedActionContexts(SharedNamedObjectContextList<Action>& actionContexts)
{
    AiObjectContext::BuildSharedActionContexts(actionContexts);
    actionContexts.Add(new DruidAiObjectContextInternal());
}

void DruidAiObjectContext::BuildSharedTriggerContexts(SharedNamedObjectContextList<Trigger>& triggerContexts)
{
    AiObjectContext::BuildSharedTriggerContexts(triggerContexts);
    triggerContexts.Add(new DruidTriggerFactoryInternal());
}

/// The values of a druid, by name.
class DruidValueContextInternal : public NamedObjectContext<UntypedValue>
{
public:
    /// Fills the list of names.
    DruidValueContextInternal()
    {
        creators["eclipse solar proc time"] = &DruidValueContextInternal::eclipse_solar_proc_time;
        creators["eclipse lunar proc time"] = &DruidValueContextInternal::eclipse_lunar_proc_time;
        creators["blanket hot target"] = &DruidValueContextInternal::blanket_hot_target;
    }

private:
    /// Makes the value "eclipse solar proc time".
    static UntypedValue* eclipse_solar_proc_time(PlayerbotAI* botAI) { return new EclipseSolarProcTimeValue(botAI); }
    /// Makes the value "eclipse lunar proc time".
    static UntypedValue* eclipse_lunar_proc_time(PlayerbotAI* botAI) { return new EclipseLunarProcTimeValue(botAI); }
    /// Makes the value "blanket hot target".
    static UntypedValue* blanket_hot_target(PlayerbotAI* botAI) { return new BlanketHotTargetValue(botAI); }
};

void DruidAiObjectContext::BuildSharedValueContexts(SharedNamedObjectContextList<UntypedValue>& valueContexts)
{
    AiObjectContext::BuildSharedValueContexts(valueContexts);
    valueContexts.Add(new DruidValueContextInternal());
}
