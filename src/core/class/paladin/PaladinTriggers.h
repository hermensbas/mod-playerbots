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

/// The paladin does not have Holy Shield, or it ends soon.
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

/// The bot has Retribution Aura that it cast itself.
class RetributionAuraTrigger : public OwnAuraTrigger
{
public:
    RetributionAuraTrigger(PlayerbotAI* botAI) : OwnAuraTrigger(botAI, "retribution aura") {}
};

/// The paladin rides without Crusader Aura.
class CrusaderAuraTrigger : public BuffTrigger
{
public:
    CrusaderAuraTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "crusader aura") {}

    bool IsActive() override;
};

/// The paladin has no seal.
class SealTrigger : public BuffTrigger
{
public:
    SealTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "seal") {}

    bool IsActive() override;
};

// repentance triggers
INTERRUPT_HEALER_TRIGGER(RepentanceOnHealerTrigger, "repentance");
SNARE_TRIGGER(RepentanceSnareTrigger, "repentance");
INTERRUPT_TRIGGER(RepentanceInterruptTrigger, "repentance");

/// The enemy casts something that Hammer of Justice can stop.
class HammerOfJusticeInterruptSpellTrigger : public InterruptSpellTrigger
{
public:
    HammerOfJusticeInterruptSpellTrigger(PlayerbotAI* botAI) : InterruptSpellTrigger(botAI, "hammer of justice") {}
};

/// An enemy should be slowed down with Hammer of Justice.
class HammerOfJusticeSnareTrigger : public SnareTargetTrigger
{
public:
    HammerOfJusticeSnareTrigger(PlayerbotAI* botAI) : SnareTargetTrigger(botAI, "hammer of justice") {}
};

/// The bot has The Art of War.
class ArtOfWarTrigger : public HasAuraTrigger
{
public:
    ArtOfWarTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "the art of war") {}
};

/// The bot does not have Shadow Resistance Aura, or it ends soon.
class ShadowResistanceAuraTrigger : public BuffTrigger
{
public:
    ShadowResistanceAuraTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "shadow resistance aura") {}
};

/// The bot does not have Frost Resistance Aura, or it ends soon.
class FrostResistanceAuraTrigger : public BuffTrigger
{
public:
    FrostResistanceAuraTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "frost resistance aura") {}
};

/// The bot does not have Fire Resistance Aura, or it ends soon.
class FireResistanceAuraTrigger : public BuffTrigger
{
public:
    FireResistanceAuraTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "fire resistance aura") {}
};

/// The bot has Devotion Aura that it cast itself.
class DevotionAuraTrigger : public OwnAuraTrigger
{
public:
    DevotionAuraTrigger(PlayerbotAI* botAI) : OwnAuraTrigger(botAI, "devotion aura") {}
};

/// The bot has Concentration Aura that it cast itself.
class ConcentrationAuraTrigger : public OwnAuraTrigger
{
public:
    ConcentrationAuraTrigger(PlayerbotAI* botAI) : OwnAuraTrigger(botAI, "concentration aura") {}
};

/// The bot has a disease that Cleanse takes away.
class CleanseCureDiseaseTrigger : public NeedCureTrigger
{
public:
    CleanseCureDiseaseTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "cleanse", DISPEL_DISEASE) {}
};

/// A member has a disease that Cleanse takes away.
class CleanseCurePartyMemberDiseaseTrigger : public PartyMemberNeedCureTrigger
{
public:
    CleanseCurePartyMemberDiseaseTrigger(PlayerbotAI* botAI)
        : PartyMemberNeedCureTrigger(botAI, "cleanse", DISPEL_DISEASE)
    {
    }
};

/// The bot has a poison that Cleanse takes away.
class CleanseCurePoisonTrigger : public NeedCureTrigger
{
public:
    CleanseCurePoisonTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "cleanse", DISPEL_POISON) {}
};

/// A member has a poison that Cleanse takes away.
class CleanseCurePartyMemberPoisonTrigger : public PartyMemberNeedCureTrigger
{
public:
    CleanseCurePartyMemberPoisonTrigger(PlayerbotAI* botAI)
        : PartyMemberNeedCureTrigger(botAI, "cleanse", DISPEL_POISON)
    {
    }
};

/// The bot has bad magic that Cleanse takes away.
class CleanseCureMagicTrigger : public NeedCureTrigger
{
public:
    CleanseCureMagicTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "cleanse", DISPEL_MAGIC) {}
};

/// A member has bad magic that Cleanse takes away.
class CleanseCurePartyMemberMagicTrigger : public PartyMemberNeedCureTrigger
{
public:
    CleanseCurePartyMemberMagicTrigger(PlayerbotAI* botAI) : PartyMemberNeedCureTrigger(botAI, "cleanse", DISPEL_MAGIC)
    {
    }
};

/// A healer of the enemy casts something that Hammer of Justice can stop.
class HammerOfJusticeEnemyHealerTrigger : public InterruptEnemyHealerTrigger
{
public:
    HammerOfJusticeEnemyHealerTrigger(PlayerbotAI* botAI) : InterruptEnemyHealerTrigger(botAI, "hammer of justice") {}
};

/// There is an aura that no other paladin of the group has on.
class FreeAuraTrigger : public Trigger
{
public:
    FreeAuraTrigger(PlayerbotAI* botAI) : Trigger(botAI, "free aura", 5) {}

    bool IsActive() override;
};

/// The paladin sits in Divine Shield, and has less than 80% health.
class DivineShieldLowHealthTrigger : public Trigger
{
public:
    DivineShieldLowHealthTrigger(PlayerbotAI* botAI) : Trigger(botAI, "divine shield low health") {}

    bool IsActive() override;
};

/// The paladin does not sense undead.
class NotSensingUndeadTrigger : public BuffTrigger
{
public:
    NotSensingUndeadTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "not sensing undead") {}

    bool IsActive() override;
};

/// There is an enemy that Turn Evil should take out of the fight.
class TurnEvilTrigger : public HasCcTargetTrigger
{
public:
    TurnEvilTrigger(PlayerbotAI* botAI) : HasCcTargetTrigger(botAI, "turn evil") {}
};

/// The main tank does not have Beacon of Light.
class BeaconOfLightOnMainTankTrigger : public BuffOnMainTankTrigger
{
public:
    BeaconOfLightOnMainTankTrigger(PlayerbotAI* botAI) : BuffOnMainTankTrigger(botAI, "beacon of light", true) {}
};

/// The main tank does not have Sacred Shield.
class SacredShieldOnMainTankTrigger : public BuffOnMainTankTrigger
{
public:
    SacredShieldOnMainTankTrigger(PlayerbotAI* botAI) : BuffOnMainTankTrigger(botAI, "sacred shield", false) {}
};

/// Something holds a member near the paladin.
class HandOfFreedomOnPartyTrigger : public Trigger
{
public:
    HandOfFreedomOnPartyTrigger(PlayerbotAI* botAI) : Trigger(botAI, "hand of freedom on party", 1) {}

    Unit* GetTarget() override;
    std::string const GetTargetName() override { return "party member snared target"; }
    bool IsActive() override;
};

/// It looks at the threat of all members, so not all the time.
class HandOfSalvationOnPartyTrigger : public Trigger
{
public:
    HandOfSalvationOnPartyTrigger(PlayerbotAI* botAI) : Trigger(botAI, "hand of salvation on party", 3) {}

    bool IsActive() override;
};

/// The tank is nearly dead, and the bot has health to give (from cmangos).
class HandOfSacrificeTrigger : public Trigger
{
public:
    HandOfSacrificeTrigger(PlayerbotAI* botAI) : Trigger(botAI, "hand of sacrifice") {}

    std::string const GetTargetName() override { return "party member to heal"; }
    bool IsActive() override;
};

/// The fight is hard enough for Avenging Wrath.
class AvengingWrathTrigger : public BoostTrigger
{
public:
    AvengingWrathTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "avenging wrath") {}
};

/// Always true: the action looks who needs a blessing.
class BlessingNeededTrigger : public Trigger
{
public:
    BlessingNeededTrigger(PlayerbotAI* botAI) : Trigger(botAI, "blessing needed", 4) {}

    bool IsBuffTrigger() override { return true; }
    bool IsActive() override { return true; }
};

#endif
