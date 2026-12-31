/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PRIESTACTIONS_H
#define PLAYERBOTS_PRIESTACTIONS_H

#include "GenericSpellActions.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "RangeTriggers.h"
#include "SpellTargetsValue.h"

class PlayerbotAI;

// disc

/// The bot puts Power Word: Fortitude on a member that does not have it, or the version for the whole group.
class CastPowerWordFortitudeOnPartyAction : public GroupBuffOnPartyAction
{
public:
    /// For the spell "power word: fortitude".
    CastPowerWordFortitudeOnPartyAction(PlayerbotAI* botAI) : GroupBuffOnPartyAction(botAI, "power word: fortitude") {}
};
BUFF_ACTION(CastPowerWordShieldAction, "power word: shield");

BUFF_ACTION(CastInnerFireAction, "inner fire");
CURE_ACTION(CastDispelMagicAction, "dispel magic");
CURE_PARTY_ACTION(CastDispelMagicOnPartyAction, "dispel magic", DISPEL_MAGIC);
CC_ACTION(CastShackleUndeadAction, "shackle undead");
SPELL_ACTION_U(CastManaBurnAction, "mana burn",
               AI_VALUE2(uint8, "mana", "self target") < 50 && AI_VALUE2(uint8, "mana", "current target") >= 20);

/// The bot puts Divine Spirit on a member that does not have it, or the version for the whole group.
class CastDivineSpiritOnPartyAction : public GroupBuffOnPartyAction
{
public:
    /// For the spell "divine spirit".
    CastDivineSpiritOnPartyAction(PlayerbotAI* botAI) : GroupBuffOnPartyAction(botAI, "divine spirit") {}
};
/// disc 2.4.3
/// Around a member of the group: harmful magic on at least three of them.
class CastMassDispelAction : public CastSpellAction
{
public:
    /// For the spell "mass dispel".
    CastMassDispelAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "mass dispel") {}

    /// The member in the middle.
    Unit* GetTarget() override { return FindTarget(botAI); }
    /// It makes no threat.
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
    /// Casts it on their place.
    bool Execute(Event event) override;

    /// A member with enough others around it who need it, or nullptr. Not when it would bring more enemies.
    static Unit* FindTarget(PlayerbotAI* botAI);
};

// disc talents
BUFF_ACTION_U(CastPowerInfusionAction, "power infusion",
              CastBuffSpellAction::isUseful() && !SpellTargetsValue::HasOrder(botAI, "boost target"));
BUFF_ACTION(CastInnerFocusAction, "inner focus");
// disc 2.4.3 talents
BUFF_ACTION(CastPainSuppressionAction, "pain suppression");
/// Pain Suppression on a member or a tank in danger.
class CastPainSuppressionOnPartyAction : public CastProtectSpellAction, public PartyMemberActionNameSupport
{
public:
    /// For the spell "pain suppression".
    CastPainSuppressionOnPartyAction(PlayerbotAI* botAI)
        : CastProtectSpellAction(botAI, "pain suppression"), PartyMemberActionNameSupport("pain suppression")
    {
    }

    /// The name of the spell and " on party".
    std::string const getName() override { return PartyMemberActionNameSupport::getName(); }
    /// Its target is the value "party member or tank to protect".
    std::string const GetTargetName() override { return "party member or tank to protect"; }
};

// holy
HEAL_ACTION(CastLesserHealAction, "lesser heal");
HEAL_ACTION(CastHealAction, "heal");
HEAL_ACTION(CastGreaterHealAction, "greater heal");
HEAL_ACTION(CastFlashHealAction, "flash heal");
HEAL_ACTION(CastRenewAction, "renew");
HEAL_PARTY_ACTION(CastLesserHealOnPartyAction, "lesser heal", 50.0f, HealingManaEfficiency::MEDIUM);
HEAL_PARTY_ACTION(CastHealOnPartyAction, "heal", 50.0f, HealingManaEfficiency::MEDIUM);
HEAL_PARTY_ACTION(CastGreaterHealOnPartyAction, "greater heal", 50.0f, HealingManaEfficiency::MEDIUM);
HEAL_PARTY_ACTION(CastFlashHealOnPartyAction, "flash heal", 15.0f, HealingManaEfficiency::LOW);
HEAL_PARTY_ACTION(CastRenewOnPartyAction, "renew", 15.0f, HealingManaEfficiency::VERY_HIGH);
/// Prayer of Mending on the member that needs it most.
class CastPrayerOfMendingAction : public HealPartyMemberAction
{
public:
    /// For the spell "prayer of mending".
    CastPrayerOfMendingAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "prayer of mending", 10.0f, HealingManaEfficiency::HIGH, false)
    {
    }
};

HEAL_PARTY_ACTION(CastBindingHealAction, "binding heal", 15.0f, HealingManaEfficiency::MEDIUM);
HEAL_PARTY_ACTION(CastPrayerOfHealingAction, "prayer of healing", 15.0f, HealingManaEfficiency::MEDIUM);
/// Circle of Healing on several hurt members.
class CastCircleOfHealingAction : public HealPartyMemberAction
{
public:
    /// For the spell "circle of healing".
    CastCircleOfHealingAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "circle of healing", 15.0f, HealingManaEfficiency::HIGH)
    {
    }
};
/// Sets a Lightwell between the enemy and the bot, so that everybody can reach it (UseLightwellAction).
class CastLightwellAction : public CastSpellAction
{
public:
    /// For the spell "lightwell".
    CastLightwellAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "lightwell") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Looks for a place, and sets it there.
    bool Execute(Event event) override;
};

SPELL_ACTION(CastSmiteAction, "smite");

/// It hurts the enemies around the bot and heals its group, and it makes no threat.
class CastHolyNovaAction : public CastSpellAction
{
public:
    /// For the spell "holy nova".
    CastHolyNovaAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "holy nova") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes with three enemies around it.
    bool isUseful() override;
};

RESS_ACTION(CastResurrectionAction, "resurrection");

CURE_ACTION(CastCureDiseaseAction, "cure disease");
CURE_PARTY_ACTION(CastCureDiseaseOnPartyAction, "cure disease", DISPEL_DISEASE);
CURE_ACTION(CastAbolishDiseaseAction, "abolish disease");
CURE_PARTY_ACTION(CastAbolishDiseaseOnPartyAction, "abolish disease", DISPEL_DISEASE);

/// The bot puts Holy Fire on its enemy.
class CastHolyFireAction : public CastDebuffSpellAction
{
public:
    /// For the spell "holy fire".
    CastHolyFireAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "holy fire", true, 0.0f) {}
};

// shadow 2.4.3
// BUFF_ACTION(CastShadowfiendAction, "shadowfiend");
// It hurts the priest as much as the enemy.
SPELL_ACTION_U(CastShadowWordDeathAction, "shadow word: death",
               CastSpellAction::isUseful() && bot->GetHealthPct() > sPlayerbotAIConfig.LowHealth);

// shadow
DEBUFF_CHECKISOWNER_ACTION(CastShadowWordPainAction, "shadow word: pain");
DEBUFF_ENEMY_ACTION(CastShadowWordPainOnAttackerAction, "shadow word: pain");
SPELL_ACTION(CastMindBlastAction, "mind blast");
SPELL_ACTION_U(CastPsychicScreamAction, "psychic scream", IsEnemyWithin(botAI, 8.0f));
/// Fade lowers the threat. Only in a group, and not against players.
class CastFadeAction : public CastBuffSpellAction
{
public:
    /// For the spell "fade".
    CastFadeAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "fade") {}
    /// Yes in a group, when the enemy is no player.
    bool isUseful() override;
};
/// The bot casts Shadow Protection on itself, or the version for the whole group.
class CastShadowProtectionAction : public GroupBuffSpellAction
{
public:
    /// For the spell "shadow protection".
    CastShadowProtectionAction(PlayerbotAI* botAI) : GroupBuffSpellAction(botAI, "shadow protection") {}
};

/// The bot puts Shadow Protection on a member that does not have it, or the version for the whole group.
class CastShadowProtectionOnPartyAction : public GroupBuffOnPartyAction
{
public:
    /// For the spell "shadow protection".
    CastShadowProtectionOnPartyAction(PlayerbotAI* botAI) : GroupBuffOnPartyAction(botAI, "shadow protection") {}
};

// shadow talents
SPELL_ACTION(CastMindFlayAction, "mind flay");
BUFF_ACTION(CastVampiricEmbraceAction, "vampiric embrace");
BUFF_ACTION(CastShadowformAction, "shadowform");
SPELL_ACTION(CastSilenceAction, "silence");
ENEMY_HEALER_ACTION(CastSilenceOnEnemyHealerAction, "silence");
// shadow talents 2.4.3
DEBUFF_CHECKISOWNER_ACTION(CastVampiricTouchAction, "vampiric touch");
DEBUFF_ENEMY_ACTION(CastVampiricTouchOnAttackerAction, "vampiric touch");
// racials
DEBUFF_CHECKISOWNER_ACTION(CastDevouringPlagueAction, "devouring plague");
BUFF_ACTION_U(CastFearWardAction, "fear ward",
              CastBuffSpellAction::isUseful() && !SpellTargetsValue::HasOrder(botAI, "buff target"));
HEAL_ACTION(CastDesperatePrayerAction, "desperate prayer");
SPELL_ACTION_U(CastStarshardsAction, "starshards",
               (AI_VALUE2(uint8, "mana", "self target") > 50 && AI_VALUE(Unit*, "current target") &&
                AI_VALUE2(float, "distance", "current target") > 15.0f));
SNARE_ACTION(CastPsychicHorrorAction, "psychic horror");

/// The priest leaves the shadow form, to heal.
class CastRemoveShadowformAction : public Action
{
public:
    /// The action "remove shadowform" of a bot.
    CastRemoveShadowformAction(PlayerbotAI* botAI) : Action(botAI, "remove shadowform") {}

    /// Ends it.
    bool Execute(Event event) override;
    /// Yes in this form.
    bool isUseful() override;
};

/// The bot casts Dispersion on itself.
class CastDispersionAction : public CastSpellAction
{
public:
    /// For the spell "dispersion".
    CastDispersionAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "dispersion") {}

    /// Its target is the value "self target".
    virtual std::string const GetTargetName() { return "self target"; }
};

/// The bot heals the member that needs it most with Penance.
class CastPenanceOnPartyAction : public HealPartyMemberAction
{
public:
    /// For the spell "penance".
    CastPenanceOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "penance", 25.0f, HealingManaEfficiency::HIGH)
    {
    }
};

/// The bot casts Hymn of Hope on itself.
class CastHymnOfHopeAction : public CastSpellAction
{
public:
    /// For the spell "hymn of hope".
    CastHymnOfHopeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "hymn of hope") {}

    /// Its target is the value "self target".
    virtual std::string const GetTargetName() { return "self target"; }
};

/// The bot casts Divine Hymn on itself.
class CastDivineHymnAction : public CastSpellAction
{
public:
    /// For the spell "divine hymn".
    CastDivineHymnAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "divine hymn") {}

    /// Its target is the value "self target".
    virtual std::string const GetTargetName() { return "self target"; }
};

/// The bot casts Shadowfiend on its enemy.
class CastShadowfiendAction : public CastSpellAction
{
public:
    /// For the spell "shadowfiend".
    CastShadowfiendAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "shadowfiend") {}

    /// Its target is the value "current target".
    virtual std::string const GetTargetName() { return "current target"; }
};

/// Power Word: Shield on the member who needs it most.
class CastPowerWordShieldOnPartyAction : public HealPartyMemberAction
{
public:
    /// For the spell "power word: shield".
    CastPowerWordShieldOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "power word: shield", 15.0f, HealingManaEfficiency::VERY_HIGH)
    {
    }

    /// Its target is the value "party member to shield".
    std::string const GetTargetName() override { return "party member to shield"; }
};

/// Power Word: Shield on the member with the least health.
class CastPowerWordShieldOnNotFullAction : public HealPartyMemberAction
{
public:
    /// For the spell "power word: shield".
    CastPowerWordShieldOnNotFullAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "power word: shield", 5.0f, HealingManaEfficiency::HIGH)
    {
    }

    /// Yes when there is such a member.
    bool isUseful() override;
    /// nullptr when nobody can get one.
    Unit* GetTarget() override;
};

/// Fear Ward on the main tank, when the player chose nobody.
class CastFearWardOnMainTankAction : public BuffOnMainTankAction
{
public:
    /// For the spell "fear ward".
    CastFearWardOnMainTankAction(PlayerbotAI* botAI) : BuffOnMainTankAction(botAI, "fear ward") {}

    /// Not when the player chose somebody.
    bool isUseful() override
    {
        return BuffOnMainTankAction::isUseful() && !SpellTargetsValue::HasOrder(botAI, "buff target");
    }
};

/// Mind Sear on several enemies.
class CastMindSearAction : public CastSpellAction
{
public:
    /// For the spell "mind sear".
    CastMindSearAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "mind sear") {}

    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// The bot heals the member that needs it most with Guardian Spirit.
class CastGuardianSpiritOnPartyAction : public HealPartyMemberAction
{
public:
    /// For the spell "guardian spirit".
    CastGuardianSpiritOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "guardian spirit", 40.0f, HealingManaEfficiency::MEDIUM)
    {
    }
};

#endif
