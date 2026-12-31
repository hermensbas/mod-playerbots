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
    /// For the spell "water shield".
    CastWaterShieldAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "water shield") {}
};

/// The bot casts Lightning Shield on itself.
class CastLightningShieldAction : public CastBuffSpellAction
{
public:
    /// For the spell "lightning shield".
    CastLightningShieldAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "lightning shield") {}
};

/// The bot puts Rockbiter Weapon on the weapon in its main hand.
class CastRockbiterWeaponMainHandAction : public CastEnchantItemMainHandAction
{
public:
    /// For the spell "rockbiter weapon".
    CastRockbiterWeaponMainHandAction(PlayerbotAI* botAI) : CastEnchantItemMainHandAction(botAI, "rockbiter weapon") {}
};

/// The bot puts Flametongue Weapon on the weapon in its main hand.
class CastFlametongueWeaponMainHandAction : public CastEnchantItemMainHandAction
{
public:
    /// For the spell "flametongue weapon".
    CastFlametongueWeaponMainHandAction(PlayerbotAI* botAI) : CastEnchantItemMainHandAction(botAI, "flametongue weapon")
    {
    }
};

/// The bot puts Flametongue Weapon on the weapon in its off hand.
class CastFlametongueWeaponOffHandAction : public CastEnchantItemOffHandAction
{
public:
    /// For the spell "flametongue weapon".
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
    /// For the spell "earthliving weapon".
    CastEarthlivingWeaponMainHandAction(PlayerbotAI* botAI) : CastEnchantItemMainHandAction(botAI, "earthliving weapon")
    {
    }
};

/// The bot puts Windfury Weapon on the weapon in its main hand.
class CastWindfuryWeaponMainHandAction : public CastEnchantItemMainHandAction
{
public:
    /// For the spell "windfury weapon".
    CastWindfuryWeaponMainHandAction(PlayerbotAI* botAI) : CastEnchantItemMainHandAction(botAI, "windfury weapon") {}
};

/// Ancestral Spirit brings a dead member back to life.
class CastAncestralSpiritAction : public ResurrectPartyMemberAction
{
public:
    /// The action "ancestral spirit" of a bot.
    CastAncestralSpiritAction(PlayerbotAI* botAI) : ResurrectPartyMemberAction(botAI, "ancestral spirit") {}
};

/// The bot casts Water Breathing on itself.
class CastWaterBreathingAction : public CastBuffSpellAction
{
public:
    /// For the spell "water breathing".
    CastWaterBreathingAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "water breathing") {}
};

/// The bot casts Water Walking on itself.
class CastWaterWalkingAction : public CastBuffSpellAction
{
public:
    /// For the spell "water walking".
    CastWaterWalkingAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "water walking") {}
};

/// The bot puts Water Breathing on a member that does not have it.
class CastWaterBreathingOnPartyAction : public BuffOnPartyAction
{
public:
    /// For the spell "water breathing".
    CastWaterBreathingOnPartyAction(PlayerbotAI* botAI) : BuffOnPartyAction(botAI, "water breathing") {}
};

/// The bot puts Water Walking on a member that does not have it.
class CastWaterWalkingOnPartyAction : public BuffOnPartyAction
{
public:
    /// For the spell "water walking".
    CastWaterWalkingOnPartyAction(PlayerbotAI* botAI) : BuffOnPartyAction(botAI, "water walking") {}
};

// Boost Actions

/// The bot casts Heroism on itself.
class CastHeroismAction : public CastBuffSpellAction
{
public:
    /// For the spell "heroism".
    CastHeroismAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "heroism") {}
};

/// The bot casts Bloodlust on itself.
class CastBloodlustAction : public CastBuffSpellAction
{
public:
    /// For the spell "bloodlust".
    CastBloodlustAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "bloodlust") {}
};

/// The bot casts Elemental Mastery on itself.
class CastElementalMasteryAction : public CastBuffSpellAction
{
public:
    /// For the spell "elemental mastery".
    CastElementalMasteryAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "elemental mastery") {}
};

/// The bot casts Shamanistic Rage on itself.
class CastShamanisticRageAction : public CastBuffSpellAction
{
public:
    /// For the spell "shamanistic rage".
    CastShamanisticRageAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "shamanistic rage") {}
};

/// The bot uses Feral Spirit.
class CastFeralSpiritAction : public CastSpellAction
{
public:
    /// For the spell "feral spirit".
    CastFeralSpiritAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "feral spirit") {}
};

/// The bot casts Nature's Swiftness on itself.
class CastShamanNaturesSwiftnessAction : public CastBuffSpellAction
{
public:
    /// For the spell "nature's swiftness".
    CastShamanNaturesSwiftnessAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "nature's swiftness") {}
};

/// The bot casts Tidal Force on itself.
class CastTidalForceAction : public CastBuffSpellAction
{
public:
    /// For the spell "tidal force".
    CastTidalForceAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "tidal force") {}
};

/// The spirit wolves of the shaman set it free.
class CastSpiritWalkAction : public Action
{
public:
    /// The action "spirit walk" of a bot.
    CastSpiritWalkAction(PlayerbotAI* botAI) : Action(botAI, "spirit walk") {}

    /// Lets each wolf cast it.
    bool Execute(Event event) override;
};

// CC, Interrupt, and Dispel Actions

/// The bot casts Wind Shear on its enemy.
class CastWindShearAction : public CastSpellAction
{
public:
    /// For the spell "wind shear".
    CastWindShearAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "wind shear") {}
};

/// The bot uses Wind Shear on a healer of the enemy.
class CastWindShearOnEnemyHealerAction : public CastSpellOnEnemyHealerAction
{
public:
    /// For the spell "wind shear".
    CastWindShearOnEnemyHealerAction(PlayerbotAI* botAI) : CastSpellOnEnemyHealerAction(botAI, "wind shear") {}
};

/// The bot casts Purge on its enemy.
class CastPurgeAction : public CastSpellAction
{
public:
    /// For the spell "purge".
    CastPurgeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "purge") {}
};

/// A second enemy, a humanoid or a beast, is a frog for some time.
class CastHexAction : public CastCrowdControlSpellAction
{
public:
    /// For the spell "hex".
    CastHexAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "hex") {}
    /// Casts it.
    bool Execute(Event event) override;
};

/// Cleanse Spirit takes something bad away from the bot itself.
class CastCleanseSpiritAction : public CastCureSpellAction
{
public:
    /// For the spell "cleanse spirit".
    CastCleanseSpiritAction(PlayerbotAI* botAI) : CastCureSpellAction(botAI, "cleanse spirit") {}
};

/// Cleanse Spirit takes a poison away from a member.
class CastCleanseSpiritPoisonOnPartyAction : public CurePartyMemberAction
{
public:
    /// The action "cleanse spirit" of a bot.
    CastCleanseSpiritPoisonOnPartyAction(PlayerbotAI* botAI)
        : CurePartyMemberAction(botAI, "cleanse spirit", DISPEL_POISON)
    {
    }

    /// Its name: "cleanse spirit poison on party".
    std::string const getName() override { return "cleanse spirit poison on party"; }
};

/// Cleanse Spirit takes a curse away from a member.
class CastCleanseSpiritCurseOnPartyAction : public CurePartyMemberAction
{
public:
    /// The action "cleanse spirit" of a bot.
    CastCleanseSpiritCurseOnPartyAction(PlayerbotAI* botAI)
        : CurePartyMemberAction(botAI, "cleanse spirit", DISPEL_CURSE)
    {
    }

    /// Its name: "cleanse spirit curse on party".
    std::string const getName() override { return "cleanse spirit curse on party"; }
};

/// Cleanse Spirit takes a disease away from a member.
class CastCleanseSpiritDiseaseOnPartyAction : public CurePartyMemberAction
{
public:
    /// The action "cleanse spirit" of a bot.
    CastCleanseSpiritDiseaseOnPartyAction(PlayerbotAI* botAI)
        : CurePartyMemberAction(botAI, "cleanse spirit", DISPEL_DISEASE)
    {
    }

    /// Its name: "cleanse spirit disease on party".
    std::string const getName() override { return "cleanse spirit disease on party"; }
};

/// Cure Toxins takes something bad away from the bot itself.
class CastCureToxinsActionSham : public CastCureSpellAction
{
public:
    /// For the spell "cure toxins".
    CastCureToxinsActionSham(PlayerbotAI* botAI) : CastCureSpellAction(botAI, "cure toxins") {}
};

/// Cure Toxins takes a poison away from a member.
class CastCureToxinsPoisonOnPartyActionSham : public CurePartyMemberAction
{
public:
    /// The action "cure toxins" of a bot.
    CastCureToxinsPoisonOnPartyActionSham(PlayerbotAI* botAI)
        : CurePartyMemberAction(botAI, "cure toxins", DISPEL_POISON)
    {
    }

    /// Its name: "cure toxins poison on party".
    std::string const getName() override { return "cure toxins poison on party"; }
};

/// Cure Toxins takes a disease away from a member.
class CastCureToxinsDiseaseOnPartyActionSham : public CurePartyMemberAction
{
public:
    /// The action "cure toxins" of a bot.
    CastCureToxinsDiseaseOnPartyActionSham(PlayerbotAI* botAI)
        : CurePartyMemberAction(botAI, "cure toxins", DISPEL_DISEASE)
    {
    }

    /// Its name: "cure toxins disease on party".
    std::string const getName() override { return "cure toxins disease on party"; }
};

// Damage and Debuff Actions

/// Fire Nova, when a fire totem stands near the enemy.
class CastFireNovaAction : public CastMeleeSpellAction
{
public:
    /// For the spell "fire nova".
    CastFireNovaAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "fire nova") {}

    /// Yes when the totem is within 8 yards of the enemy.
    bool isUseful() override;
};

/// The bot uses Stormstrike against an enemy near it.
class CastStormstrikeAction : public CastMeleeSpellAction
{
public:
    /// For the spell "stormstrike".
    CastStormstrikeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "stormstrike") {}
};

/// The bot uses Lava Lash against an enemy near it.
class CastLavaLashAction : public CastMeleeSpellAction
{
public:
    /// For the spell "lava lash".
    CastLavaLashAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "lava lash") {}
};

/// Flame Shock, also when the enemy dies soon.
class CastFlameShockAction : public CastDebuffSpellAction
{
public:
    /// For the spell "flame shock".
    CastFlameShockAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "flame shock", true, 6.0f) {}

    /// Yes when the enemy does not have it.
    bool isUseful() override { return CastAuraSpellAction::isUseful(); }
};

/// The bot casts Earth Shock on its enemy.
class CastEarthShockAction : public CastSpellAction
{
public:
    /// For the spell "earth shock".
    CastEarthShockAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "earth shock") {}
};

/// The shaman becomes a wolf. When this takes time, it stands still first.
class CastGhostWolfAction : public CastBuffSpellAction
{
public:
    /// For the spell "ghost wolf".
    CastGhostWolfAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "ghost wolf") {}
    /// Stands still first, when it has to.
    bool Execute(Event event) override;
    /// Yes also while it moves: it stops for it.
    bool isPossible() override;
    /// Yes when it does not ride. In a fight only without a cast time.
    bool isUseful() override;

private:
    /// Does it take time to become a wolf? Not with the talent.
    bool HasCastTime();
};

/// The wolf becomes a shaman again.
class CancelGhostWolfAction : public Action
{
public:
    /// The action "cancel ghost wolf" of a bot.
    CancelGhostWolfAction(PlayerbotAI* botAI) : Action(botAI, "cancel ghost wolf") {}
    /// Ends it.
    bool Execute(Event event) override;
};

/// The bot slows an enemy down with Frost Shock.
class CastFrostShockAction : public CastSnareSpellAction
{
public:
    /// For the spell "frost shock".
    CastFrostShockAction(PlayerbotAI* botAI) : CastSnareSpellAction(botAI, "frost shock") {}
};

/// Chain Lightning on several enemies.
class CastChainLightningAction : public CastSpellAction
{
public:
    /// For the spell "chain lightning".
    CastChainLightningAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "chain lightning") {}

    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// The bot casts Lightning Bolt on its enemy.
class CastLightningBoltAction : public CastSpellAction
{
public:
    /// For the spell "lightning bolt".
    CastLightningBoltAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "lightning bolt") {}
};

inline constexpr uint32 SPELL_GLYPH_OF_THUNDERSTORM = 62132;

/// Thunderstorm, for mana. It may not throw enemies away in a dungeon.
class CastThunderstormAction : public CastKnockbackSpellAction
{
public:
    /// For the spell "thunderstorm".
    CastThunderstormAction(PlayerbotAI* botAI)
        : CastKnockbackSpellAction(botAI, "thunderstorm", SPELL_GLYPH_OF_THUNDERSTORM)
    {
    }
    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes when nobody is near who would fly away, or when the glyph stops that.
    bool isUseful() override;
};

/// Lava Burst, when the enemy has a Flame Shock of the shaman.
class CastLavaBurstAction : public CastSpellAction
{
public:
    /// For the spell "lava burst".
    CastLavaBurstAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "lava burst") {}
    /// Yes when it does: then it is always a critical hit.
    bool isUseful() override;
};

// Healing Actions

/// The bot heals itself with Lesser Healing Wave.
class CastLesserHealingWaveAction : public CastHealingSpellAction
{
public:
    /// For the spell "lesser healing wave".
    CastLesserHealingWaveAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "lesser healing wave") {}
};

/// The bot heals the member that needs it most with Lesser Healing Wave.
class CastLesserHealingWaveOnPartyAction : public HealPartyMemberAction
{
public:
    /// For the spell "lesser healing wave".
    CastLesserHealingWaveOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "lesser healing wave", 25.0f, HealingManaEfficiency::LOW)
    {
    }
};

/// The bot heals itself with Healing Wave.
class CastHealingWaveAction : public CastHealingSpellAction
{
public:
    /// For the spell "healing wave".
    CastHealingWaveAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "healing wave") {}
};

/// The bot heals the member that needs it most with Healing Wave.
class CastHealingWaveOnPartyAction : public HealPartyMemberAction
{
public:
    /// For the spell "healing wave".
    CastHealingWaveOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "healing wave", 50.0f, HealingManaEfficiency::MEDIUM)
    {
    }
};

/// The bot heals the member that needs it most with Chain Heal.
class CastChainHealAction : public HealPartyMemberAction
{
public:
    /// For the spell "chain heal".
    CastChainHealAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "chain heal", 15.0f, HealingManaEfficiency::HIGH)
    {
    }
};

/// The bot heals the member that needs it most with Riptide.
class CastRiptideOnPartyAction : public HealPartyMemberAction
{
public:
    /// For the spell "riptide".
    CastRiptideOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "riptide", 15.0f, HealingManaEfficiency::VERY_HIGH)
    {
    }
};

/// The bot puts Earth Shield on the main tank.
class CastEarthShieldOnMainTankAction : public BuffOnMainTankAction
{
public:
    /// For the spell "earth shield".
    CastEarthShieldOnMainTankAction(PlayerbotAI* botAI) : BuffOnMainTankAction(botAI, "earth shield", false) {}
};

// Totem Spells

/// The base for totems: not when one like it stands there already.
class CastTotemAction : public CastBuffSpellAction
{
public:
    /// `buffName`: the aura that the totem gives, when it has another name.
    CastTotemAction(PlayerbotAI* botAI, std::string const spell, std::string const buffName = "")
        : CastBuffSpellAction(botAI, spell)
    {
        buff = (buffName == "") ? spell : buffName;
    }

    /// Yes when neither the totem nor its aura is there.
    bool isUseful() override;
    /// Before it: "reach party member for totem".
    std::vector<NextAction> getPrerequisites() override { return {NextAction("reach party member for totem")}; }

protected:
    std::string buff;
};

/// Call of the Elements sets four totems at once.
class CastCallOfTheElementsAction : public CastSpellAction
{
public:
    /// For the spell "call of the elements".
    CastCallOfTheElementsAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "call of the elements") {}

    /// Before it: "reach party member for totem".
    std::vector<NextAction> getPrerequisites() override { return {NextAction("reach party member for totem")}; }
};

/// By order of the player: "place totems" (cmangos).
class PlaceTotemsAction : public Action
{
public:
    /// The action "place totems" of a bot.
    PlaceTotemsAction(PlayerbotAI* botAI) : Action(botAI, "place totems") {}

    /// Sets all at once, or the next one that is missing.
    bool Execute(Event event) override;
};

/// The bot uses Totemic Recall.
class CastTotemicRecallAction : public CastSpellAction
{
public:
    /// For the spell "totemic recall".
    CastTotemicRecallAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "totemic recall") {}
};

/// The shaman sets down a Strength of Earth Totem.
class CastStrengthOfEarthTotemAction : public CastTotemAction
{
public:
    /// For the spell "strength of earth totem".
    CastStrengthOfEarthTotemAction(PlayerbotAI* botAI)
        : CastTotemAction(botAI, "strength of earth totem", "strength of earth")
    {
    }
};

/// The shaman sets down a Stoneskin Totem.
class CastStoneskinTotemAction : public CastTotemAction
{
public:
    /// For the spell "stoneskin totem".
    CastStoneskinTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "stoneskin totem", "stoneskin") {}
};

/// The shaman sets down a Tremor Totem.
class CastTremorTotemAction : public CastTotemAction
{
public:
    /// For the spell "tremor totem".
    CastTremorTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "tremor totem", "") {}
};

/// The shaman sets down a Earthbind Totem.
class CastEarthbindTotemAction : public CastTotemAction
{
public:
    /// For the spell "earthbind totem".
    CastEarthbindTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "earthbind totem", "") {}
};

/// Stoneclaw Totem, only without a group.
class CastStoneclawTotemAction : public CastTotemAction
{
public:
    /// For the spell "stoneclaw totem".
    CastStoneclawTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "stoneclaw totem", "") {}
    /// Yes without a group.
    bool isUseful() override;
};

/// The shaman sets down a Searing Totem.
class CastSearingTotemAction : public CastTotemAction
{
public:
    /// For the spell "searing totem".
    CastSearingTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "searing totem", "") {}
};

/// Magma Totem, when the enemy is close.
class CastMagmaTotemAction : public CastTotemAction
{
public:
    /// For the spell "magma totem".
    CastMagmaTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "magma totem", "") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes when the enemy is near enough to strike.
    bool isUseful() override;
};

/// The shaman sets down a Flametongue Totem.
class CastFlametongueTotemAction : public CastTotemAction
{
public:
    /// For the spell "flametongue totem".
    CastFlametongueTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "flametongue totem", "flametongue totem") {}
};

/// The shaman sets down a Totem of Wrath.
class CastTotemOfWrathAction : public CastTotemAction
{
public:
    /// For the spell "totem of wrath".
    CastTotemOfWrathAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "totem of wrath", "totem of wrath") {}
};

/// The shaman sets down a Frost Resistance Totem.
class CastFrostResistanceTotemAction : public CastTotemAction
{
public:
    /// For the spell "frost resistance totem".
    CastFrostResistanceTotemAction(PlayerbotAI* botAI)
        : CastTotemAction(botAI, "frost resistance totem", "frost resistance")
    {
    }
};

/// The bot casts Fire Elemental Totem on itself.
class CastFireElementalTotemAction : public CastTotemAction
{
public:
    /// For the spell "fire elemental totem".
    CastFireElementalTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "fire elemental totem", "") {}

    /// Its target is the value "self target".
    virtual std::string const GetTargetName() override { return "self target"; }
    /// Yes when it does not stand there.
    virtual bool isUseful() override { return CastTotemAction::isUseful(); }
};

/// Fire Elemental Totem, when the enemy is close.
class CastFireElementalTotemMeleeAction : public CastTotemAction
{
public:
    /// For the spell "fire elemental totem".
    CastFireElementalTotemMeleeAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "fire elemental totem", "") {}

    /// Its target is the value "self target".
    virtual std::string const GetTargetName() override { return "self target"; }
    /// Yes when the enemy is near enough to strike.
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
    /// For the spell "healing stream totem".
    CastHealingStreamTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "healing stream totem", "") {}
};

/// The shaman sets down a Mana Spring Totem.
class CastManaSpringTotemAction : public CastTotemAction
{
public:
    /// For the spell "mana spring totem".
    CastManaSpringTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "mana spring totem", "mana spring") {}
};

/// Cleansing Totem, but not in the place of Mana Tide Totem.
class CastCleansingTotemAction : public CastTotemAction
{
public:
    /// For the spell "cleansing totem".
    CastCleansingTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "cleansing totem", "") {}
    /// Yes when neither of them stands there.
    virtual bool isUseful();
};

/// The bot casts Mana Tide Totem on itself.
class CastManaTideTotemAction : public CastTotemAction
{
public:
    /// For the spell "mana tide totem".
    CastManaTideTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "mana tide totem", "") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
};

/// The shaman sets down a Fire Resistance Totem.
class CastFireResistanceTotemAction : public CastTotemAction
{
public:
    /// For the spell "fire resistance totem".
    CastFireResistanceTotemAction(PlayerbotAI* botAI)
        : CastTotemAction(botAI, "fire resistance totem", "fire resistance")
    {
    }
};

/// The shaman sets down a Grounding Totem.
class CastGroundingTotemAction : public CastTotemAction
{
public:
    /// For the spell "grounding totem".
    CastGroundingTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "grounding totem", "") {}
};

/// The shaman sets down a Wrath of Air Totem.
class CastWrathOfAirTotemAction : public CastTotemAction
{
public:
    /// For the spell "wrath of air totem".
    CastWrathOfAirTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "wrath of air totem", "wrath of air totem")
    {
    }
};

/// The shaman sets down a Windfury Totem.
class CastWindfuryTotemAction : public CastTotemAction
{
public:
    /// For the spell "windfury totem".
    CastWindfuryTotemAction(PlayerbotAI* botAI) : CastTotemAction(botAI, "windfury totem", "windfury totem") {}
};

/// The shaman sets down a Nature Resistance Totem.
class CastNatureResistanceTotemAction : public CastTotemAction
{
public:
    /// For the spell "nature resistance totem".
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
    /// Template constructor: infers N (size of the id array) at compile time
    template <size_t N>
    SetTotemAction(PlayerbotAI* botAI, std::string const& totemName, const uint32 (&ids)[N], int actionButtonId)
        : Action(botAI, "set " + totemName), totemSpellIds(ids), totemSpellIdsCount(N), actionButtonId(actionButtonId)
    {
    }

    /// Takes the first one of the list that the shaman knows.
    bool Execute(Event event) override;
    uint32 const* totemSpellIds;
    size_t totemSpellIdsCount;
    int actionButtonId;
};

/// Puts the best Strength of Earth Totem on the bar of Call of the Elements.
class SetStrengthOfEarthTotemAction : public SetTotemAction
{
public:
    /// For the spell "strength of earth totem".
    SetStrengthOfEarthTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "strength of earth totem", STRENGTH_OF_EARTH_TOTEM, TOTEM_BAR_SLOT_EARTH)
    {
    }
};

/// Puts the best Stoneskin Totem on the bar of Call of the Elements.
class SetStoneskinTotemAction : public SetTotemAction
{
public:
    /// For the spell "stoneskin totem".
    SetStoneskinTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "stoneskin totem", STONESKIN_TOTEM, TOTEM_BAR_SLOT_EARTH)
    {
    }
};

/// Puts the best Tremor Totem on the bar of Call of the Elements.
class SetTremorTotemAction : public SetTotemAction
{
public:
    /// For the spell "tremor totem".
    SetTremorTotemAction(PlayerbotAI* botAI) : SetTotemAction(botAI, "tremor totem", TREMOR_TOTEM, TOTEM_BAR_SLOT_EARTH)
    {
    }
};

/// Puts the best Earthbind Totem on the bar of Call of the Elements.
class SetEarthbindTotemAction : public SetTotemAction
{
public:
    /// For the spell "earthbind totem".
    SetEarthbindTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "earthbind totem", EARTHBIND_TOTEM, TOTEM_BAR_SLOT_EARTH)
    {
    }
};

/// Puts the best Searing Totem on the bar of Call of the Elements.
class SetSearingTotemAction : public SetTotemAction
{
public:
    /// For the spell "searing totem".
    SetSearingTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "searing totem", SEARING_TOTEM, TOTEM_BAR_SLOT_FIRE)
    {
    }
};

/// Puts the best Magma Totem on the bar of Call of the Elements.
class SetMagmaTotemAction : public SetTotemAction
{
public:
    /// For the spell "magma totem".
    SetMagmaTotemAction(PlayerbotAI* botAI) : SetTotemAction(botAI, "magma totem", MAGMA_TOTEM, TOTEM_BAR_SLOT_FIRE) {}
};

/// Puts the best Flametongue Totem on the bar of Call of the Elements.
class SetFlametongueTotemAction : public SetTotemAction
{
public:
    /// For the spell "flametongue totem".
    SetFlametongueTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "flametongue totem", FLAMETONGUE_TOTEM, TOTEM_BAR_SLOT_FIRE)
    {
    }
};

/// Puts the best Totem of Wrath on the bar of Call of the Elements.
class SetTotemOfWrathAction : public SetTotemAction
{
public:
    /// For the spell "totem of wrath".
    SetTotemOfWrathAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "totem of wrath", TOTEM_OF_WRATH, TOTEM_BAR_SLOT_FIRE)
    {
    }
};

/// Puts the best Frost Resistance Totem on the bar of Call of the Elements.
class SetFrostResistanceTotemAction : public SetTotemAction
{
public:
    /// For the spell "frost resistance totem".
    SetFrostResistanceTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "frost resistance totem", FROST_RESISTANCE_TOTEM, TOTEM_BAR_SLOT_FIRE)
    {
    }
};

/// Puts the best Healing Stream Totem on the bar of Call of the Elements.
class SetHealingStreamTotemAction : public SetTotemAction
{
public:
    /// For the spell "healing stream totem".
    SetHealingStreamTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "healing stream totem", HEALING_STREAM_TOTEM, TOTEM_BAR_SLOT_WATER)
    {
    }
};

/// Puts the best Mana Spring Totem on the bar of Call of the Elements.
class SetManaSpringTotemAction : public SetTotemAction
{
public:
    /// For the spell "mana spring totem".
    SetManaSpringTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "mana spring totem", MANA_SPRING_TOTEM, TOTEM_BAR_SLOT_WATER)
    {
    }
};

/// Puts the best Cleansing Totem on the bar of Call of the Elements.
class SetCleansingTotemAction : public SetTotemAction
{
public:
    /// For the spell "cleansing totem".
    SetCleansingTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "cleansing totem", CLEANSING_TOTEM, TOTEM_BAR_SLOT_WATER)
    {
    }
};

/// Puts the best Fire Resistance Totem on the bar of Call of the Elements.
class SetFireResistanceTotemAction : public SetTotemAction
{
public:
    /// For the spell "fire resistance totem".
    SetFireResistanceTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "fire resistance totem", FIRE_RESISTANCE_TOTEM, TOTEM_BAR_SLOT_WATER)
    {
    }
};

/// Puts the best Wrath of Air Totem on the bar of Call of the Elements.
class SetWrathOfAirTotemAction : public SetTotemAction
{
public:
    /// For the spell "wrath of air totem".
    SetWrathOfAirTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "wrath of air totem", WRATH_OF_AIR_TOTEM, TOTEM_BAR_SLOT_AIR)
    {
    }
};

/// Puts the best Windfury Totem on the bar of Call of the Elements.
class SetWindfuryTotemAction : public SetTotemAction
{
public:
    /// For the spell "windfury totem".
    SetWindfuryTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "windfury totem", WINDFURY_TOTEM, TOTEM_BAR_SLOT_AIR)
    {
    }
};

/// Puts the best Nature Resistance Totem on the bar of Call of the Elements.
class SetNatureResistanceTotemAction : public SetTotemAction
{
public:
    /// For the spell "nature resistance totem".
    SetNatureResistanceTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "nature resistance totem", NATURE_RESISTANCE_TOTEM, TOTEM_BAR_SLOT_AIR)
    {
    }
};

/// Puts the best Grounding Totem on the bar of Call of the Elements.
class SetGroundingTotemAction : public SetTotemAction
{
public:
    /// For the spell "grounding totem".
    SetGroundingTotemAction(PlayerbotAI* botAI)
        : SetTotemAction(botAI, "grounding totem", GROUNDING_TOTEM, TOTEM_BAR_SLOT_AIR)
    {
    }
};

#endif
