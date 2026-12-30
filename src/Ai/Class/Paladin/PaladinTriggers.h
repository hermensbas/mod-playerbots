/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PALADINTRIGGERS_H
#define PLAYERBOTS_PALADINTRIGGERS_H

#include "CureTriggers.h"
#include "GenericTriggers.h"
#include "SharedDefines.h"
#include "Unit.h"

class PlayerbotAI;

class HolyShieldTrigger : public BuffTrigger
{
public:
    HolyShieldTrigger(PlayerbotAI* botAI);
};

BUFF_TRIGGER(RighteousFuryTrigger, "righteous fury");

/// The aura of its build. Not while another paladin of the group gives it: "free aura" gave the bot another one.
class OwnAuraTrigger : public BuffTrigger
{
public:
    OwnAuraTrigger(PlayerbotAI* botAI, std::string const& aura) : BuffTrigger(botAI, aura) {}

    bool IsActive() override;
};

class RetributionAuraTrigger : public OwnAuraTrigger
{
public:
    RetributionAuraTrigger(PlayerbotAI* botAI) : OwnAuraTrigger(botAI, "retribution aura") {}
};
BUFF_TRIGGER(SanctityAuraTrigger, "sanctity aura");

class CrusaderAuraTrigger : public BuffTrigger
{
public:
    CrusaderAuraTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "crusader aura") {}

    bool IsActive() override;
};

class SealTrigger : public BuffTrigger
{
public:
    SealTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "seal") {}

    bool IsActive() override;
};

// judgements
DEBUFF_TRIGGER(JudgementTrigger, "judgement");
DEBUFF_TRIGGER(JudgementOfLightTrigger, "judgement of light");
DEBUFF_TRIGGER(JudgementOfWisdomTrigger, "judgement of wisdom");

DEBUFF_TRIGGER(ConsecrationTrigger, "consecration");

// repentance triggers
INTERRUPT_HEALER_TRIGGER(RepentanceOnHealerTrigger, "repentance");
SNARE_TRIGGER(RepentanceSnareTrigger, "repentance");
INTERRUPT_TRIGGER(RepentanceInterruptTrigger, "repentance");

class HammerOfJusticeInterruptSpellTrigger : public InterruptSpellTrigger
{
public:
    HammerOfJusticeInterruptSpellTrigger(PlayerbotAI* botAI)
        : InterruptSpellTrigger(botAI, "hammer of justice") {}
};

class HammerOfJusticeSnareTrigger : public SnareTargetTrigger
{
public:
    HammerOfJusticeSnareTrigger(PlayerbotAI* botAI) : SnareTargetTrigger(botAI, "hammer of justice") {}
};

class ArtOfWarTrigger : public HasAuraTrigger
{
public:
    ArtOfWarTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "the art of war") {}
};

class ShadowResistanceAuraTrigger : public BuffTrigger
{
public:
    ShadowResistanceAuraTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "shadow resistance aura") {}
};

class FrostResistanceAuraTrigger : public BuffTrigger
{
public:
    FrostResistanceAuraTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "frost resistance aura") {}
};

class FireResistanceAuraTrigger : public BuffTrigger
{
public:
    FireResistanceAuraTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "fire resistance aura") {}
};

class DevotionAuraTrigger : public OwnAuraTrigger
{
public:
    DevotionAuraTrigger(PlayerbotAI* botAI) : OwnAuraTrigger(botAI, "devotion aura") {}
};

class ConcentrationAuraTrigger : public OwnAuraTrigger
{
public:
    ConcentrationAuraTrigger(PlayerbotAI* botAI) : OwnAuraTrigger(botAI, "concentration aura") {}
};

class CleanseCureDiseaseTrigger : public NeedCureTrigger
{
public:
    CleanseCureDiseaseTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "cleanse", DISPEL_DISEASE) {}
};

class CleanseCurePartyMemberDiseaseTrigger : public PartyMemberNeedCureTrigger
{
public:
    CleanseCurePartyMemberDiseaseTrigger(PlayerbotAI* botAI)
        : PartyMemberNeedCureTrigger(botAI, "cleanse", DISPEL_DISEASE) {}
};

class CleanseCurePoisonTrigger : public NeedCureTrigger
{
public:
    CleanseCurePoisonTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "cleanse", DISPEL_POISON) {}
};

class CleanseCurePartyMemberPoisonTrigger : public PartyMemberNeedCureTrigger
{
public:
    CleanseCurePartyMemberPoisonTrigger(PlayerbotAI* botAI)
        : PartyMemberNeedCureTrigger(botAI, "cleanse", DISPEL_POISON) {}
};

class CleanseCureMagicTrigger : public NeedCureTrigger
{
public:
    CleanseCureMagicTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "cleanse", DISPEL_MAGIC) {}
};

class CleanseCurePartyMemberMagicTrigger : public PartyMemberNeedCureTrigger
{
public:
    CleanseCurePartyMemberMagicTrigger(PlayerbotAI* botAI)
        : PartyMemberNeedCureTrigger(botAI, "cleanse", DISPEL_MAGIC) {}
};

class HammerOfJusticeEnemyHealerTrigger : public InterruptEnemyHealerTrigger
{
public:
    HammerOfJusticeEnemyHealerTrigger(PlayerbotAI* botAI)
        : InterruptEnemyHealerTrigger(botAI, "hammer of justice") {}
};

class DivineFavorTrigger : public BuffTrigger
{
public:
    DivineFavorTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "divine favor") {}
};

class FreeAuraTrigger : public Trigger
{
public:
    FreeAuraTrigger(PlayerbotAI* botAI) : Trigger(botAI, "free aura", 5) {}

    bool IsActive() override;
};

class DivineShieldLowHealthTrigger : public Trigger
{
public:
    DivineShieldLowHealthTrigger(PlayerbotAI* botAI) : Trigger(botAI, "divine shield low health") {}

    bool IsActive() override;
};

class NotSensingUndeadTrigger : public BuffTrigger
{
public:
    NotSensingUndeadTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "not sensing undead") {}

    bool IsActive() override;
};

class TurnEvilTrigger : public HasCcTargetTrigger
{
public:
    TurnEvilTrigger(PlayerbotAI* botAI) : HasCcTargetTrigger(botAI, "turn evil") {}
};

DEBUFF_TRIGGER(AvengerShieldTrigger, "avenger's shield");

class BeaconOfLightOnMainTankTrigger : public BuffOnMainTankTrigger
{
public:
    BeaconOfLightOnMainTankTrigger(PlayerbotAI* botAI)
        : BuffOnMainTankTrigger(botAI, "beacon of light", true) {}
};

class SacredShieldOnMainTankTrigger : public BuffOnMainTankTrigger
{
public:
    SacredShieldOnMainTankTrigger(PlayerbotAI* botAI)
        : BuffOnMainTankTrigger(botAI, "sacred shield", false) {}
};

class HandOfFreedomOnPartyTrigger : public Trigger
{
public:
    HandOfFreedomOnPartyTrigger(PlayerbotAI* botAI) : Trigger(botAI, "hand of freedom on party", 1) {}

    Unit* GetTarget() override;
    std::string const GetTargetName() override { return "party member snared target"; }
    bool IsActive() override;
};

// It looks at the threat of all members, so not all the time.
class HandOfSalvationOnPartyTrigger : public Trigger
{
public:
    HandOfSalvationOnPartyTrigger(PlayerbotAI* botAI) : Trigger(botAI, "hand of salvation on party", 3) {}

    bool IsActive() override;
};

// The tank is nearly dead, and the bot has health to give (from cmangos).
class HandOfSacrificeTrigger : public Trigger
{
public:
    HandOfSacrificeTrigger(PlayerbotAI* botAI) : Trigger(botAI, "hand of sacrifice") {}

    std::string const GetTargetName() override { return "party member to heal"; }
    bool IsActive() override;
};

class AvengingWrathTrigger : public BoostTrigger
{
public:
    AvengingWrathTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "avenging wrath") {}
};

class BlessingNeededTrigger : public Trigger
{
public:
    BlessingNeededTrigger(PlayerbotAI* botAI)
        : Trigger(botAI, "blessing needed", 4) {}

    bool IsBuffTrigger() override { return true; }
    bool IsActive() override { return true; }
};

#endif
