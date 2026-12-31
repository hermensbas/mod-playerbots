/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PALADINACTIONS_H
#define PLAYERBOTS_PALADINACTIONS_H

#include "AiObject.h"
#include "GenericSpellActions.h"

// seals
BUFF_ACTION(CastSealOfRighteousnessAction, "seal of righteousness");
// It does less damage and gives no mana, so only with the glyph that makes the heals of the bot stronger.
inline constexpr uint32 SPELL_GLYPH_OF_SEAL_OF_LIGHT = 54943;
BUFF_ACTION_U(CastSealOfLightAction, "seal of light",
              bot->HasAura(SPELL_GLYPH_OF_SEAL_OF_LIGHT) && CastBuffSpellAction::isUseful());
BUFF_ACTION(CastSealOfWisdomAction, "seal of wisdom");
BUFF_ACTION(CastSealOfCommandAction, "seal of command");
BUFF_ACTION(CastSealOfVengeanceAction, "seal of vengeance");
BUFF_ACTION(CastSealOfCorruptionAction, "seal of corruption");

// judgements
SPELL_ACTION(CastJudgementOfLightAction, "judgement of light");
SPELL_ACTION(CastJudgementOfWisdomAction, "judgement of wisdom");

// auras
BUFF_ACTION(CastDevotionAuraAction, "devotion aura");
BUFF_ACTION(CastRetributionAuraAction, "retribution aura");
BUFF_ACTION(CastConcentrationAuraAction, "concentration aura");
BUFF_ACTION(CastShadowResistanceAuraAction, "shadow resistance aura");
BUFF_ACTION(CastFrostResistanceAuraAction, "frost resistance aura");
BUFF_ACTION(CastFireResistanceAuraAction, "fire resistance aura");
BUFF_ACTION(CastCrusaderAuraAction, "crusader aura");
BUFF_ACTION(CastSanctityAuraAction, "sanctity aura");

/// From cmangos: when another paladin gives the aura of this bot already, it takes the next one that nobody gives.
class CastFreeAuraAction : public Action
{
public:
    CastFreeAuraAction(PlayerbotAI* botAI) : Action(botAI, "free aura") {}

    bool Execute(Event event) override;
    // Whether another paladin of the group nearby has cast this one.
    static bool IsGivenByOther(Player* bot, std::string const& name);
    // The aura, or nothing when this bot has its own one or all are there.
    static std::string FindAura(PlayerbotAI* botAI);
};

SPELL_ACTION(CastHolyShockAction, "holy shock");

// consecration
MELEE_ACTION(CastConsecrationAction, "consecration");

// repentance
SNARE_ACTION(CastRepentanceSnareAction, "repentance");
DEBUFF_ACTION(CastRepentanceAction, "repentance");
ENEMY_HEALER_ACTION(CastRepentanceOnHealerAction, "repentance");

// hamme of wrath
SPELL_ACTION(CastHammerOfWrathAction, "hammer of wrath");

// buffs
BUFF_ACTION(CastDivineFavorAction, "divine favor");
BUFF_ACTION(CastAuraMasteryAction, "aura mastery");

// blessings

// fury
BUFF_ACTION(CastRighteousFuryAction, "righteous fury");

/// The bot uses Divine Storm on the enemies around it.
class CastDivineStormAction : public CastMeleeSpellAction
{
public:
    CastDivineStormAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "divine storm") {}
};

/// The bot uses Crusader Strike against an enemy near it.
class CastCrusaderStrikeAction : public CastMeleeSpellAction
{
public:
    CastCrusaderStrikeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "crusader strike") {}
};

/// The base for seals. Only in a fight.
class CastSealSpellAction : public CastBuffSpellAction
{
public:
    CastSealSpellAction(PlayerbotAI* botAI, std::string const name) : CastBuffSpellAction(botAI, name) {}

    bool isUseful() override;
};

/// The bot heals itself with Holy Light.
class CastHolyLightAction : public CastHealingSpellAction
{
public:
    CastHolyLightAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "holy light") {}
};

/// The bot heals the member that needs it most with Holy Shock.
class CastHolyShockOnPartyAction : public HealPartyMemberAction
{
public:
    CastHolyShockOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "holy shock", 25.0f, HealingManaEfficiency::LOW)
    {
    }
};

/// The bot heals the member that needs it most with Holy Light.
class CastHolyLightOnPartyAction : public HealPartyMemberAction
{
public:
    CastHolyLightOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "holy light", 50.0f, HealingManaEfficiency::MEDIUM)
    {
    }
};

/// The bot heals itself with Flash of Light.
class CastFlashOfLightAction : public CastHealingSpellAction
{
public:
    CastFlashOfLightAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "flash of light") {}
};

/// The bot heals the member that needs it most with Flash of Light.
class CastFlashOfLightOnPartyAction : public HealPartyMemberAction
{
public:
    CastFlashOfLightOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "flash of light", 15.0f, HealingManaEfficiency::HIGH)
    {
    }
};

/// The bot heals itself with Lay on Hands.
class CastLayOnHandsAction : public CastHealingSpellAction
{
public:
    CastLayOnHandsAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "lay on hands") {}
};

/// The bot heals the member that needs it most with Lay on Hands.
class CastLayOnHandsOnPartyAction : public HealPartyMemberAction
{
public:
    CastLayOnHandsOnPartyAction(PlayerbotAI* botAI) : HealPartyMemberAction(botAI, "lay on hands") {}
};

/// The bot casts Divine Protection on itself.
class CastDivineProtectionAction : public CastBuffSpellAction
{
public:
    CastDivineProtectionAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "divine protection") {}
};

/// Divine Shield. Not with a flag, and not for the tank of a group.
class CastDivineShieldAction : public CastBuffSpellAction
{
public:
    CastDivineShieldAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "divine shield") {}

    bool isUseful() override;
};

/// Holy Wrath, only against undead and demons.
class CastHolyWrathAction : public CastMeleeSpellAction
{
public:
    CastHolyWrathAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "holy wrath") {}

    // It hits only undead and demons.
    bool isUseful() override;
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// Takes 30% of the damage of the tank for 12 seconds.
class CastHandOfSacrificeAction : public CastSpellAction
{
public:
    CastHandOfSacrificeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "hand of sacrifice") {}

    std::string const GetTargetName() override { return "party member to heal"; }
};

/// The bot uses Hammer of Justice against an enemy near it.
class CastHammerOfJusticeAction : public CastMeleeSpellAction
{
public:
    CastHammerOfJusticeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "hammer of justice") {}
};

/// The bot uses Hammer of the Righteous against an enemy near it.
class CastHammerOfTheRighteousAction : public CastMeleeSpellAction
{
public:
    CastHammerOfTheRighteousAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "hammer of the righteous") {}
};

/// Purify takes a poison away from the bot itself.
class CastPurifyPoisonAction : public CastCureSpellAction
{
public:
    CastPurifyPoisonAction(PlayerbotAI* botAI) : CastCureSpellAction(botAI, "purify") {}
};

/// Purify takes a disease away from the bot itself.
class CastPurifyDiseaseAction : public CastCureSpellAction
{
public:
    CastPurifyDiseaseAction(PlayerbotAI* botAI) : CastCureSpellAction(botAI, "purify") {}
};

/// Purify takes a poison away from a member.
class CastPurifyPoisonOnPartyAction : public CurePartyMemberAction
{
public:
    CastPurifyPoisonOnPartyAction(PlayerbotAI* botAI) : CurePartyMemberAction(botAI, "purify", DISPEL_POISON) {}

    std::string const getName() override { return "purify poison on party"; }
};

/// Purify takes a disease away from a member.
class CastPurifyDiseaseOnPartyAction : public CurePartyMemberAction
{
public:
    CastPurifyDiseaseOnPartyAction(PlayerbotAI* botAI) : CurePartyMemberAction(botAI, "purify", DISPEL_DISEASE) {}

    std::string const getName() override { return "purify disease on party"; }
};

/// The bot casts Hand of Reckoning on its enemy.
class CastHandOfReckoningAction : public CastSpellAction
{
public:
    CastHandOfReckoningAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "hand of reckoning") {}
};

/// Righteous Defense takes enemies over from a member.
class CastRighteousDefenseAction : public CastSpellAction
{
public:
    CastRighteousDefenseAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "righteous defense") {}
    virtual Unit* GetTarget() override;
};

/// Cleanse takes a poison away from the bot itself.
class CastCleansePoisonAction : public CastCureSpellAction
{
public:
    CastCleansePoisonAction(PlayerbotAI* botAI) : CastCureSpellAction(botAI, "cleanse") {}
};

/// Cleanse takes a disease away from the bot itself.
class CastCleanseDiseaseAction : public CastCureSpellAction
{
public:
    CastCleanseDiseaseAction(PlayerbotAI* botAI) : CastCureSpellAction(botAI, "cleanse") {}
};

/// Cleanse takes bad magic away from the bot itself.
class CastCleanseMagicAction : public CastCureSpellAction
{
public:
    CastCleanseMagicAction(PlayerbotAI* botAI) : CastCureSpellAction(botAI, "cleanse") {}
};

/// Cleanse takes a poison away from a member.
class CastCleansePoisonOnPartyAction : public CurePartyMemberAction
{
public:
    CastCleansePoisonOnPartyAction(PlayerbotAI* botAI) : CurePartyMemberAction(botAI, "cleanse", DISPEL_POISON) {}

    std::string const getName() override { return "cleanse poison on party"; }
};

/// Cleanse takes a disease away from a member.
class CastCleanseDiseaseOnPartyAction : public CurePartyMemberAction
{
public:
    CastCleanseDiseaseOnPartyAction(PlayerbotAI* botAI) : CurePartyMemberAction(botAI, "cleanse", DISPEL_DISEASE) {}

    std::string const getName() override { return "cleanse disease on party"; }
};

/// Cleanse takes bad magic away from a member.
class CastCleanseMagicOnPartyAction : public CurePartyMemberAction
{
public:
    CastCleanseMagicOnPartyAction(PlayerbotAI* botAI) : CurePartyMemberAction(botAI, "cleanse", DISPEL_MAGIC) {}

    std::string const getName() override { return "cleanse magic on party"; }
};

BEGIN_SPELL_ACTION(CastAvengersShieldAction, "avenger's shield")
END_SPELL_ACTION()

BEGIN_SPELL_ACTION(CastExorcismAction, "exorcism")
END_SPELL_ACTION()

/// The bot raises its Holy Shield.
class CastHolyShieldAction : public CastBuffSpellAction
{
public:
    CastHolyShieldAction(PlayerbotAI* botAI);
};

/// Redemption brings a dead member back to life.
class CastRedemptionAction : public ResurrectPartyMemberAction
{
public:
    CastRedemptionAction(PlayerbotAI* botAI) : ResurrectPartyMemberAction(botAI, "redemption") {}
};

/// The bot uses Hammer of Justice on a healer of the enemy.
class CastHammerOfJusticeOnEnemyHealerAction : public CastSpellOnEnemyHealerAction
{
public:
    CastHammerOfJusticeOnEnemyHealerAction(PlayerbotAI* botAI)
        : CastSpellOnEnemyHealerAction(botAI, "hammer of justice")
    {
    }
};

/// The bot slows an enemy down with Hammer of Justice.
class CastHammerOfJusticeSnareAction : public CastSnareSpellAction
{
public:
    CastHammerOfJusticeSnareAction(PlayerbotAI* botAI) : CastSnareSpellAction(botAI, "hammer of justice") {}
};

/// The bot casts Sense Undead on itself.
class CastSenseUndeadAction : public CastBuffSpellAction
{
public:
    CastSenseUndeadAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "sense undead") {}
};

/// Turn Evil scares an undead or a demon away.
class CastTurnEvilAction : public CastBuffSpellAction
{
public:
    CastTurnEvilAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "turn evil") {}

    Value<Unit*>* GetTargetValue() override;
};

/// Hand of Freedom sets a member free whom something holds.
class CastHandOfFreedomOnPartyAction : public CastBuffSpellAction, public PartyMemberActionNameSupport
{
public:
    CastHandOfFreedomOnPartyAction(PlayerbotAI* botAI)
        : CastBuffSpellAction(botAI, "hand of freedom"), PartyMemberActionNameSupport("hand of freedom")
    {
    }

    Unit* GetTarget() override;
    Value<Unit*>* GetTargetValue() override;
    std::string const GetTargetName() override { return "party member snared target"; }
    std::string const getName() override { return PartyMemberActionNameSupport::getName(); }
    bool isUseful() override;
};

/// For the member who is about to take the enemy from the tank. It takes a fifth of the threat in 10 seconds.
class CastHandOfSalvationOnPartyAction : public CastSpellAction, public PartyMemberActionNameSupport
{
public:
    CastHandOfSalvationOnPartyAction(PlayerbotAI* botAI)
        : CastSpellAction(botAI, "hand of salvation"), PartyMemberActionNameSupport("hand of salvation")
    {
    }

    Unit* GetTarget() override { return FindTarget(botAI); }
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
    std::string const getName() override { return PartyMemberActionNameSupport::getName(); }
    bool Execute(Event event) override;

    static Unit* FindTarget(PlayerbotAI* botAI);
};

/// The bot protects a member with Hand of Protection.
class CastHandOfProtectionOnPartyAction : public CastProtectSpellAction, public PartyMemberActionNameSupport
{
public:
    CastHandOfProtectionOnPartyAction(PlayerbotAI* botAI)
        : CastProtectSpellAction(botAI, "hand of protection"), PartyMemberActionNameSupport("hand of protection")
    {
    }

    std::string const getName() override { return PartyMemberActionNameSupport::getName(); }
};

/// The bot casts Divine Plea on itself.
class CastDivinePleaAction : public CastBuffSpellAction
{
public:
    CastDivinePleaAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "divine plea") {}
};

/// The bot uses Shield of Righteousness against an enemy near it.
class ShieldOfRighteousnessAction : public CastMeleeSpellAction
{
public:
    ShieldOfRighteousnessAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "shield of righteousness") {}
};

/// The bot puts Beacon of Light on the main tank.
class CastBeaconOfLightOnMainTankAction : public BuffOnMainTankAction
{
public:
    CastBeaconOfLightOnMainTankAction(PlayerbotAI* botAI) : BuffOnMainTankAction(botAI, "beacon of light", true) {}
};

/// The bot puts Sacred Shield on the main tank.
class CastSacredShieldOnMainTankAction : public BuffOnMainTankAction
{
public:
    CastSacredShieldOnMainTankAction(PlayerbotAI* botAI) : BuffOnMainTankAction(botAI, "sacred shield", false) {}
};

/// Avenging Wrath, but not together with Hysteria.
class CastAvengingWrathAction : public CastBuffSpellAction
{
public:
    CastAvengingWrathAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "avenging wrath") {}

    bool isUseful() override;
};

/// The bot casts Divine Illumination on itself.
class CastDivineIlluminationAction : public CastBuffSpellAction
{
public:
    CastDivineIlluminationAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "divine illumination") {}
};

/// Divine Sacrifice, for the shield on the group that comes with it.
class CastDivineSacrificeAction : public CastBuffSpellAction
{
public:
    CastDivineSacrificeAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "divine sacrifice") {}
    bool isUseful() override;
};

/// Ends Divine Sacrifice early: the shield on the group stays.
class CastCancelDivineSacrificeAction : public Action
{
public:
    CastCancelDivineSacrificeAction(PlayerbotAI* botAI) : Action(botAI, "cancel divine sacrifice") {}
    bool Execute(Event event) override;
    bool isUseful() override;
};

#endif
