/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SHAMANACTIONS_H
#define PLAYERBOTS_SHAMANACTIONS_H

#include "GenericSpellActions.h"
#include "Playerbots.h"
#include "SharedDefines.h"
#include "TotemsShamanStrategy.h"

class PlayerbotAI;

// Buff and Out of Combat Actions

/// The bot casts Water Shield on itself.
class CastWaterShieldAction : public CastBuffSpellAction
{
public:
    CastWaterShieldAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "water shield") {}
};

/// The bot casts Lightning Shield on itself.
class CastLightningShieldAction : public CastBuffSpellAction
{
public:
    CastLightningShieldAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "lightning shield") {}
};

/// The bot puts Rockbiter Weapon on the weapon in its main hand.
class CastRockbiterWeaponMainHandAction : public CastEnchantItemMainHandAction
{
public:
    CastRockbiterWeaponMainHandAction(PlayerbotAI* botAI) : CastEnchantItemMainHandAction(botAI, "rockbiter weapon") {}
};

/// The bot puts Flametongue Weapon on the weapon in its main hand.
class CastFlametongueWeaponMainHandAction : public CastEnchantItemMainHandAction
{
public:
    CastFlametongueWeaponMainHandAction(PlayerbotAI* botAI) : CastEnchantItemMainHandAction(botAI, "flametongue weapon")
    {
    }
};

/// The bot puts Flametongue Weapon on the weapon in its off hand.
class CastFlametongueWeaponOffHandAction : public CastEnchantItemOffHandAction
{
public:
    CastFlametongueWeaponOffHandAction(PlayerbotAI* botAI) : CastEnchantItemOffHandAction(botAI, "flametongue weapon")
    {
    }
};

/* class CastFrostbrandWeaponOffHandAction : public CastEnchantItemOffHandAction
{
public:
    CastFrostbrandWeaponOffHandAction(PlayerbotAI* botAI) :
        CastEnchantItemOffHandAction(botAI, "frostbrand weapon") {}
}; */

/// The bot puts Earthliving Weapon on the weapon in its main hand.
class CastEarthlivingWeaponMainHandAction : public CastEnchantItemMainHandAction
{
public:
    CastEarthlivingWeaponMainHandAction(PlayerbotAI* botAI) : CastEnchantItemMainHandAction(botAI, "earthliving weapon")
    {
    }
};

/// The bot puts Windfury Weapon on the weapon in its main hand.
class CastWindfuryWeaponMainHandAction : public CastEnchantItemMainHandAction
{
public:
    CastWindfuryWeaponMainHandAction(PlayerbotAI* botAI) : CastEnchantItemMainHandAction(botAI, "windfury weapon") {}
};

/// Ancestral Spirit brings a dead member back to life.
class CastAncestralSpiritAction : public ResurrectPartyMemberAction
{
public:
    CastAncestralSpiritAction(PlayerbotAI* botAI) : ResurrectPartyMemberAction(botAI, "ancestral spirit") {}
};

/// The bot casts Water Breathing on itself.
class CastWaterBreathingAction : public CastBuffSpellAction
{
public:
    CastWaterBreathingAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "water breathing") {}
};

/// The bot casts Water Walking on itself.
class CastWaterWalkingAction : public CastBuffSpellAction
{
public:
    CastWaterWalkingAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "water walking") {}
};

/// The bot puts Water Breathing on a member that does not have it.
class CastWaterBreathingOnPartyAction : public BuffOnPartyAction
{
public:
    CastWaterBreathingOnPartyAction(PlayerbotAI* botAI) : BuffOnPartyAction(botAI, "water breathing") {}
};

/// The bot puts Water Walking on a member that does not have it.
class CastWaterWalkingOnPartyAction : public BuffOnPartyAction
{
public:
    CastWaterWalkingOnPartyAction(PlayerbotAI* botAI) : BuffOnPartyAction(botAI, "water walking") {}
};

// Boost Actions

/// The bot casts Heroism on itself.
class CastHeroismAction : public CastBuffSpellAction
{
public:
    CastHeroismAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "heroism") {}
};

/// The bot casts Bloodlust on itself.
class CastBloodlustAction : public CastBuffSpellAction
{
public:
    CastBloodlustAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "bloodlust") {}
};

/// The bot casts Elemental Mastery on itself.
class CastElementalMasteryAction : public CastBuffSpellAction
{
public:
    CastElementalMasteryAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "elemental mastery") {}
};

/// The bot casts Shamanistic Rage on itself.
class CastShamanisticRageAction : public CastBuffSpellAction
{
public:
    CastShamanisticRageAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "shamanistic rage") {}
};

/// The bot uses Feral Spirit.
class CastFeralSpiritAction : public CastSpellAction
{
public:
    CastFeralSpiritAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "feral spirit") {}
};

/// The bot casts Nature's Swiftness on itself.
class CastShamanNaturesSwiftnessAction : public CastBuffSpellAction
{
public:
    CastShamanNaturesSwiftnessAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "nature's swiftness") {}
};

/// The bot casts Tidal Force on itself.
class CastTidalForceAction : public CastBuffSpellAction
{
public:
    CastTidalForceAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "tidal force") {}
};

/// The spirit wolves of the shaman set it free.
class CastSpiritWalkAction : public Action
{
public:
    CastSpiritWalkAction(PlayerbotAI* botAI) : Action(botAI, "spirit walk") {}

    bool Execute(Event event) override;
};

// CC, Interrupt, and Dispel Actions

/// The bot casts Wind Shear on its enemy.
class CastWindShearAction : public CastSpellAction
{
public:
    CastWindShearAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "wind shear") {}
};

/// The bot uses Wind Shear on a healer of the enemy.
class CastWindShearOnEnemyHealerAction : public CastSpellOnEnemyHealerAction
{
public:
    CastWindShearOnEnemyHealerAction(PlayerbotAI* botAI) : CastSpellOnEnemyHealerAction(botAI, "wind shear") {}
};

/// The bot casts Purge on its enemy.
class CastPurgeAction : public CastSpellAction
{
public:
    CastPurgeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "purge") {}
};

/// A second enemy, a humanoid or a beast, is a frog for some time.
class CastHexAction : public CastCrowdControlSpellAction
{
public:
    CastHexAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "hex") {}
    bool Execute(Event event) override;
};

/// Cleanse Spirit takes something bad away from the bot itself.
class CastCleanseSpiritAction : public CastCureSpellAction
{
public:
    CastCleanseSpiritAction(PlayerbotAI* botAI) : CastCureSpellAction(botAI, "cleanse spirit") {}
};

/// Cleanse Spirit takes a poison away from a member.
class CastCleanseSpiritPoisonOnPartyAction : public CurePartyMemberAction
{
public:
    CastCleanseSpiritPoisonOnPartyAction(PlayerbotAI* botAI)
        : CurePartyMemberAction(botAI, "cleanse spirit", DISPEL_POISON)
    {
    }

    std::string const getName() override { return "cleanse spirit poison on party"; }
};

/// Cleanse Spirit takes a curse away from a member.
class CastCleanseSpiritCurseOnPartyAction : public CurePartyMemberAction
{
public:
    CastCleanseSpiritCurseOnPartyAction(PlayerbotAI* botAI)
        : CurePartyMemberAction(botAI, "cleanse spirit", DISPEL_CURSE)
    {
    }

    std::string const getName() override { return "cleanse spirit curse on party"; }
};

/// Cleanse Spirit takes a disease away from a member.
class CastCleanseSpiritDiseaseOnPartyAction : public CurePartyMemberAction
{
public:
    CastCleanseSpiritDiseaseOnPartyAction(PlayerbotAI* botAI)
        : CurePartyMemberAction(botAI, "cleanse spirit", DISPEL_DISEASE)
    {
    }

    std::string const getName() override { return "cleanse spirit disease on party"; }
};

/// Cure Toxins takes something bad away from the bot itself.
class CastCureToxinsActionSham : public CastCureSpellAction
{
public:
    CastCureToxinsActionSham(PlayerbotAI* botAI) : CastCureSpellAction(botAI, "cure toxins") {}
};

/// Cure Toxins takes a poison away from a member.
class CastCureToxinsPoisonOnPartyActionSham : public CurePartyMemberAction
{
public:
    CastCureToxinsPoisonOnPartyActionSham(PlayerbotAI* botAI)
        : CurePartyMemberAction(botAI, "cure toxins", DISPEL_POISON)
    {
    }

    std::string const getName() override { return "cure toxins poison on party"; }
};

/// Cure Toxins takes a disease away from a member.
class CastCureToxinsDiseaseOnPartyActionSham : public CurePartyMemberAction
{
public:
    CastCureToxinsDiseaseOnPartyActionSham(PlayerbotAI* botAI)
        : CurePartyMemberAction(botAI, "cure toxins", DISPEL_DISEASE)
    {
    }

    std::string const getName() override { return "cure toxins disease on party"; }
};

// Damage and Debuff Actions

/// Fire Nova, when a fire totem stands near the enemy.
class CastFireNovaAction : public CastMeleeSpellAction
{
public:
    CastFireNovaAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "fire nova") {}

    bool isUseful() override;
};

/// The bot uses Stormstrike against an enemy near it.
class CastStormstrikeAction : public CastMeleeSpellAction
{
public:
    CastStormstrikeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "stormstrike") {}
};

/// The bot uses Lava Lash against an enemy near it.
class CastLavaLashAction : public CastMeleeSpellAction
{
public:
    CastLavaLashAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "lava lash") {}
};

/// Flame Shock, also when the enemy dies soon.
class CastFlameShockAction : public CastDebuffSpellAction
{
public:
    CastFlameShockAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "flame shock", true, 6.0f) {}

    bool isUseful() override { return CastAuraSpellAction::isUseful(); }
};

/// The bot casts Earth Shock on its enemy.
class CastEarthShockAction : public CastSpellAction
{
public:
    CastEarthShockAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "earth shock") {}
};

/// The shaman becomes a wolf. When this takes time, it stands still first.
class CastGhostWolfAction : public CastBuffSpellAction
{
public:
    CastGhostWolfAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "ghost wolf") {}
    bool Execute(Event event) override;
    bool isPossible() override;
    bool isUseful() override;

private:
    bool HasCastTime();
};

/// The wolf becomes a shaman again.
class CancelGhostWolfAction : public Action
{
public:
    CancelGhostWolfAction(PlayerbotAI* botAI) : Action(botAI, "cancel ghost wolf") {}
    bool Execute(Event event) override;
};

/// The bot slows an enemy down with Frost Shock.
class CastFrostShockAction : public CastSnareSpellAction
{
public:
    CastFrostShockAction(PlayerbotAI* botAI) : CastSnareSpellAction(botAI, "frost shock") {}
};

/// Chain Lightning on several enemies.
class CastChainLightningAction : public CastSpellAction
{
public:
    CastChainLightningAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "chain lightning") {}

    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// The bot casts Lightning Bolt on its enemy.
class CastLightningBoltAction : public CastSpellAction
{
public:
    CastLightningBoltAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "lightning bolt") {}
};

inline constexpr uint32 SPELL_GLYPH_OF_THUNDERSTORM = 62132;

/// Thunderstorm, for mana. It may not throw enemies away in a dungeon.
class CastThunderstormAction : public CastKnockbackSpellAction
{
public:
    CastThunderstormAction(PlayerbotAI* botAI)
        : CastKnockbackSpellAction(botAI, "thunderstorm", SPELL_GLYPH_OF_THUNDERSTORM)
    {
    }
    std::string const GetTargetName() override { return "self target"; }
    bool isUseful() override;
};

/// Lava Burst, when the enemy has a Flame Shock of the shaman.
class CastLavaBurstAction : public CastSpellAction
{
public:
    CastLavaBurstAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "lava burst") {}
    bool isUseful() override;
};

// Healing Actions

/// The bot heals itself with Lesser Healing Wave.
class CastLesserHealingWaveAction : public CastHealingSpellAction
{
public:
    CastLesserHealingWaveAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "lesser healing wave") {}
};

/// The bot heals the member that needs it most with Lesser Healing Wave.
class CastLesserHealingWaveOnPartyAction : public HealPartyMemberAction
{
public:
    CastLesserHealingWaveOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "lesser healing wave", 25.0f, HealingManaEfficiency::LOW)
    {
    }
};

/// The bot heals itself with Healing Wave.
class CastHealingWaveAction : public CastHealingSpellAction
{
public:
    CastHealingWaveAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "healing wave") {}
};

/// The bot heals the member that needs it most with Healing Wave.
class CastHealingWaveOnPartyAction : public HealPartyMemberAction
{
public:
    CastHealingWaveOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "healing wave", 50.0f, HealingManaEfficiency::MEDIUM)
    {
    }
};

/// The bot heals the member that needs it most with Chain Heal.
class CastChainHealAction : public HealPartyMemberAction
{
public:
    CastChainHealAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "chain heal", 15.0f, HealingManaEfficiency::HIGH)
    {
    }
};

/// The bot heals the member that needs it most with Riptide.
class CastRiptideOnPartyAction : public HealPartyMemberAction
{
public:
    CastRiptideOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "riptide", 15.0f, HealingManaEfficiency::VERY_HIGH)
    {
    }
};

/// The bot puts Earth Shield on the main tank.
class CastEarthShieldOnMainTankAction : public BuffOnMainTankAction
{
public:
    CastEarthShieldOnMainTankAction(PlayerbotAI* botAI) : BuffOnMainTankAction(botAI, "earth shield", false) {}
};

// Totem Spells

/// The base for totems: not when one like it stands there already.
class CastTotemAction : public CastBuffSpellAction
{
public:
    CastTotemAction(PlayerbotAI* botAI, std::string const spell, std::string const buffName = "")
        : CastBuffSpellAction(botAI, spell)
    {
        buff = (buffName == "") ? spell : buffName;
    }

    bool isUseful() override;
    std::vector<NextAction> getPrerequisites() override { return {NextAction("reach party member for totem")}; }

protected:
    std::string buff;
};

/// Call of the Elements sets four totems at once.
class CastCallOfTheElementsAction : public CastSpellAction
{
public:
    CastCallOfTheElementsAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "call of the elements") {}

    std::vector<NextAction> getPrerequisites() override { return {NextAction("reach party member for totem")}; }
};

/// By order of the player: "place totems" (cmangos).
class PlaceTotemsAction : public Action
{
public:
    PlaceTotemsAction(PlayerbotAI* botAI) : Action(botAI, "place totems") {}

    bool Execute(Event event) override;
};

/// The bot uses Totemic Recall.
class CastTotemicRecallAction : public CastSpellAction
{
public:
    CastTotemicRecallAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "totemic recall") {}
};

/// The shaman sets down a Strength of Earth Totem.
class CastStrengthOfEarthTotemAction : public CastTotemAction
{
public:
    CastStrengthOfEarthTotemAction(PlayerbotAI* botAI)
        : CastTotemAction(botAI, "strength of earth totem", "strength of earth")
    {
    }
};

/// The shaman sets down a Stoneskin Totem.
class CastStoneskinTotemAction : public CastTotemAction
{
public:
    CastStoneskinTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "stoneskin totem", "stoneskin") {}
};

/// The shaman sets down a Tremor Totem.
class CastTremorTotemAction : public CastTotemAction
{
public:
    CastTremorTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "tremor totem", "") {}
};

/// The shaman sets down a Earthbind Totem.
class CastEarthbindTotemAction : public CastTotemAction
{
public:
    CastEarthbindTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "earthbind totem", "") {}
};

/// Stoneclaw Totem, only without a group.
class CastStoneclawTotemAction : public CastTotemAction
{
public:
    CastStoneclawTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "stoneclaw totem", "") {}
    bool isUseful() override;
};

/// The shaman sets down a Searing Totem.
class CastSearingTotemAction : public CastTotemAction
{
public:
    CastSearingTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "searing totem", "") {}
};

/// Magma Totem, when the enemy is close.
class CastMagmaTotemAction : public CastTotemAction
{
public:
    CastMagmaTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "magma totem", "") {}

    std::string const GetTargetName() override { return "self target"; }
    bool isUseful() override;
};

/// The shaman sets down a Flametongue Totem.
class CastFlametongueTotemAction : public CastTotemAction
{
public:
    CastFlametongueTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "flametongue totem", "flametongue totem") {}
};

/// The shaman sets down a Totem of Wrath.
class CastTotemOfWrathAction : public CastTotemAction
{
public:
    CastTotemOfWrathAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "totem of wrath", "totem of wrath") {}
};

/// The shaman sets down a Frost Resistance Totem.
class CastFrostResistanceTotemAction : public CastTotemAction
{
public:
    CastFrostResistanceTotemAction(PlayerbotAI* botAI)
        : CastTotemAction(botAI, "frost resistance totem", "frost resistance")
    {
    }
};

/// The bot casts Fire Elemental Totem on itself.
class CastFireElementalTotemAction : public CastTotemAction
{
public:
    CastFireElementalTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "fire elemental totem", "") {}

    virtual std::string const GetTargetName() override { return "self target"; }
    virtual bool isUseful() override { return CastTotemAction::isUseful(); }
};

/// Fire Elemental Totem, when the enemy is close.
class CastFireElementalTotemMeleeAction : public CastTotemAction
{
public:
    CastFireElementalTotemMeleeAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "fire elemental totem", "") {}

    virtual std::string const GetTargetName() override { return "self target"; }
    virtual bool isUseful() override
    {
        Unit* target = AI_VALUE(Unit*, "current target");
        if (!target || !bot->IsWithinMeleeRange(target))
        {
            return false;
        }
        return CastTotemAction::isUseful();
    }
};

/// The shaman sets down a Healing Stream Totem.
class CastHealingStreamTotemAction : public CastTotemAction
{
public:
    CastHealingStreamTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "healing stream totem", "") {}
};

/// The shaman sets down a Mana Spring Totem.
class CastManaSpringTotemAction : public CastTotemAction
{
public:
    CastManaSpringTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "mana spring totem", "mana spring") {}
};

/// Cleansing Totem, but not in the place of Mana Tide Totem.
class CastCleansingTotemAction : public CastTotemAction
{
public:
    CastCleansingTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "cleansing totem", "") {}
    virtual bool isUseful();
};

/// The bot casts Mana Tide Totem on itself.
class CastManaTideTotemAction : public CastTotemAction
{
public:
    CastManaTideTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "mana tide totem", "") {}

    std::string const GetTargetName() override { return "self target"; }
};

/// The shaman sets down a Fire Resistance Totem.
class CastFireResistanceTotemAction : public CastTotemAction
{
public:
    CastFireResistanceTotemAction(PlayerbotAI* botAI)
        : CastTotemAction(botAI, "fire resistance totem", "fire resistance")
    {
    }
};

/// The shaman sets down a Grounding Totem.
class CastGroundingTotemAction : public CastTotemAction
{
public:
    CastGroundingTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "grounding totem", "") {}
};

/// The shaman sets down a Wrath of Air Totem.
class CastWrathOfAirTotemAction : public CastTotemAction
{
public:
    CastWrathOfAirTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "wrath of air totem", "wrath of air totem")
    {
    }
};

/// The shaman sets down a Windfury Totem.
class CastWindfuryTotemAction : public CastTotemAction
{
public:
    CastWindfuryTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "windfury totem", "windfury totem") {}
};

/// The shaman sets down a Nature Resistance Totem.
class CastNatureResistanceTotemAction : public CastTotemAction
{
public:
    CastNatureResistanceTotemAction(PlayerbotAI* botAI)
        : CastTotemAction(botAI, "nature resistance totem", "nature resistance")
    {
    }
};

// Set Strategy Assigned Totems

/// Puts the best totem of a kind on the bar of Call of the Elements.
class SetTotemAction : public Action
{
public:
    // Template constructor: infers N (size of the id array) at compile time
    template <size_t N>
    SetTotemAction(PlayerbotAI* botAI, std::string const& totemName, const uint32 (&ids)[N], int actionButtonId)
        : Action(botAI, "set " + totemName), totemSpellIds(ids), totemSpellIdsCount(N), actionButtonId(actionButtonId)
    {
    }

    bool Execute(Event event) override;
    uint32 const* totemSpellIds;
    size_t totemSpellIdsCount;
    int actionButtonId;
};

/// Puts the best Strength of Earth Totem on the bar of Call of the Elements.
class SetStrengthOfEarthTotemAction : public SetTotemAction
{
public:
    SetStrengthOfEarthTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "strength of earth totem", STRENGTH_OF_EARTH_TOTEM, TOTEM_BAR_SLOT_EARTH)
    {
    }
};

/// Puts the best Stoneskin Totem on the bar of Call of the Elements.
class SetStoneskinTotemAction : public SetTotemAction
{
public:
    SetStoneskinTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "stoneskin totem", STONESKIN_TOTEM, TOTEM_BAR_SLOT_EARTH)
    {
    }
};

/// Puts the best Tremor Totem on the bar of Call of the Elements.
class SetTremorTotemAction : public SetTotemAction
{
public:
    SetTremorTotemAction(PlayerbotAI* botAI) : SetTotemAction(botAI, "tremor totem", TREMOR_TOTEM, TOTEM_BAR_SLOT_EARTH)
    {
    }
};

/// Puts the best Earthbind Totem on the bar of Call of the Elements.
class SetEarthbindTotemAction : public SetTotemAction
{
public:
    SetEarthbindTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "earthbind totem", EARTHBIND_TOTEM, TOTEM_BAR_SLOT_EARTH)
    {
    }
};

/// Puts the best Searing Totem on the bar of Call of the Elements.
class SetSearingTotemAction : public SetTotemAction
{
public:
    SetSearingTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "searing totem", SEARING_TOTEM, TOTEM_BAR_SLOT_FIRE)
    {
    }
};

/// Puts the best Magma Totem on the bar of Call of the Elements.
class SetMagmaTotemAction : public SetTotemAction
{
public:
    SetMagmaTotemAction(PlayerbotAI* botAI) : SetTotemAction(botAI, "magma totem", MAGMA_TOTEM, TOTEM_BAR_SLOT_FIRE) {}
};

/// Puts the best Flametongue Totem on the bar of Call of the Elements.
class SetFlametongueTotemAction : public SetTotemAction
{
public:
    SetFlametongueTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "flametongue totem", FLAMETONGUE_TOTEM, TOTEM_BAR_SLOT_FIRE)
    {
    }
};

/// Puts the best Totem of Wrath on the bar of Call of the Elements.
class SetTotemOfWrathAction : public SetTotemAction
{
public:
    SetTotemOfWrathAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "totem of wrath", TOTEM_OF_WRATH, TOTEM_BAR_SLOT_FIRE)
    {
    }
};

/// Puts the best Frost Resistance Totem on the bar of Call of the Elements.
class SetFrostResistanceTotemAction : public SetTotemAction
{
public:
    SetFrostResistanceTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "frost resistance totem", FROST_RESISTANCE_TOTEM, TOTEM_BAR_SLOT_FIRE)
    {
    }
};

/// Puts the best Healing Stream Totem on the bar of Call of the Elements.
class SetHealingStreamTotemAction : public SetTotemAction
{
public:
    SetHealingStreamTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "healing stream totem", HEALING_STREAM_TOTEM, TOTEM_BAR_SLOT_WATER)
    {
    }
};

/// Puts the best Mana Spring Totem on the bar of Call of the Elements.
class SetManaSpringTotemAction : public SetTotemAction
{
public:
    SetManaSpringTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "mana spring totem", MANA_SPRING_TOTEM, TOTEM_BAR_SLOT_WATER)
    {
    }
};

/// Puts the best Cleansing Totem on the bar of Call of the Elements.
class SetCleansingTotemAction : public SetTotemAction
{
public:
    SetCleansingTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "cleansing totem", CLEANSING_TOTEM, TOTEM_BAR_SLOT_WATER)
    {
    }
};

/// Puts the best Fire Resistance Totem on the bar of Call of the Elements.
class SetFireResistanceTotemAction : public SetTotemAction
{
public:
    SetFireResistanceTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "fire resistance totem", FIRE_RESISTANCE_TOTEM, TOTEM_BAR_SLOT_WATER)
    {
    }
};

/// Puts the best Wrath of Air Totem on the bar of Call of the Elements.
class SetWrathOfAirTotemAction : public SetTotemAction
{
public:
    SetWrathOfAirTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "wrath of air totem", WRATH_OF_AIR_TOTEM, TOTEM_BAR_SLOT_AIR)
    {
    }
};

/// Puts the best Windfury Totem on the bar of Call of the Elements.
class SetWindfuryTotemAction : public SetTotemAction
{
public:
    SetWindfuryTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "windfury totem", WINDFURY_TOTEM, TOTEM_BAR_SLOT_AIR)
    {
    }
};

/// Puts the best Nature Resistance Totem on the bar of Call of the Elements.
class SetNatureResistanceTotemAction : public SetTotemAction
{
public:
    SetNatureResistanceTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "nature resistance totem", NATURE_RESISTANCE_TOTEM, TOTEM_BAR_SLOT_AIR)
    {
    }
};

/// Puts the best Grounding Totem on the bar of Call of the Elements.
class SetGroundingTotemAction : public SetTotemAction
{
public:
    SetGroundingTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "grounding totem", GROUNDING_TOTEM, TOTEM_BAR_SLOT_AIR)
    {
    }
};

#endif
