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
    /// The trigger for "holy shield".
    HolyShieldTrigger(PlayerbotAI* botAI);
};

BUFF_TRIGGER(RighteousFuryTrigger, "righteous fury");

/// The aura of its build. Not while another paladin of the group gives it: "free aura" gave the bot another one.
class OwnAuraTrigger : public BuffTrigger
{
public:
    /// `aura`: the name of the aura.
    OwnAuraTrigger(PlayerbotAI* botAI, std::string const& aura) : BuffTrigger(botAI, aura) {}

    /// Yes when nobody gives it.
    bool IsActive() override;
};

/// The bot has Retribution Aura that it cast itself.
class RetributionAuraTrigger : public OwnAuraTrigger
{
public:
    /// The trigger for "retribution aura".
    RetributionAuraTrigger(PlayerbotAI* botAI) : OwnAuraTrigger(botAI, "retribution aura") {}
};

/// The paladin rides without Crusader Aura.
class CrusaderAuraTrigger : public BuffTrigger
{
public:
    /// The trigger for "crusader aura".
    CrusaderAuraTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "crusader aura") {}

    /// Yes when it is so.
    bool IsActive() override;
};

/// The paladin has no seal.
class SealTrigger : public BuffTrigger
{
public:
    /// The trigger for "seal".
    SealTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "seal") {}

    /// Yes when it has none. With enough mana the one of wisdom does not count.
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
    /// The trigger for "hammer of justice".
    HammerOfJusticeInterruptSpellTrigger(PlayerbotAI* botAI) : InterruptSpellTrigger(botAI, "hammer of justice") {}
};

/// An enemy should be slowed down with Hammer of Justice.
class HammerOfJusticeSnareTrigger : public SnareTargetTrigger
{
public:
    /// The trigger "hammer of justice" of a bot.
    HammerOfJusticeSnareTrigger(PlayerbotAI* botAI) : SnareTargetTrigger(botAI, "hammer of justice") {}
};

/// The bot has The Art of War.
class ArtOfWarTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "the art of war".
    ArtOfWarTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "the art of war") {}
};

/// The bot does not have Shadow Resistance Aura, or it ends soon.
class ShadowResistanceAuraTrigger : public BuffTrigger
{
public:
    /// The trigger for "shadow resistance aura".
    ShadowResistanceAuraTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "shadow resistance aura") {}
};

/// The bot does not have Frost Resistance Aura, or it ends soon.
class FrostResistanceAuraTrigger : public BuffTrigger
{
public:
    /// The trigger for "frost resistance aura".
    FrostResistanceAuraTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "frost resistance aura") {}
};

/// The bot does not have Fire Resistance Aura, or it ends soon.
class FireResistanceAuraTrigger : public BuffTrigger
{
public:
    /// The trigger for "fire resistance aura".
    FireResistanceAuraTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "fire resistance aura") {}
};

/// The bot has Devotion Aura that it cast itself.
class DevotionAuraTrigger : public OwnAuraTrigger
{
public:
    /// The trigger for "devotion aura".
    DevotionAuraTrigger(PlayerbotAI* botAI) : OwnAuraTrigger(botAI, "devotion aura") {}
};

/// The bot has Concentration Aura that it cast itself.
class ConcentrationAuraTrigger : public OwnAuraTrigger
{
public:
    /// The trigger for "concentration aura".
    ConcentrationAuraTrigger(PlayerbotAI* botAI) : OwnAuraTrigger(botAI, "concentration aura") {}
};

/// The bot has a disease that Cleanse takes away.
class CleanseCureDiseaseTrigger : public NeedCureTrigger
{
public:
    /// The trigger "cleanse" of a bot.
    CleanseCureDiseaseTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "cleanse", DISPEL_DISEASE) {}
};

/// A member has a disease that Cleanse takes away.
class CleanseCurePartyMemberDiseaseTrigger : public PartyMemberNeedCureTrigger
{
public:
    /// The trigger "cleanse" of a bot.
    CleanseCurePartyMemberDiseaseTrigger(PlayerbotAI* botAI)
        : PartyMemberNeedCureTrigger(botAI, "cleanse", DISPEL_DISEASE)
    {
    }
};

/// The bot has a poison that Cleanse takes away.
class CleanseCurePoisonTrigger : public NeedCureTrigger
{
public:
    /// The trigger "cleanse" of a bot.
    CleanseCurePoisonTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "cleanse", DISPEL_POISON) {}
};

/// A member has a poison that Cleanse takes away.
class CleanseCurePartyMemberPoisonTrigger : public PartyMemberNeedCureTrigger
{
public:
    /// The trigger "cleanse" of a bot.
    CleanseCurePartyMemberPoisonTrigger(PlayerbotAI* botAI)
        : PartyMemberNeedCureTrigger(botAI, "cleanse", DISPEL_POISON)
    {
    }
};

/// The bot has bad magic that Cleanse takes away.
class CleanseCureMagicTrigger : public NeedCureTrigger
{
public:
    /// The trigger "cleanse" of a bot.
    CleanseCureMagicTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "cleanse", DISPEL_MAGIC) {}
};

/// A member has bad magic that Cleanse takes away.
class CleanseCurePartyMemberMagicTrigger : public PartyMemberNeedCureTrigger
{
public:
    /// The trigger "cleanse" of a bot.
    CleanseCurePartyMemberMagicTrigger(PlayerbotAI* botAI) : PartyMemberNeedCureTrigger(botAI, "cleanse", DISPEL_MAGIC)
    {
    }
};

/// A healer of the enemy casts something that Hammer of Justice can stop.
class HammerOfJusticeEnemyHealerTrigger : public InterruptEnemyHealerTrigger
{
public:
    /// The trigger for "hammer of justice".
    HammerOfJusticeEnemyHealerTrigger(PlayerbotAI* botAI) : InterruptEnemyHealerTrigger(botAI, "hammer of justice") {}
};

/// There is an aura that no other paladin of the group has on.
class FreeAuraTrigger : public Trigger
{
public:
    /// The trigger "free aura" of a bot.
    FreeAuraTrigger(PlayerbotAI* botAI) : Trigger(botAI, "free aura", 5) {}

    /// Yes when there is one.
    bool IsActive() override;
};

/// The paladin sits in Divine Shield, and has less than 80% health.
class DivineShieldLowHealthTrigger : public Trigger
{
public:
    /// The trigger "divine shield low health" of a bot.
    DivineShieldLowHealthTrigger(PlayerbotAI* botAI) : Trigger(botAI, "divine shield low health") {}

    /// Yes when it is so.
    bool IsActive() override;
};

/// The paladin does not sense undead.
class NotSensingUndeadTrigger : public BuffTrigger
{
public:
    /// The trigger for "not sensing undead".
    NotSensingUndeadTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "not sensing undead") {}

    /// Yes when it is so.
    bool IsActive() override;
};

/// There is an enemy that Turn Evil should take out of the fight.
class TurnEvilTrigger : public HasCcTargetTrigger
{
public:
    /// The trigger "turn evil" of a bot.
    TurnEvilTrigger(PlayerbotAI* botAI) : HasCcTargetTrigger(botAI, "turn evil") {}
};

/// The main tank does not have Beacon of Light.
class BeaconOfLightOnMainTankTrigger : public BuffOnMainTankTrigger
{
public:
    /// The trigger for "beacon of light".
    BeaconOfLightOnMainTankTrigger(PlayerbotAI* botAI) : BuffOnMainTankTrigger(botAI, "beacon of light", true) {}
};

/// The main tank does not have Sacred Shield.
class SacredShieldOnMainTankTrigger : public BuffOnMainTankTrigger
{
public:
    /// The trigger for "sacred shield".
    SacredShieldOnMainTankTrigger(PlayerbotAI* botAI) : BuffOnMainTankTrigger(botAI, "sacred shield", false) {}
};

/// Something holds a member near the paladin.
class HandOfFreedomOnPartyTrigger : public Trigger
{
public:
    /// The trigger "hand of freedom on party" of a bot.
    HandOfFreedomOnPartyTrigger(PlayerbotAI* botAI) : Trigger(botAI, "hand of freedom on party", 1) {}

    /// The bot itself first, then a member.
    Unit* GetTarget() override;
    /// Its target is the value "party member snared target".
    std::string const GetTargetName() override { return "party member snared target"; }
    /// Yes when there is one, and the bot can cast it.
    bool IsActive() override;
};

/// It looks at the threat of all members, so not all the time.
class HandOfSalvationOnPartyTrigger : public Trigger
{
public:
    /// The trigger "hand of salvation on party" of a bot.
    HandOfSalvationOnPartyTrigger(PlayerbotAI* botAI) : Trigger(botAI, "hand of salvation on party", 3) {}

    /// Yes when it is ready and somebody needs it.
    bool IsActive() override;
};

/// The tank is nearly dead, and the bot has health to give (from cmangos).
class HandOfSacrificeTrigger : public Trigger
{
public:
    /// The trigger "hand of sacrifice" of a bot.
    HandOfSacrificeTrigger(PlayerbotAI* botAI) : Trigger(botAI, "hand of sacrifice") {}

    /// Its target is the value "party member to heal".
    std::string const GetTargetName() override { return "party member to heal"; }
    /// Yes when both are so, and it has no other hand.
    bool IsActive() override;
};

/// The fight is hard enough for Avenging Wrath.
class AvengingWrathTrigger : public BoostTrigger
{
public:
    /// The trigger "avenging wrath" of a bot.
    AvengingWrathTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "avenging wrath") {}
};

/// Always true: the action looks who needs a blessing.
class BlessingNeededTrigger : public Trigger
{
public:
    /// The trigger "blessing needed" of a bot.
    BlessingNeededTrigger(PlayerbotAI* botAI) : Trigger(botAI, "blessing needed", 4) {}

    /// Yes: new buffs by order start it too.
    bool IsBuffTrigger() override { return true; }
    /// Always.
    bool IsActive() override { return true; }
};

#endif
