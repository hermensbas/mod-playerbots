/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SHAMANTRIGGERS_H
#define PLAYERBOTS_SHAMANTRIGGERS_H

#include "CureTriggers.h"
#include "GenericTriggers.h"
#include "PlayerbotAI.h"
#include "SharedDefines.h"
#include "TotemsShamanStrategy.h"
#include "Trigger.h"
#include <ctime>

class PlayerbotAI;

// Buff and Out of Combat Triggers

const uint32 SPELL_EARTHBIND_TOTEM_RANK_1 = 2484;
const uint32 SPELL_SEARING_TOTEM_RANK_1 = 3599;
const uint32 SPELL_WRATH_OF_AIR_TOTEM_RANK_1 = 3738;
const uint32 SPELL_HEALING_STREAM_TOTEM_RANK_1 = 5394;
const uint32 SPELL_MANA_SPRING_TOTEM_RANK_1 = 5675;
const uint32 SPELL_STONESKIN_TOTEM_RANK_1 = 8071;
const uint32 SPELL_STRENGTH_OF_EARTH_TOTEM_RANK_1 = 8075;
const uint32 SPELL_TREMOR_TOTEM_RANK_1 = 8143;
const uint32 SPELL_CLEANSING_TOTEM_RANK_1 = 8170;
const uint32 SPELL_GROUNDING_TOTEM_RANK_1 = 8177;
const uint32 SPELL_FROST_RESISTANCE_TOTEM_RANK_1 = 8181;
const uint32 SPELL_FIRE_RESISTANCE_TOTEM_RANK_1 = 8184;
const uint32 SPELL_MAGMA_TOTEM_RANK_1 = 8190;
const uint32 SPELL_FLAMETONGUE_TOTEM_RANK_1 = 8227;
const uint32 SPELL_WINDFURY_TOTEM_RANK_1 = 8512;
const uint32 SPELL_NATURE_RESISTANCE_TOTEM_RANK_1 = 10595;
const uint32 SPELL_TOTEM_OF_WRATH_RANK_1 = 30706;
const uint32 SPELL_TOTEMIC_RECALL = 36936;
const uint32 SPELL_CALL_OF_THE_ELEMENTS = 66842;

/// There is no spell on the weapon in the main hand.
class MainHandWeaponNoImbueTrigger : public BuffTrigger
{
public:
    /// The trigger for "main hand".
    MainHandWeaponNoImbueTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "main hand", 1) {}
    /// Yes when there is none.
    virtual bool IsActive();
};

/// There is no spell on the weapon in the off hand.
class OffHandWeaponNoImbueTrigger : public BuffTrigger
{
public:
    /// The trigger for "off hand".
    OffHandWeaponNoImbueTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "off hand", 1) {}
    /// Yes when there is none. A shield does not count.
    virtual bool IsActive();
};

/// In a fight it costs a turn, so only when the mana is needed.
class WaterShieldTrigger : public BuffTrigger
{
public:
    /// The trigger for "water shield".
    WaterShieldTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "water shield") {}
    /// Yes when it is gone.
    bool IsActive() override;
};

/// The bot does not have Lightning Shield, or it ends soon.
class LightningShieldTrigger : public BuffTrigger
{
public:
    /// The trigger for "lightning shield".
    LightningShieldTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "lightning shield") {}
};

/// The bot swims on the water, and does not want to dive.
class WaterWalkingTrigger : public BuffTrigger
{
public:
    /// The trigger for "water walking".
    WaterWalkingTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "water walking", 7) {}

    /// Yes when it is so.
    bool IsActive() override;
};

/// The bot swims without Water Breathing.
class WaterBreathingTrigger : public BuffTrigger
{
public:
    /// The trigger for "water breathing".
    WaterBreathingTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "water breathing", 10 * IN_MILLISECONDS) {}

    /// Yes when it is so.
    bool IsActive() override;
};

/// A member does not have Water Walking, and the bot does not want to dive.
class WaterWalkingOnPartyTrigger : public BuffOnPartyTrigger
{
public:
    /// The trigger for "water walking".
    WaterWalkingOnPartyTrigger(PlayerbotAI* botAI) : BuffOnPartyTrigger(botAI, "water walking", 4 * IN_MILLISECONDS) {}

    /// Yes when it is so.
    bool IsActive() override;
};

/// The group swims, and a member does not have Water Breathing.
class WaterBreathingOnPartyTrigger : public BuffOnPartyTrigger
{
public:
    /// The trigger for "water breathing".
    WaterBreathingOnPartyTrigger(PlayerbotAI* botAI) : BuffOnPartyTrigger(botAI, "water breathing", 4 * IN_MILLISECONDS)
    {
    }

    /// Yes when it is so.
    bool IsActive() override;
};

// Boost Triggers

/// The fight is hard enough for Heroism.
class HeroismTrigger : public BoostTrigger
{
public:
    /// The trigger "heroism" of a bot.
    HeroismTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "heroism") {}
};

/// The fight is hard enough for Bloodlust.
class BloodlustTrigger : public BoostTrigger
{
public:
    /// The trigger "bloodlust" of a bot.
    BloodlustTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "bloodlust") {}
};

/// The bot does not have Elemental Mastery, or it ends soon.
class ElementalMasteryTrigger : public BuffTrigger
{
public:
    /// The trigger for "elemental mastery".
    ElementalMasteryTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "elemental mastery") {}

    /// Yes when it is so.
    bool IsActive() override;
};

/// The next spell of the shaman has no cast time.
class ShamanNaturesSwiftnessActiveTrigger : public Trigger
{
public:
    /// The trigger "nature's swiftness active" of a bot.
    ShamanNaturesSwiftnessActiveTrigger(PlayerbotAI* botAI) : Trigger(botAI, "nature's swiftness active") {}
    /// Yes when it is so.
    bool IsActive() override { return botAI->HasAura("nature's swiftness", bot); }
};

/// The spirit wolves can set the shaman free.
class SpiritWalkTrigger : public Trigger
{
public:
    /// The trigger "spirit walk ready" of a bot.
    SpiritWalkTrigger(PlayerbotAI* botAI) : Trigger(botAI, "spirit walk ready") {}

    /// Yes when something holds the shaman and the wolves are there.
    bool IsActive() override;

private:
    time_t lastSpiritWalkTime = 0;
};

/// The fight is hard enough for Fire Elemental Totem.
class FireElementalTotemTrigger : public BoostTrigger
{
public:
    /// The trigger "fire elemental totem" of a bot.
    FireElementalTotemTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "fire elemental totem") {}
};

// CC, Interrupt, and Dispel Triggers

/// The enemy casts something that Wind Shear can stop.
class WindShearInterruptSpellTrigger : public InterruptSpellTrigger
{
public:
    /// The trigger for "wind shear".
    WindShearInterruptSpellTrigger(PlayerbotAI* botAI) : InterruptSpellTrigger(botAI, "wind shear") {}
};

/// A healer of the enemy casts something that Wind Shear can stop.
class WindShearInterruptEnemyHealerSpellTrigger : public InterruptEnemyHealerTrigger
{
public:
    /// The trigger for "wind shear".
    WindShearInterruptEnemyHealerSpellTrigger(PlayerbotAI* botAI) : InterruptEnemyHealerTrigger(botAI, "wind shear") {}
};

/// The enemy has a buff that Purge takes away.
class PurgeTrigger : public TargetAuraDispelTrigger
{
public:
    /// The trigger for "purge".
    PurgeTrigger(PlayerbotAI* botAI) : TargetAuraDispelTrigger(botAI, "purge", DISPEL_MAGIC) {}
};

CC_TRIGGER(HexTrigger, "hex");

/// The bot has a poison that Cleanse Spirit takes away.
class CleanseSpiritPoisonTrigger : public NeedCureTrigger
{
public:
    /// The trigger "cleanse spirit" of a bot.
    CleanseSpiritPoisonTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "cleanse spirit", DISPEL_POISON) {}
};

/// A member has a poison that Cleanse Spirit takes away.
class PartyMemberCleanseSpiritPoisonTrigger : public PartyMemberNeedCureTrigger
{
public:
    /// The trigger "cleanse spirit" of a bot.
    PartyMemberCleanseSpiritPoisonTrigger(PlayerbotAI* botAI)
        : PartyMemberNeedCureTrigger(botAI, "cleanse spirit", DISPEL_POISON)
    {
    }
};

/// The bot has a curse that Cleanse Spirit takes away.
class CleanseSpiritCurseTrigger : public NeedCureTrigger
{
public:
    /// The trigger "cleanse spirit" of a bot.
    CleanseSpiritCurseTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "cleanse spirit", DISPEL_CURSE) {}
};

/// A member has a curse that Cleanse Spirit takes away.
class PartyMemberCleanseSpiritCurseTrigger : public PartyMemberNeedCureTrigger
{
public:
    /// The trigger "cleanse spirit" of a bot.
    PartyMemberCleanseSpiritCurseTrigger(PlayerbotAI* botAI)
        : PartyMemberNeedCureTrigger(botAI, "cleanse spirit", DISPEL_CURSE)
    {
    }
};

/// The bot has a disease that Cleanse Spirit takes away.
class CleanseSpiritDiseaseTrigger : public NeedCureTrigger
{
public:
    /// The trigger "cleanse spirit" of a bot.
    CleanseSpiritDiseaseTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "cleanse spirit", DISPEL_DISEASE) {}
};

/// A member has a disease that Cleanse Spirit takes away.
class PartyMemberCleanseSpiritDiseaseTrigger : public PartyMemberNeedCureTrigger
{
public:
    /// The trigger "cleanse spirit" of a bot.
    PartyMemberCleanseSpiritDiseaseTrigger(PlayerbotAI* botAI)
        : PartyMemberNeedCureTrigger(botAI, "cleanse spirit", DISPEL_DISEASE)
    {
    }
};

// Damage and Debuff Triggers

/// It shares its cooldown with Flame Shock and Earth Shock, so it is only for players.
class FrostShockSnareTrigger : public SnarePlayerTrigger
{
public:
    /// The trigger "frost shock" of a bot.
    FrostShockSnareTrigger(PlayerbotAI* botAI) : SnarePlayerTrigger(botAI, "frost shock") {}
};

/// The shaman has this many stacks of Maelstrom Weapon.
class MaelstromWeaponTrigger : public HasAuraStackTrigger
{
public:
    /// `stack`: how many.
    MaelstromWeaponTrigger(PlayerbotAI* botAI, int stack = 5) : HasAuraStackTrigger(botAI, "maelstrom weapon", stack) {}
};

/// The enemy does not have Flame Shock.
class FlameShockTrigger : public DebuffTrigger
{
public:
    /// The trigger for "flame shock".
    FlameShockTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "flame shock", 1, true, 6.0f) {}
    /// Yes when it is gone, also when the enemy dies soon.
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy has less than a quarter of its health left.
class EarthShockExecuteTrigger : public Trigger
{
public:
    /// The trigger "earth shock execute" of a bot.
    EarthShockExecuteTrigger(PlayerbotAI* botAI) : Trigger(botAI, "earth shock execute") {}

    /// Yes when it is nearly dead.
    bool IsActive() override;
};

/// Both: "maelstrom weapon 5" and "medium aoe".
class MaelstromWeapon5AndMediumAoeTrigger : public TwoTriggers
{
public:
    /// The trigger "maelstrom weapon 5" of a bot.
    MaelstromWeapon5AndMediumAoeTrigger(PlayerbotAI* botAI) : TwoTriggers(botAI, "maelstrom weapon 5", "medium aoe") {}
};

/// Both: "maelstrom weapon 4" and "medium aoe".
class MaelstromWeapon4AndMediumAoeTrigger : public TwoTriggers
{
public:
    /// The trigger "maelstrom weapon 4" of a bot.
    MaelstromWeapon4AndMediumAoeTrigger(PlayerbotAI* botAI) : TwoTriggers(botAI, "maelstrom weapon 4", "medium aoe") {}
};

/// Chain Lightning is ready.
class ChainLightningNoCdTrigger : public SpellNoCooldownTrigger
{
public:
    /// The trigger for "chain lightning".
    ChainLightningNoCdTrigger(PlayerbotAI* botAI) : SpellNoCooldownTrigger(botAI, "chain lightning") {}
};

// Healing Triggers

/// The main tank does not have Earth Shield.
class EarthShieldOnMainTankTrigger : public BuffOnMainTankTrigger
{
public:
    /// The trigger for "earth shield".
    EarthShieldOnMainTankTrigger(PlayerbotAI* botAI) : BuffOnMainTankTrigger(botAI, "earth shield", false) {}
};

// Totem Triggers

/// There are enough enemies for this totem, and it does not stand there.
class TotemTrigger : public Trigger
{
public:
    /// `attackerCount`: from how many enemies on.
    TotemTrigger(PlayerbotAI* botAI, std::string const spell, uint32 attackerCount = 0)
        : Trigger(botAI, spell), attackerCount(attackerCount)
    {
    }

    /// Yes when both are so.
    bool IsActive() override;

protected:
    uint32 attackerCount;
};

/// Several totems are missing, and nobody needs a heal first.
class CallOfTheElementsTrigger : public Trigger
{
public:
    /// The trigger "call of the elements" of a bot.
    CallOfTheElementsTrigger(PlayerbotAI* botAI) : Trigger(botAI, "call of the elements") {}
    /// Yes when at least two are missing.
    bool IsActive() override;
};

/// After a fight: the totems can go, which gives mana back.
class TotemicRecallTrigger : public Trigger
{
public:
    /// The trigger "totemic recall" of a bot.
    TotemicRecallTrigger(PlayerbotAI* botAI) : Trigger(botAI, "totemic recall") {}
    /// Yes when nobody needs them any more.
    bool IsActive() override;
};

/// The shaman has no earth totem near it.
class NoEarthTotemTrigger : public Trigger
{
public:
    /// The trigger "no earth totem" of a bot.
    NoEarthTotemTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no earth totem") {}
    /// Yes when it is missing, too far away, or not the one on the bar.
    bool IsActive() override;
};

/// The shaman has no fire totem near it.
class NoFireTotemTrigger : public Trigger
{
public:
    /// The trigger "no fire totem" of a bot.
    NoFireTotemTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no fire totem") {}
    /// Yes when it is missing, too far away, or not the one on the bar.
    bool IsActive() override;
};

/// The shaman has no water totem near it.
class NoWaterTotemTrigger : public Trigger
{
public:
    /// The trigger "no water totem" of a bot.
    NoWaterTotemTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no water totem") {}
    /// Yes when it is missing, too far away, or not the one on the bar.
    bool IsActive() override;
};

/// The shaman has no air totem near it.
class NoAirTotemTrigger : public Trigger
{
public:
    /// The trigger "no air totem" of a bot.
    NoAirTotemTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no air totem") {}
    /// Yes when it is missing, too far away, or not the one on the bar.
    bool IsActive() override;
};

/// Both: "call of the elements" and "enemy within melee".
class CallOfTheElementsAndEnemyWithinMeleeTrigger : public TwoTriggers
{
public:
    /// The trigger "call of the elements" of a bot.
    CallOfTheElementsAndEnemyWithinMeleeTrigger(PlayerbotAI* botAI)
        : TwoTriggers(botAI, "call of the elements", "enemy within melee")
    {
    }
};

// Set Strategy Assigned Totems

/// Another totem than this one is on the bar of Call of the Elements.
class SetTotemTrigger : public Trigger
{
public:
    /// Template constructor: infers N (size of the id array) at compile time
    template <size_t N>
    SetTotemTrigger(PlayerbotAI* botAI, std::string const& spellName, const uint32 (&ids)[N], int actionButtonId)
        : Trigger(botAI, "set " + spellName), totemSpellIds(ids), totemSpellIdsCount(N), actionButtonId(actionButtonId)
    {
    }
    /// Yes when it is so.
    bool IsActive() override;

private:
    uint32 const* totemSpellIds;
    size_t totemSpellIdsCount;
    int actionButtonId;
};

/// The best Strength of Earth Totem is not on the bar of Call of the Elements.
class SetStrengthOfEarthTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "strength of earth totem".
    SetStrengthOfEarthTotemTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "strength of earth totem", STRENGTH_OF_EARTH_TOTEM, TOTEM_BAR_SLOT_EARTH)
    {
    }
};

/// The best Stoneskin Totem is not on the bar of Call of the Elements.
class SetStoneskinTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "stoneskin totem".
    SetStoneskinTotemTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "stoneskin totem", STONESKIN_TOTEM, TOTEM_BAR_SLOT_EARTH)
    {
    }
};

/// The best Tremor Totem is not on the bar of Call of the Elements.
class SetTremorTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "tremor totem".
    SetTremorTotemTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "tremor totem", TREMOR_TOTEM, TOTEM_BAR_SLOT_EARTH)
    {
    }
};

/// The best Earthbind Totem is not on the bar of Call of the Elements.
class SetEarthbindTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "earthbind totem".
    SetEarthbindTotemTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "earthbind totem", EARTHBIND_TOTEM, TOTEM_BAR_SLOT_EARTH)
    {
    }
};

/// The best Searing Totem is not on the bar of Call of the Elements.
class SetSearingTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "searing totem".
    SetSearingTotemTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "searing totem", SEARING_TOTEM, TOTEM_BAR_SLOT_FIRE)
    {
    }
};

/// The best Magma Totem is not on the bar of Call of the Elements.
class SetMagmaTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "magma totem".
    SetMagmaTotemTrigger(PlayerbotAI* botAI) : SetTotemTrigger(botAI, "magma totem", MAGMA_TOTEM, TOTEM_BAR_SLOT_FIRE)
    {
    }
};

/// The best Flametongue Totem is not on the bar of Call of the Elements.
class SetFlametongueTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "flametongue totem".
    SetFlametongueTotemTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "flametongue totem", FLAMETONGUE_TOTEM, TOTEM_BAR_SLOT_FIRE)
    {
    }
};

/// The best Totem of Wrath is not on the bar of Call of the Elements.
class SetTotemOfWrathTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "totem of wrath".
    SetTotemOfWrathTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "totem of wrath", TOTEM_OF_WRATH, TOTEM_BAR_SLOT_FIRE)
    {
    }
};

/// The best Frost Resistance Totem is not on the bar of Call of the Elements.
class SetFrostResistanceTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "frost resistance totem".
    SetFrostResistanceTotemTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "frost resistance totem", FROST_RESISTANCE_TOTEM, TOTEM_BAR_SLOT_FIRE)
    {
    }
};

/// The best Healing Stream Totem is not on the bar of Call of the Elements.
class SetHealingStreamTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "healing stream totem".
    SetHealingStreamTotemTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "healing stream totem", HEALING_STREAM_TOTEM, TOTEM_BAR_SLOT_WATER)
    {
    }
};

/// The best Mana Spring Totem is not on the bar of Call of the Elements.
class SetManaSpringTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "mana spring totem".
    SetManaSpringTotemTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "mana spring totem", MANA_SPRING_TOTEM, TOTEM_BAR_SLOT_WATER)
    {
    }
};

/// The best Cleansing Totem is not on the bar of Call of the Elements.
class SetCleansingTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "cleansing totem".
    SetCleansingTotemTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "cleansing totem", CLEANSING_TOTEM, TOTEM_BAR_SLOT_WATER)
    {
    }
};

/// The best Fire Resistance Totem is not on the bar of Call of the Elements.
class SetFireResistanceTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "fire resistance totem".
    SetFireResistanceTotemTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "fire resistance totem", FIRE_RESISTANCE_TOTEM, TOTEM_BAR_SLOT_WATER)
    {
    }
};

/// The best Wrath of Air Totem is not on the bar of Call of the Elements.
class SetWrathOfAirTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "wrath of air totem".
    SetWrathOfAirTotemTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "wrath of air totem", WRATH_OF_AIR_TOTEM, TOTEM_BAR_SLOT_AIR)
    {
    }
};

/// The best Windfury Totem is not on the bar of Call of the Elements.
class SetWindfuryTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "windfury totem".
    SetWindfuryTotemTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "windfury totem", WINDFURY_TOTEM, TOTEM_BAR_SLOT_AIR)
    {
    }
};

/// The best Nature Resistance Totem is not on the bar of Call of the Elements.
class SetNatureResistanceTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "nature resistance totem".
    SetNatureResistanceTotemTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "nature resistance totem", NATURE_RESISTANCE_TOTEM, TOTEM_BAR_SLOT_AIR)
    {
    }
};

/// The best Grounding Totem is not on the bar of Call of the Elements.
class SetGroundingTotemTrigger : public SetTotemTrigger
{
public:
    /// The trigger for "grounding totem".
    SetGroundingTotemTrigger(PlayerbotAI* botAI)
        : SetTotemTrigger(botAI, "grounding totem", GROUNDING_TOTEM, TOTEM_BAR_SLOT_AIR)
    {
    }
};

#endif
