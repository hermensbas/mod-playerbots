/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "PriestAiObjectContext.h"
#include "DiscPriestStrategy.h"
#include "GenericPriestStrategy.h"
#include "HolyPriestStrategy.h"
#include "NamedObjectContext.h"
#include "Playerbots.h"
#include "PriestActions.h"
#include "PriestNonCombatStrategy.h"
#include "PriestTriggers.h"
#include "PullStrategy.h"
#include "ShadowPriestStrategy.h"

/// The strategies of a priest, by name.
class PriestStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    PriestStrategyFactoryInternal()
    {
        creators["nc"] = &PriestStrategyFactoryInternal::nc;
        creators["pull"] = &PriestStrategyFactoryInternal::pull;
        creators["aoe"] = &PriestStrategyFactoryInternal::shadow_aoe;
        creators["shadow aoe"] = &PriestStrategyFactoryInternal::shadow_aoe;
        creators["dps debuff"] = &PriestStrategyFactoryInternal::shadow_debuff;
        creators["shadow debuff"] = &PriestStrategyFactoryInternal::shadow_debuff;
        creators["cure"] = &PriestStrategyFactoryInternal::cure;
        creators["buff"] = &PriestStrategyFactoryInternal::buff;
        creators["boost"] = &PriestStrategyFactoryInternal::boost;
        creators["rshadow"] = &PriestStrategyFactoryInternal::rshadow;
        creators["cc"] = &PriestStrategyFactoryInternal::cc;
        creators["healer dps"] = &PriestStrategyFactoryInternal::healer_dps;
    }

private:
    /// Makes the strategy "cc".
    static Strategy* cc(PlayerbotAI* botAI) { return new PriestCcStrategy(botAI); }
    /// Makes the strategy "rshadow".
    static Strategy* rshadow(PlayerbotAI* botAI) { return new PriestShadowResistanceStrategy(botAI); }
    /// Makes the strategy "boost".
    static Strategy* boost(PlayerbotAI* botAI) { return new PriestBoostStrategy(botAI); }
    /// Makes the strategy "buff".
    static Strategy* buff(PlayerbotAI* botAI) { return new PriestBuffStrategy(botAI); }
    /// Makes the strategy "nc".
    static Strategy* nc(PlayerbotAI* botAI) { return new PriestNonCombatStrategy(botAI); }
    /// Makes the strategy "aoe" and "shadow aoe".
    static Strategy* shadow_aoe(PlayerbotAI* botAI) { return new ShadowPriestAoeStrategy(botAI); }
    /// Makes the strategy "pull".
    static Strategy* pull(PlayerbotAI* botAI) { return new PullStrategy(botAI, "shoot"); }
    /// Makes the strategy "dps debuff" and "shadow debuff".
    static Strategy* shadow_debuff(PlayerbotAI* botAI) { return new ShadowPriestDebuffStrategy(botAI); }
    /// Makes the strategy "cure".
    static Strategy* cure(PlayerbotAI* botAI) { return new PriestCureStrategy(botAI); }
    /// Makes the strategy "healer dps".
    static Strategy* healer_dps(PlayerbotAI* botAI) { return new PriestHealerDpsStrategy(botAI); }
};

/// Strategies of a priest: only one of these at a time.
class PriestCombatStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    PriestCombatStrategyFactoryInternal() : NamedObjectContext<Strategy>(false, true)
    {
        creators["disc"] = &PriestCombatStrategyFactoryInternal::disc;
        creators["heal"] = &PriestCombatStrategyFactoryInternal::disc;
        creators["shadow"] = &PriestCombatStrategyFactoryInternal::shadow;
        creators["dps"] = &PriestCombatStrategyFactoryInternal::shadow;
        creators["holy dps"] = &PriestCombatStrategyFactoryInternal::holy_dps;
        creators["holy"] = &PriestCombatStrategyFactoryInternal::holy_heal;
        creators["holy heal"] = &PriestCombatStrategyFactoryInternal::holy_heal;
    }

private:
    /// Makes the strategy "disc" and "heal".
    static Strategy* disc(PlayerbotAI* botAI) { return new DiscPriestStrategy(botAI); }
    /// Makes the strategy "shadow" and "dps".
    static Strategy* shadow(PlayerbotAI* botAI) { return new ShadowPriestStrategy(botAI); }
    /// Makes the strategy "holy dps".
    static Strategy* holy_dps(PlayerbotAI* botAI) { return new HolyDpsPriestStrategy(botAI); }
    /// Makes the strategy "holy" and "holy heal".
    static Strategy* holy_heal(PlayerbotAI* botAI) { return new HolyHealPriestStrategy(botAI); }
};

/// The triggers of a priest, by name.
class PriestTriggerFactoryInternal : public NamedObjectContext<Trigger>
{
public:
    /// Fills the list of names.
    PriestTriggerFactoryInternal()
    {
        creators["devouring plague"] = &PriestTriggerFactoryInternal::devouring_plague;
        creators["shadow word: pain"] = &PriestTriggerFactoryInternal::shadow_word_pain;
        creators["shadow word: pain on attacker"] = &PriestTriggerFactoryInternal::shadow_word_pain_on_attacker;
        creators["dispel magic"] = &PriestTriggerFactoryInternal::dispel_magic;
        creators["dispel magic on party"] = &PriestTriggerFactoryInternal::dispel_magic_party_member;
        creators["cure disease"] = &PriestTriggerFactoryInternal::cure_disease;
        creators["party member cure disease"] = &PriestTriggerFactoryInternal::party_member_cure_disease;
        creators["power word: fortitude on party"] = &PriestTriggerFactoryInternal::power_word_fortitude_on_party;
        creators["divine spirit on party"] = &PriestTriggerFactoryInternal::divine_spirit_on_party;
        creators["inner fire"] = &PriestTriggerFactoryInternal::inner_fire;
        creators["vampiric touch"] = &PriestTriggerFactoryInternal::vampiric_touch;
        creators["vampiric touch on attacker"] = &PriestTriggerFactoryInternal::vampiric_touch_on_attacker;
        creators["shadowform"] = &PriestTriggerFactoryInternal::shadowform;
        creators["vampiric embrace"] = &PriestTriggerFactoryInternal::vampiric_embrace;
        creators["power infusion"] = &PriestTriggerFactoryInternal::power_infusion;
        creators["pain suppression on party"] = &PriestTriggerFactoryInternal::pain_suppression_on_party;
        creators["shadow protection"] = &PriestTriggerFactoryInternal::shadow_protection;
        creators["shadow protection on party"] = &PriestTriggerFactoryInternal::shadow_protection_on_party;
        creators["shackle undead"] = &PriestTriggerFactoryInternal::shackle_undead;
        creators["holy fire"] = &PriestTriggerFactoryInternal::holy_fire;
        creators["fear ward on main tank"] = &PriestTriggerFactoryInternal::fear_ward_on_main_tank;
        creators["fear ward"] = &PriestTriggerFactoryInternal::fear_ward;
        creators["binding heal"] = &PriestTriggerFactoryInternal::binding_heal;
        creators["lightwell"] = &PriestTriggerFactoryInternal::lightwell;
        creators["mass dispel"] = &PriestTriggerFactoryInternal::mass_dispel;
        creators["silence"] = &PriestTriggerFactoryInternal::silence;
        creators["silence on enemy healer"] = &PriestTriggerFactoryInternal::silence_on_enemy_healer;
        creators["psychic horror on enemy player"] = &PriestTriggerFactoryInternal::psychic_horror_on_enemy_player;
        creators["shadowfiend"] = &PriestTriggerFactoryInternal::shadowfiend;
        creators["mind sear channel check"] = &PriestTriggerFactoryInternal::mind_sear_channel_check;
    }

private:
    /// Makes the trigger "pain suppression on party".
    static Trigger* pain_suppression_on_party(PlayerbotAI* botAI) { return new PainSuppressionOnPartyTrigger(botAI); }
    /// Makes the trigger "vampiric embrace".
    static Trigger* vampiric_embrace(PlayerbotAI* botAI) { return new VampiricEmbraceTrigger(botAI); }
    /// Makes the trigger "shadowform".
    static Trigger* shadowform(PlayerbotAI* botAI) { return new ShadowformTrigger(botAI); }
    /// Makes the trigger "vampiric touch".
    static Trigger* vampiric_touch(PlayerbotAI* botAI) { return new VampiricTouchTrigger(botAI); }
    /// Makes the trigger "vampiric touch on attacker".
    static Trigger* vampiric_touch_on_attacker(PlayerbotAI* botAI) { return new VampiricTouchOnAttackerTrigger(botAI); }
    /// Makes the trigger "devouring plague".
    static Trigger* devouring_plague(PlayerbotAI* botAI) { return new DevouringPlagueTrigger(botAI); }
    /// Makes the trigger "shadow word: pain".
    static Trigger* shadow_word_pain(PlayerbotAI* botAI) { return new ShadowWordPainTrigger(botAI); }
    /// Makes the trigger "shadow word: pain on attacker".
    static Trigger* shadow_word_pain_on_attacker(PlayerbotAI* botAI)
    {
        return new ShadowWordPainOnAttackerTrigger(botAI);
    }
    /// Makes the trigger "dispel magic".
    static Trigger* dispel_magic(PlayerbotAI* botAI) { return new DispelMagicTrigger(botAI); }
    /// Makes the trigger "dispel magic on party".
    static Trigger* dispel_magic_party_member(PlayerbotAI* botAI) { return new DispelMagicPartyMemberTrigger(botAI); }
    /// Makes the trigger "cure disease".
    static Trigger* cure_disease(PlayerbotAI* botAI) { return new CureDiseaseTrigger(botAI); }
    /// Makes the trigger "party member cure disease".
    static Trigger* party_member_cure_disease(PlayerbotAI* botAI) { return new PartyMemberCureDiseaseTrigger(botAI); }
    /// Makes the trigger "power word: fortitude on party".
    static Trigger* power_word_fortitude_on_party(PlayerbotAI* botAI)
    {
        return new PowerWordFortitudeOnPartyTrigger(botAI);
    }
    /// Makes the trigger "divine spirit on party".
    static Trigger* divine_spirit_on_party(PlayerbotAI* botAI) { return new DivineSpiritOnPartyTrigger(botAI); }
    /// Makes the trigger "inner fire".
    static Trigger* inner_fire(PlayerbotAI* botAI) { return new InnerFireTrigger(botAI); }
    /// Makes the trigger "power infusion".
    static Trigger* power_infusion(PlayerbotAI* botAI) { return new PowerInfusionTrigger(botAI); }
    /// Makes the trigger "shadow protection on party".
    static Trigger* shadow_protection_on_party(PlayerbotAI* botAI) { return new ShadowProtectionOnPartyTrigger(botAI); }
    /// Makes the trigger "shadow protection".
    static Trigger* shadow_protection(PlayerbotAI* botAI) { return new ShadowProtectionTrigger(botAI); }
    /// Makes the trigger "shackle undead".
    static Trigger* shackle_undead(PlayerbotAI* botAI) { return new ShackleUndeadTrigger(botAI); }
    /// Makes the trigger "fear ward".
    static Trigger* fear_ward(PlayerbotAI* botAI) { return new FearWardTrigger(botAI); }
    /// Makes the trigger "fear ward on main tank".
    static Trigger* fear_ward_on_main_tank(PlayerbotAI* botAI) { return new FearWardOnMainTankTrigger(botAI); }
    /// Makes the trigger "holy fire".
    static Trigger* holy_fire(PlayerbotAI* botAI) { return new HolyFireTrigger(botAI); }
    /// Makes the trigger "shadowfiend".
    static Trigger* shadowfiend(PlayerbotAI* botAI) { return new ShadowfiendTrigger(botAI); }
    /// Makes the trigger "silence on enemy healer".
    static Trigger* silence_on_enemy_healer(PlayerbotAI* botAI) { return new SilenceEnemyHealerTrigger(botAI); }
    /// Makes the trigger "silence".
    static Trigger* silence(PlayerbotAI* botAI) { return new SilenceTrigger(botAI); }
    /// Makes the trigger "psychic horror on enemy player".
    static Trigger* psychic_horror_on_enemy_player(PlayerbotAI* botAI)
    {
        return new SnarePlayerTrigger(botAI, "psychic horror");
    }
    /// Makes the trigger "binding heal".
    static Trigger* binding_heal(PlayerbotAI* botAI) { return new BindingHealTrigger(botAI); }
    /// Makes the trigger "lightwell".
    static Trigger* lightwell(PlayerbotAI* botAI) { return new LightwellTrigger(botAI); }
    /// Makes the trigger "mass dispel".
    static Trigger* mass_dispel(PlayerbotAI* botAI) { return new MassDispelTrigger(botAI); }
    /// Makes the trigger "mind sear channel check".
    static Trigger* mind_sear_channel_check(PlayerbotAI* botAI) { return new MindSearChannelCheckTrigger(botAI); }
};

/// The actions of a priest, by name.
class PriestAiObjectContextInternal : public NamedObjectContext<Action>
{
public:
    /// Fills the list of names.
    PriestAiObjectContextInternal()
    {
        creators["power infusion"] = &PriestAiObjectContextInternal::power_infusion;
        creators["inner focus"] = &PriestAiObjectContextInternal::inner_focus;
        creators["shadow word: pain"] = &PriestAiObjectContextInternal::shadow_word_pain;
        creators["shadow word: pain on attacker"] = &PriestAiObjectContextInternal::shadow_word_pain_on_attacker;
        creators["devouring plague"] = &PriestAiObjectContextInternal::devouring_plague;
        creators["mind flay"] = &PriestAiObjectContextInternal::mind_flay;
        creators["holy fire"] = &PriestAiObjectContextInternal::holy_fire;
        creators["smite"] = &PriestAiObjectContextInternal::smite;
        creators["mind blast"] = &PriestAiObjectContextInternal::mind_blast;
        creators["shadowform"] = &PriestAiObjectContextInternal::shadowform;
        creators["remove shadowform"] = &PriestAiObjectContextInternal::remove_shadowform;
        creators["holy nova"] = &PriestAiObjectContextInternal::holy_nova;
        creators["power word: fortitude on party"] = &PriestAiObjectContextInternal::power_word_fortitude_on_party;
        creators["divine spirit on party"] = &PriestAiObjectContextInternal::divine_spirit_on_party;
        creators["power word: shield"] = &PriestAiObjectContextInternal::power_word_shield;
        creators["power word: shield on party"] = &PriestAiObjectContextInternal::power_word_shield_on_party;
        creators["power word: shield on not full"] = &PriestAiObjectContextInternal::power_word_shield_on_not_full;
        creators["renew"] = &PriestAiObjectContextInternal::renew;
        creators["renew on party"] = &PriestAiObjectContextInternal::renew_on_party;
        creators["greater heal"] = &PriestAiObjectContextInternal::greater_heal;
        creators["greater heal on party"] = &PriestAiObjectContextInternal::greater_heal_on_party;
        creators["heal"] = &PriestAiObjectContextInternal::heal;
        creators["heal on party"] = &PriestAiObjectContextInternal::heal_on_party;
        creators["lesser heal"] = &PriestAiObjectContextInternal::lesser_heal;
        creators["lesser heal on party"] = &PriestAiObjectContextInternal::lesser_heal_on_party;
        creators["flash heal"] = &PriestAiObjectContextInternal::flash_heal;
        creators["flash heal on party"] = &PriestAiObjectContextInternal::flash_heal_on_party;
        creators["dispel magic"] = &PriestAiObjectContextInternal::dispel_magic;
        creators["dispel magic on party"] = &PriestAiObjectContextInternal::dispel_magic_on_party;
        creators["cure disease"] = &PriestAiObjectContextInternal::cure_disease;
        creators["cure disease on party"] = &PriestAiObjectContextInternal::cure_disease_on_party;
        creators["abolish disease"] = &PriestAiObjectContextInternal::abolish_disease;
        creators["abolish disease on party"] = &PriestAiObjectContextInternal::abolish_disease_on_party;
        creators["fade"] = &PriestAiObjectContextInternal::fade;
        creators["inner fire"] = &PriestAiObjectContextInternal::inner_fire;
        creators["resurrection"] = &PriestAiObjectContextInternal::resurrection;
        creators["circle of healing on party"] = &PriestAiObjectContextInternal::circle_of_healing;
        creators["psychic scream"] = &PriestAiObjectContextInternal::psychic_scream;
        creators["vampiric touch"] = &PriestAiObjectContextInternal::vampiric_touch;
        creators["vampiric touch on attacker"] = &PriestAiObjectContextInternal::vampiric_touch_on_attacker;
        creators["vampiric embrace"] = &PriestAiObjectContextInternal::vampiric_embrace;
        creators["dispersion"] = &PriestAiObjectContextInternal::dispersion;
        creators["shadow protection"] = &PriestAiObjectContextInternal::shadow_protection;
        creators["shadow protection on party"] = &PriestAiObjectContextInternal::shadow_protection_on_party;
        creators["shackle undead"] = &PriestAiObjectContextInternal::shackle_undead;
        creators["silence"] = &PriestAiObjectContextInternal::silence;
        creators["silence on enemy healer"] = &PriestAiObjectContextInternal::silence_on_enemy_healer;
        creators["psychic horror on snare target"] = &PriestAiObjectContextInternal::psychic_horror_on_snare_target;
        creators["mana burn"] = &PriestAiObjectContextInternal::mana_burn;
        creators["prayer of healing on party"] = &PriestAiObjectContextInternal::prayer_of_healing;
        creators["lightwell"] = &PriestAiObjectContextInternal::lightwell;
        creators["desperate prayer"] = &PriestAiObjectContextInternal::desperate_prayer;
        creators["fear ward on main tank"] = &PriestAiObjectContextInternal::fear_ward_on_main_tank;
        creators["fear ward"] = &PriestAiObjectContextInternal::fear_ward;
        creators["starshards"] = &PriestAiObjectContextInternal::starshards;
        creators["shadow word: death"] = &PriestAiObjectContextInternal::shadow_word_death;
        creators["shadowfiend"] = &PriestAiObjectContextInternal::shadowfiend;
        creators["mass dispel"] = &PriestAiObjectContextInternal::mass_dispel;
        creators["pain suppression"] = &PriestAiObjectContextInternal::pain_suppression;
        creators["pain suppression on party"] = &PriestAiObjectContextInternal::pain_suppression_on_party;
        creators["prayer of mending on party"] = &PriestAiObjectContextInternal::prayer_of_mending;
        creators["binding heal"] = &PriestAiObjectContextInternal::binding_heal;
        creators["penance on party"] = &PriestAiObjectContextInternal::penance_on_party;
        creators["hymn of hope"] = &PriestAiObjectContextInternal::hymn_of_hope;
        creators["divine hymn"] = &PriestAiObjectContextInternal::divine_hymn;
        creators["mind sear"] = &PriestAiObjectContextInternal::mind_sear;
        creators["guardian spirit on party"] = &PriestAiObjectContextInternal::guardian_spirit_on_party;
    }

private:
    /// Makes the action "shadow protection on party".
    static Action* shadow_protection_on_party(PlayerbotAI* botAI)
    {
        return new CastShadowProtectionOnPartyAction(botAI);
    }
    /// Makes the action "shadow protection".
    static Action* shadow_protection(PlayerbotAI* botAI) { return new CastShadowProtectionAction(botAI); }
    /// Makes the action "power infusion".
    static Action* power_infusion(PlayerbotAI* botAI) { return new CastPowerInfusionAction(botAI); }
    /// Makes the action "inner focus".
    static Action* inner_focus(PlayerbotAI* botAI) { return new CastInnerFocusAction(botAI); }
    /// Makes the action "dispersion".
    static Action* dispersion(PlayerbotAI* botAI) { return new CastDispersionAction(botAI); }
    /// Makes the action "vampiric embrace".
    static Action* vampiric_embrace(PlayerbotAI* botAI) { return new CastVampiricEmbraceAction(botAI); }
    /// Makes the action "vampiric touch".
    static Action* vampiric_touch(PlayerbotAI* botAI) { return new CastVampiricTouchAction(botAI); }
    /// Makes the action "vampiric touch on attacker".
    static Action* vampiric_touch_on_attacker(PlayerbotAI* botAI)
    {
        return new CastVampiricTouchOnAttackerAction(botAI);
    }
    /// Makes the action "psychic scream".
    static Action* psychic_scream(PlayerbotAI* botAI) { return new CastPsychicScreamAction(botAI); }
    /// Makes the action "circle of healing on party".
    static Action* circle_of_healing(PlayerbotAI* botAI) { return new CastCircleOfHealingAction(botAI); }
    /// Makes the action "resurrection".
    static Action* resurrection(PlayerbotAI* botAI) { return new CastResurrectionAction(botAI); }
    /// Makes the action "shadow word: pain".
    static Action* shadow_word_pain(PlayerbotAI* botAI) { return new CastShadowWordPainAction(botAI); }
    /// Makes the action "shadow word: pain on attacker".
    static Action* shadow_word_pain_on_attacker(PlayerbotAI* botAI)
    {
        return new CastShadowWordPainOnAttackerAction(botAI);
    }
    /// Makes the action "devouring plague".
    static Action* devouring_plague(PlayerbotAI* botAI) { return new CastDevouringPlagueAction(botAI); }
    /// Makes the action "mind flay".
    static Action* mind_flay(PlayerbotAI* botAI) { return new CastMindFlayAction(botAI); }
    /// Makes the action "holy fire".
    static Action* holy_fire(PlayerbotAI* botAI) { return new CastHolyFireAction(botAI); }
    /// Makes the action "smite".
    static Action* smite(PlayerbotAI* botAI) { return new CastSmiteAction(botAI); }
    /// Makes the action "mind blast".
    static Action* mind_blast(PlayerbotAI* botAI) { return new CastMindBlastAction(botAI); }
    /// Makes the action "shadowform".
    static Action* shadowform(PlayerbotAI* botAI) { return new CastShadowformAction(botAI); }
    /// Makes the action "remove shadowform".
    static Action* remove_shadowform(PlayerbotAI* botAI) { return new CastRemoveShadowformAction(botAI); }
    /// Makes the action "holy nova".
    static Action* holy_nova(PlayerbotAI* botAI) { return new CastHolyNovaAction(botAI); }
    /// Makes the action "power word: fortitude on party".
    static Action* power_word_fortitude_on_party(PlayerbotAI* botAI)
    {
        return new CastPowerWordFortitudeOnPartyAction(botAI);
    }
    /// Makes the action "divine spirit on party".
    static Action* divine_spirit_on_party(PlayerbotAI* botAI) { return new CastDivineSpiritOnPartyAction(botAI); }
    /// Makes the action "power word: shield".
    static Action* power_word_shield(PlayerbotAI* botAI) { return new CastPowerWordShieldAction(botAI); }
    /// Makes the action "power word: shield on party".
    static Action* power_word_shield_on_party(PlayerbotAI* botAI)
    {
        return new CastPowerWordShieldOnPartyAction(botAI);
    }
    /// Makes the action "power word: shield on not full".
    static Action* power_word_shield_on_not_full(PlayerbotAI* botAI)
    {
        return new CastPowerWordShieldOnNotFullAction(botAI);
    }
    /// Makes the action "renew".
    static Action* renew(PlayerbotAI* botAI) { return new CastRenewAction(botAI); }
    /// Makes the action "renew on party".
    static Action* renew_on_party(PlayerbotAI* botAI) { return new CastRenewOnPartyAction(botAI); }
    /// Makes the action "greater heal".
    static Action* greater_heal(PlayerbotAI* botAI) { return new CastGreaterHealAction(botAI); }
    /// Makes the action "greater heal on party".
    static Action* greater_heal_on_party(PlayerbotAI* botAI) { return new CastGreaterHealOnPartyAction(botAI); }
    /// Makes the action "heal".
    static Action* heal(PlayerbotAI* botAI) { return new CastHealAction(botAI); }
    /// Makes the action "heal on party".
    static Action* heal_on_party(PlayerbotAI* botAI) { return new CastHealOnPartyAction(botAI); }
    /// Makes the action "lesser heal".
    static Action* lesser_heal(PlayerbotAI* botAI) { return new CastLesserHealAction(botAI); }
    /// Makes the action "lesser heal on party".
    static Action* lesser_heal_on_party(PlayerbotAI* botAI) { return new CastLesserHealOnPartyAction(botAI); }
    /// Makes the action "flash heal".
    static Action* flash_heal(PlayerbotAI* botAI) { return new CastFlashHealAction(botAI); }
    /// Makes the action "flash heal on party".
    static Action* flash_heal_on_party(PlayerbotAI* botAI) { return new CastFlashHealOnPartyAction(botAI); }
    /// Makes the action "dispel magic".
    static Action* dispel_magic(PlayerbotAI* botAI) { return new CastDispelMagicAction(botAI); }
    /// Makes the action "dispel magic on party".
    static Action* dispel_magic_on_party(PlayerbotAI* botAI) { return new CastDispelMagicOnPartyAction(botAI); }
    /// Makes the action "cure disease".
    static Action* cure_disease(PlayerbotAI* botAI) { return new CastCureDiseaseAction(botAI); }
    /// Makes the action "cure disease on party".
    static Action* cure_disease_on_party(PlayerbotAI* botAI) { return new CastCureDiseaseOnPartyAction(botAI); }
    /// Makes the action "abolish disease".
    static Action* abolish_disease(PlayerbotAI* botAI) { return new CastAbolishDiseaseAction(botAI); }
    /// Makes the action "abolish disease on party".
    static Action* abolish_disease_on_party(PlayerbotAI* botAI) { return new CastAbolishDiseaseOnPartyAction(botAI); }
    /// Makes the action "fade".
    static Action* fade(PlayerbotAI* botAI) { return new CastFadeAction(botAI); }
    /// Makes the action "inner fire".
    static Action* inner_fire(PlayerbotAI* botAI) { return new CastInnerFireAction(botAI); }
    /// Makes the action "shackle undead".
    static Action* shackle_undead(PlayerbotAI* botAI) { return new CastShackleUndeadAction(botAI); }
    /// Makes the action "starshards".
    static Action* starshards(PlayerbotAI* botAI) { return new CastStarshardsAction(botAI); }
    /// Makes the action "fear ward".
    static Action* fear_ward(PlayerbotAI* botAI) { return new CastFearWardAction(botAI); }
    /// Makes the action "fear ward on main tank".
    static Action* fear_ward_on_main_tank(PlayerbotAI* botAI) { return new CastFearWardOnMainTankAction(botAI); }
    /// Makes the action "desperate prayer".
    static Action* desperate_prayer(PlayerbotAI* botAI) { return new CastDesperatePrayerAction(botAI); }
    /// Makes the action "lightwell".
    static Action* lightwell(PlayerbotAI* botAI) { return new CastLightwellAction(botAI); }
    /// Makes the action "prayer of healing on party".
    static Action* prayer_of_healing(PlayerbotAI* botAI) { return new CastPrayerOfHealingAction(botAI); }
    /// Makes the action "mana burn".
    static Action* mana_burn(PlayerbotAI* botAI) { return new CastManaBurnAction(botAI); }
    /// Makes the action "silence on enemy healer".
    static Action* silence_on_enemy_healer(PlayerbotAI* botAI) { return new CastSilenceOnEnemyHealerAction(botAI); }
    /// Makes the action "silence".
    static Action* silence(PlayerbotAI* botAI) { return new CastSilenceAction(botAI); }
    /// Makes the action "psychic horror on snare target".
    static Action* psychic_horror_on_snare_target(PlayerbotAI* botAI) { return new CastPsychicHorrorAction(botAI); }
    /// Makes the action "binding heal".
    static Action* binding_heal(PlayerbotAI* botAI) { return new CastBindingHealAction(botAI); }
    /// Makes the action "prayer of mending on party".
    static Action* prayer_of_mending(PlayerbotAI* botAI) { return new CastPrayerOfMendingAction(botAI); }
    /// Makes the action "pain suppression on party".
    static Action* pain_suppression_on_party(PlayerbotAI* botAI) { return new CastPainSuppressionOnPartyAction(botAI); }
    /// Makes the action "pain suppression".
    static Action* pain_suppression(PlayerbotAI* botAI) { return new CastPainSuppressionAction(botAI); }
    /// Makes the action "mass dispel".
    static Action* mass_dispel(PlayerbotAI* botAI) { return new CastMassDispelAction(botAI); }
    /// Makes the action "shadowfiend".
    static Action* shadowfiend(PlayerbotAI* botAI) { return new CastShadowfiendAction(botAI); }
    /// Makes the action "shadow word: death".
    static Action* shadow_word_death(PlayerbotAI* botAI) { return new CastShadowWordDeathAction(botAI); }
    /// Makes the action "penance on party".
    static Action* penance_on_party(PlayerbotAI* botAI) { return new CastPenanceOnPartyAction(botAI); }
    /// Makes the action "hymn of hope".
    static Action* hymn_of_hope(PlayerbotAI* botAI) { return new CastHymnOfHopeAction(botAI); }
    /// Makes the action "divine hymn".
    static Action* divine_hymn(PlayerbotAI* botAI) { return new CastDivineHymnAction(botAI); }
    /// Makes the action "mind sear".
    static Action* mind_sear(PlayerbotAI* botAI) { return new CastMindSearAction(botAI); }
    /// Makes the action "guardian spirit on party".
    static Action* guardian_spirit_on_party(PlayerbotAI* botAI) { return new CastGuardianSpiritOnPartyAction(botAI); }
};

SharedNamedObjectContextList<Strategy> PriestAiObjectContext::sharedStrategyContexts;
SharedNamedObjectContextList<Action> PriestAiObjectContext::sharedActionContexts;
SharedNamedObjectContextList<Trigger> PriestAiObjectContext::sharedTriggerContexts;
SharedNamedObjectContextList<UntypedValue> PriestAiObjectContext::sharedValueContexts;

PriestAiObjectContext::PriestAiObjectContext(PlayerbotAI* botAI)
    : AiObjectContext(botAI, sharedStrategyContexts, sharedActionContexts, sharedTriggerContexts, sharedValueContexts)
{
}

void PriestAiObjectContext::BuildSharedContexts()
{
    BuildSharedStrategyContexts(sharedStrategyContexts);
    BuildSharedActionContexts(sharedActionContexts);
    BuildSharedTriggerContexts(sharedTriggerContexts);
    BuildSharedValueContexts(sharedValueContexts);
}

void PriestAiObjectContext::BuildSharedStrategyContexts(SharedNamedObjectContextList<Strategy>& strategyContexts)
{
    AiObjectContext::BuildSharedStrategyContexts(strategyContexts);
    strategyContexts.Add(new PriestStrategyFactoryInternal());
    strategyContexts.Add(new PriestCombatStrategyFactoryInternal());
}

void PriestAiObjectContext::BuildSharedActionContexts(SharedNamedObjectContextList<Action>& actionContexts)
{
    AiObjectContext::BuildSharedActionContexts(actionContexts);
    actionContexts.Add(new PriestAiObjectContextInternal());
}

void PriestAiObjectContext::BuildSharedTriggerContexts(SharedNamedObjectContextList<Trigger>& triggerContexts)
{
    AiObjectContext::BuildSharedTriggerContexts(triggerContexts);
    triggerContexts.Add(new PriestTriggerFactoryInternal());
}

void PriestAiObjectContext::BuildSharedValueContexts(SharedNamedObjectContextList<UntypedValue>& valueContexts)
{
    AiObjectContext::BuildSharedValueContexts(valueContexts);
}
