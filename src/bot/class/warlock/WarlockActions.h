/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WARLOCKACTIONS_H
#define PLAYERBOTS_WARLOCKACTIONS_H

#include "Action.h"
#include "GenericSpellActions.h"
#include "InventoryAction.h"
#include "UseItemAction.h"

class PlayerbotAI;
class Unit;

// Buff and Out of Combat Spells

/// The bot casts Demon Skin on itself.
class CastDemonSkinAction : public CastBuffSpellAction
{
public:
    /// For the spell "demon skin".
    CastDemonSkinAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "demon skin") {}
};

/// The bot casts Demon Armor on itself.
class CastDemonArmorAction : public CastBuffSpellAction
{
public:
    /// For the spell "demon armor".
    CastDemonArmorAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "demon armor") {}
};

/// The bot casts Fel Armor on itself.
class CastFelArmorAction : public CastBuffSpellAction
{
public:
    /// For the spell "fel armor".
    CastFelArmorAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "fel armor") {}
};

/// Soul Link: the demon takes a part of the damage.
class CastSoulLinkAction : public CastBuffSpellAction
{
public:
    /// For the spell "soul link".
    CastSoulLinkAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "soul link", false, 5000) {}
    /// Its target is the value "pet target".
    std::string const GetTargetName() override { return "pet target"; }
};

/// The bot casts Unending Breath on itself.
class CastUnendingBreathAction : public CastBuffSpellAction
{
public:
    /// For the spell "unending breath".
    CastUnendingBreathAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "unending breath") {}
};

/// The bot puts Unending Breath on a member that does not have it.
class CastUnendingBreathOnPartyAction : public BuffOnPartyAction
{
public:
    /// For the spell "unending breath".
    CastUnendingBreathOnPartyAction(PlayerbotAI* botAI) : BuffOnPartyAction(botAI, "unending breath") {}
};

/// Gives the bot a soul shard, up to six.
class CreateSoulShardAction : public Action
{
public:
    /// The action "create soul shard" of a bot.
    CreateSoulShardAction(PlayerbotAI* botAI) : Action(botAI, "create soul shard") {}
    /// Puts one in its bags.
    bool Execute(Event event) override;
    /// Yes with fewer than six and the cheat "item".
    bool isUseful() override;
};

/// Destroys a soul shard, when there are too many.
class DestroySoulShardAction : public InventoryAction
{
public:
    /// The action "destroy soul shard" of a bot.
    DestroySoulShardAction(PlayerbotAI* botAI) : InventoryAction(botAI, "destroy soul shard") {}

    /// Destroys the first one that it finds.
    bool Execute(Event event) override;
};

/// The bot makes a healthstone.
class CastCreateHealthstoneAction : public CastBuffSpellAction
{
public:
    /// For the spell "create healthstone".
    CastCreateHealthstoneAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "create healthstone") {}
};

/// The warlock makes the best firestone it knows.
class CastCreateFirestoneAction : public CastBuffSpellAction
{
public:
    /// For the spell "create firestone".
    CastCreateFirestoneAction(PlayerbotAI* botAI);
    /// Makes it.
    bool Execute(Event event) override;
    /// Yes when it knows one of the spells.
    bool isUseful() override;

private:
    static const std::vector<uint32> firestoneSpellIds;
};

/// The bot makes a spellstone.
class CastCreateSpellstoneAction : public CastBuffSpellAction
{
public:
    /// For the spell "create spellstone".
    CastCreateSpellstoneAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "create spellstone") {}
};

/// The warlock makes a soulstone, when it has none.
class CastCreateSoulstoneAction : public CastBuffSpellAction
{
public:
    /// For the spell "create soulstone".
    CastCreateSoulstoneAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "create soulstone") {}
    /// Yes when it can make one and has room for it.
    bool isUseful() override;
};

/// The warlock puts a spellstone or a firestone on its weapon.
class UseWeaponStoneAction : public UseItemAction
{
public:
    /// The action with this name.
    UseWeaponStoneAction(PlayerbotAI* botAI, std::string const name) : UseItemAction(botAI, name) {}

    /// Always.
    bool isUseful() override { return true; }
    /// Puts it on the weapon in the main hand.
    bool Execute(Event event) override;

    /// The stone with this name in the bags, or nullptr.
    static Item* FindStone(PlayerbotAI* botAI, std::string const& name);
};

/// The base for giving a soulstone. Not when the player chose somebody.
class UseSoulstoneAction : public UseSpellItemAction
{
public:
    /// For the spell "soulstone".
    UseSoulstoneAction(PlayerbotAI* botAI) : UseSpellItemAction(botAI, "soulstone") {}

    /// Not while the player chose somebody ("revive target").
    bool isUseful() override;
};

/// For the members that the player chose.
class UseSoulstoneTargetAction : public UseSpellItemAction
{
public:
    /// For the spell "soulstone".
    UseSoulstoneTargetAction(PlayerbotAI* botAI) : UseSpellItemAction(botAI, "soulstone") {}

    /// Yes when there is one without a soulstone.
    bool isUseful() override { return FindTarget() && UseSpellItemAction::isUseful(); }
    /// Uses it on them.
    bool Execute(Event event) override;

private:
    /// The first one near the bot without a soulstone, or nullptr.
    Player* FindTarget();
};

/// The warlock uses its soulstone on itself.
class UseSoulstoneSelfAction : public UseSoulstoneAction
{
public:
    /// For one bot.
    UseSoulstoneSelfAction(PlayerbotAI* botAI) : UseSoulstoneAction(botAI) {}
    /// Yes when it has none on itself.
    bool isUseful() override;
    /// Uses it.
    bool Execute(Event event) override;
};

/// The warlock gives its soulstone to its player.
class UseSoulstoneMasterAction : public UseSoulstoneAction
{
public:
    /// For one bot.
    UseSoulstoneMasterAction(PlayerbotAI* botAI) : UseSoulstoneAction(botAI) {}
    /// Uses it on them, when no other warlock does it now.
    bool Execute(Event event) override;
};

/// The warlock gives its soulstone to a tank.
class UseSoulstoneTankAction : public UseSoulstoneAction
{
public:
    /// For one bot.
    UseSoulstoneTankAction(PlayerbotAI* botAI) : UseSoulstoneAction(botAI) {}
    /// The main tank first, then another one. Not when another warlock does it now.
    bool Execute(Event event) override;
};

/// The warlock gives its soulstone to a healer.
class UseSoulstoneHealerAction : public UseSoulstoneAction
{
public:
    /// For one bot.
    UseSoulstoneHealerAction(PlayerbotAI* botAI) : UseSoulstoneAction(botAI) {}
    /// Uses it on the first one without it. Not when another warlock does it now.
    bool Execute(Event event) override;
};

// Summoning Spells

/// Health Funnel heals the demon.
class CastHealthFunnelAction : public CastSpellAction
{
public:
    /// For the spell "health funnel".
    CastHealthFunnelAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "health funnel") {}
    /// Its target is the value "pet target".
    std::string const GetTargetName() override { return "pet target"; }
};

/// The bot calls its voidwalker.
class CastSummonVoidwalkerAction : public CastBuffSpellAction
{
public:
    /// For the spell "summon voidwalker".
    CastSummonVoidwalkerAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "summon voidwalker") {}
};

/// The bot calls its felguard.
class CastSummonFelguardAction : public CastBuffSpellAction
{
public:
    /// For the spell "summon felguard".
    CastSummonFelguardAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "summon felguard") {}
};

/// The bot calls its felhunter.
class CastSummonFelhunterAction : public CastBuffSpellAction
{
public:
    /// For the spell "summon felhunter".
    CastSummonFelhunterAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "summon felhunter") {}
};

/// The bot calls its imp.
class CastSummonImpAction : public CastBuffSpellAction
{
public:
    /// For the spell "summon imp".
    CastSummonImpAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "summon imp") {}
};

/// The bot calls its succubus.
class CastSummonSuccubusAction : public CastBuffSpellAction
{
public:
    /// For the spell "summon succubus".
    CastSummonSuccubusAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "summon succubus") {}
};
/// The bot casts Fel Domination on itself.
class CastFelDominationAction : public CastBuffSpellAction
{
public:
    /// For the spell "fel domination".
    CastFelDominationAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "fel domination") {}
};

// CC and Pet Spells

/// Banish on a demon or an elemental that should be out of the fight.
class CastBanishOnCcAction : public CastCrowdControlSpellAction
{
public:
    /// For the spell "banish".
    CastBanishOnCcAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "banish") {}
    /// Its target is the value "rti cc target".
    Value<Unit*>* GetTargetValue() override;
    /// Yes when it is one.
    bool isPossible() override;
};

/// Fear on the enemy with the icon for it. Not on undead and machines.
class CastFearOnCcAction : public CastCrowdControlSpellAction
{
public:
    /// For the spell "fear".
    CastFearOnCcAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "fear") {}
    /// Its target is the value "rti cc target".
    Value<Unit*>* GetTargetValue() override;
    /// Yes when it works on this kind of enemy.
    bool isPossible() override;
};

/// Fear on the enemy.
class CastFearAction : public CastAuraSpellAction
{
public:
    /// For the spell "fear".
    CastFearAction(PlayerbotAI* botAI) : CastAuraSpellAction(botAI, "fear", true) {}
};

SNARE_ACTION(CastDeathCoilSnareAction, "death coil");
SNARE_ACTION(CastShadowfurySnareAction, "shadowfury");
ENEMY_HEALER_ACTION(CastDeathCoilOnHealerAction, "death coil");
ENEMY_HEALER_ACTION(CastSpellLockOnHealerAction, "spell lock");

/// The bot casts Spell Lock on its enemy.
class CastSpellLockAction : public CastSpellAction
{
public:
    /// For the spell "spell lock".
    CastSpellLockAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "spell lock") {}
};

/// The felhunter takes a buff away from the enemy.
class CastDevourMagicPurgeAction : public CastSpellAction
{
public:
    /// For the spell "devour magic".
    CastDevourMagicPurgeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "devour magic") {}

    /// Its target is the value "current target".
    std::string const GetTargetName() override { return "current target"; }
};

/// The felhunter takes bad magic away from a member.
class CastDevourMagicCleanseAction : public CurePartyMemberAction
{
public:
    /// The action "devour magic" of a bot.
    CastDevourMagicCleanseAction(PlayerbotAI* botAI) : CurePartyMemberAction(botAI, "devour magic", DISPEL_MAGIC) {}
    /// Its name: "cleanse magic on party".
    std::string const getName() override { return "cleanse magic on party"; }
};

// Utility Spells

/// The bot casts Shadow Ward on itself.
class CastShadowWardAction : public CastBuffSpellAction
{
public:
    /// For the spell "shadow ward".
    CastShadowWardAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "shadow ward") {}
};

/// Soulshatter lowers the threat. Not for a tank, and not against players.
class CastSoulshatterAction : public CastSpellAction
{
public:
    /// For the spell "soulshatter".
    CastSoulshatterAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "soulshatter") {}
    /// Not for a tank, and not against a player.
    bool isUseful() override;
};

/// The mana of the pet instead of the health of the bot.
class CastDarkPactAction : public CastSpellAction
{
public:
    /// For the spell "dark pact".
    CastDarkPactAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "dark pact") {}

    /// The core refuses it on anybody but a demon.
    std::string const GetTargetName() override { return "pet target"; }
    /// Yes when the pet has more than 30% of its mana.
    bool isUseful() override;
};

/// The infernal takes the place of the demon for one minute.
class CastInfernoAction : public CastSpellAction
{
public:
    /// For the spell "inferno".
    CastInfernoAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "inferno") {}

    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// Life Tap changes health to mana, when there is health enough.
class CastLifeTapAction : public CastSpellAction
{
public:
    /// For the spell "life tap".
    CastLifeTapAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "life tap") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes above the value LowHealth.
    bool isUseful() override;
};

/// The bot casts Demon Charge on its enemy.
class DemonChargeAction : public CastSpellAction
{
public:
    /// For the spell "demon charge".
    DemonChargeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "demon charge") {}
};

// Cooldown Spells

/// The bot casts Metamorphosis on itself.
class CastMetamorphosisAction : public CastBuffSpellAction
{
public:
    /// For the spell "metamorphosis".
    CastMetamorphosisAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "metamorphosis") {}
};

/// Demonic Empowerment for the demon.
class CastDemonicEmpowermentAction : public CastBuffSpellAction
{
public:
    /// For the spell "demonic empowerment".
    CastDemonicEmpowermentAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "demonic empowerment") {}
    /// Its target is the value "pet target".
    std::string const GetTargetName() override { return "pet target"; }
};

// DoT/Curse Spells

/// Corruption, when the enemy has no Seed of Corruption.
class CastCorruptionAction : public CastDebuffSpellAction
{
public:
    /// For the spell "corruption".
    CastCorruptionAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "corruption", true) {}
    /// Yes when neither of them is there.
    bool isUseful() override
    {
        // Bypass TTL check and prevent casting if Seed of Corruption is present
        return CastAuraSpellAction::isUseful() && !botAI->HasAura("seed of corruption", GetTarget(), false, true);
    }
};

/// Corruption on an attacker without it, and without Seed of Corruption.
class CastCorruptionOnAttackerAction : public CastDebuffSpellOnAttackerAction
{
public:
    /// For the spell "corruption".
    CastCorruptionOnAttackerAction(PlayerbotAI* botAI) : CastDebuffSpellOnAttackerAction(botAI, "corruption", true) {}
    /// Yes when neither of them is there.
    bool isUseful() override
    {
        // Bypass TTL check and prevent casting if Seed of Corruption is present
        return CastAuraSpellAction::isUseful() && !botAI->HasAura("seed of corruption", GetTarget(), false, true);
    }
};

/// The bot puts Immolate on its enemy.
class CastImmolateAction : public CastDebuffSpellAction
{
public:
    /// For the spell "immolate".
    CastImmolateAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "immolate", true) {}
    /// Yes when the enemy does not have it, also when it dies soon.
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

/// The bot puts Immolate on an attacker that does not have it.
class CastImmolateOnAttackerAction : public CastDebuffSpellOnAttackerAction
{
public:
    /// For the spell "immolate".
    CastImmolateOnAttackerAction(PlayerbotAI* botAI) : CastDebuffSpellOnAttackerAction(botAI, "immolate", true) {}
    /// Yes when the attacker does not have it, also when it dies soon.
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

/// The bot puts Unstable Affliction on its enemy.
class CastUnstableAfflictionAction : public CastDebuffSpellAction
{
public:
    /// For the spell "unstable affliction".
    CastUnstableAfflictionAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "unstable affliction", true) {}
    /// Yes when the enemy does not have it, also when it dies soon.
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

/// The bot puts Unstable Affliction on an attacker that does not have it.
class CastUnstableAfflictionOnAttackerAction : public CastDebuffSpellOnAttackerAction
{
public:
    /// For the spell "unstable affliction".
    CastUnstableAfflictionOnAttackerAction(PlayerbotAI* botAI)
        : CastDebuffSpellOnAttackerAction(botAI, "unstable affliction", true)
    {
    }
    /// Yes when the attacker does not have it, also when it dies soon.
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

/// The bot puts Curse of Agony on its enemy.
class CastCurseOfAgonyAction : public CastDebuffSpellAction
{
public:
    /// For the spell "curse of agony".
    CastCurseOfAgonyAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "curse of agony", true) {}
    /// Yes when the enemy does not have it, also when it dies soon.
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

/// The bot puts Curse of Agony on an attacker that does not have it.
class CastCurseOfAgonyOnAttackerAction : public CastDebuffSpellOnAttackerAction
{
public:
    /// For the spell "curse of agony".
    CastCurseOfAgonyOnAttackerAction(PlayerbotAI* botAI)
        : CastDebuffSpellOnAttackerAction(botAI, "curse of agony", true)
    {
    }
    /// Yes when the attacker does not have it, also when it dies soon.
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

/// The bot puts Curse of the Elements on its enemy.
class CastCurseOfTheElementsAction : public CastDebuffSpellAction
{
public:
    /// For the spell "curse of the elements".
    CastCurseOfTheElementsAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "curse of the elements", true) {}
    /// Yes when the enemy does not have it, also when it dies soon.
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

/// The bot puts Curse of Doom on its enemy.
class CastCurseOfDoomAction : public CastDebuffSpellAction
{
public:
    /// For the spell "curse of doom".
    CastCurseOfDoomAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "curse of doom", true, 0) {}
    /// Yes when the enemy does not have it, also when it dies soon.
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

/// The bot puts Curse of Exhaustion on its enemy.
class CastCurseOfExhaustionAction : public CastDebuffSpellAction
{
public:
    /// For the spell "curse of exhaustion".
    CastCurseOfExhaustionAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "curse of exhaustion") {}
    /// Yes when the enemy does not have it, also when it dies soon.
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

/// The bot puts Curse of Tongues on its enemy.
class CastCurseOfTonguesAction : public CastDebuffSpellAction
{
public:
    /// For the spell "curse of tongues".
    CastCurseOfTonguesAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "curse of tongues") {}
    /// Yes when the enemy does not have it, also when it dies soon.
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

/// The bot puts Curse of Weakness on its enemy.
class CastCurseOfWeaknessAction : public CastDebuffSpellAction
{
public:
    /// For the spell "curse of weakness".
    CastCurseOfWeaknessAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "curse of weakness") {}
    /// Yes when the enemy does not have it, also when it dies soon.
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
};

// Damage Spells

/// The bot casts Shadow Bolt on its enemy.
class CastShadowBoltAction : public CastSpellAction
{
public:
    /// For the spell "shadow bolt".
    CastShadowBoltAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "shadow bolt") {}
};

/// Drain Soul, until the warlock has 26 soul shards.
class CastDrainSoulAction : public CastSpellAction
{
public:
    /// For the spell "drain soul".
    CastDrainSoulAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "drain soul") {}

    /// Yes when it has fewer.
    bool isUseful() override;
};

SPELL_ACTION(CastWarlockDeathCoilAction, "death coil");

/// Howl of Terror, when an enemy is close.
class CastHowlOfTerrorAction : public CastSpellAction
{
public:
    /// For the spell "howl of terror".
    CastHowlOfTerrorAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "howl of terror") {}
    /// Yes within 10 yards.
    bool isUseful() override;
};

/// The bot casts Drain Life on its enemy.
class CastDrainLifeAction : public CastSpellAction
{
public:
    /// For the spell "drain life".
    CastDrainLifeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "drain life") {}
};

/// The Voidwalker gives a part of its health for a shield around its master. A pet never casts it on its own.
class CastSacrificeAction : public CastSpellAction
{
public:
    /// For the spell "sacrifice".
    CastSacrificeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "sacrifice") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Lets the pet cast it.
    bool Execute(Event event) override;
    /// Yes when the pet knows it and it is ready.
    bool isPossible() override;
    /// Yes when the shield is not there yet.
    bool isUseful() override;
};

/// The bot casts Conflagrate on its enemy.
class CastConflagrateAction : public CastSpellAction
{
public:
    /// For the spell "conflagrate".
    CastConflagrateAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "conflagrate") {}
};

/// The bot casts Incinerate on its enemy.
class CastIncinerateAction : public CastSpellAction
{
public:
    /// For the spell "incinerate".
    CastIncinerateAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "incinerate") {}
};

/// The bot casts Haunt on its enemy.
class CastHauntAction : public CastSpellAction
{
public:
    /// For the spell "haunt".
    CastHauntAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "haunt") {}
};

/// The bot casts Soul Fire on its enemy.
class CastSoulFireAction : public CastSpellAction
{
public:
    /// For the spell "soul fire".
    CastSoulFireAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "soul fire") {}
};

/// The bot casts Shadowburn on its enemy.
class CastShadowburnAction : public CastSpellAction
{
public:
    /// For the spell "shadowburn".
    CastShadowburnAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "shadowburn") {}
};

/// The bot casts Chaos Bolt on its enemy.
class CastChaosBoltAction : public CastSpellAction
{
public:
    /// For the spell "chaos bolt".
    CastChaosBoltAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "chaos bolt") {}
};

/// The bot casts Searing Pain on its enemy.
class CastSearingPainAction : public CastSpellAction
{
public:
    /// For the spell "searing pain".
    CastSearingPainAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "searing pain") {}
};

// AoE Spells

/// Seed of Corruption on several enemies.
class CastSeedOfCorruptionAction : public CastDebuffSpellAction
{
public:
    /// For the spell "seed of corruption".
    CastSeedOfCorruptionAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "seed of corruption", true, 0) {}
    /// Yes when the enemy does not have it, also when it dies soon.
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// Seed of Corruption on an attacker without it.
class CastSeedOfCorruptionOnAttackerAction : public CastDebuffSpellOnAttackerAction
{
public:
    /// For the spell "seed of corruption".
    CastSeedOfCorruptionOnAttackerAction(PlayerbotAI* botAI)
        : CastDebuffSpellOnAttackerAction(botAI, "seed of corruption", true, 0)
    {
    }
    /// Yes when the attacker does not have it, also when it dies soon.
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// Rain of Fire, until the warlock knows Seed of Corruption.
class CastRainOfFireAction : public CastSpellAction
{
public:
    /// For the spell "rain of fire".
    CastRainOfFireAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "rain of fire") {}
    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
    /// Yes when it does not know the better one.
    bool isUseful() override;
};

/// Shadowflame, when the enemy stands close in front of the warlock.
class CastShadowflameAction : public CastSpellAction
{
public:
    /// For the spell "shadowflame".
    CastShadowflameAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "shadowflame") {}
    /// Yes within 7 yards in front of the warlock.
    bool isUseful() override;
};

/// The bot casts Shadowfury on its enemy.
class CastShadowfuryAction : public CastSpellAction
{
public:
    /// For the spell "shadowfury".
    CastShadowfuryAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "shadowfury") {}
};

/// Immolation Aura, when the warlock is a demon and the enemy is close.
class CastImmolationAuraAction : public CastSpellAction
{
public:
    /// For the spell "immolation aura".
    CastImmolationAuraAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "immolation aura") {}
    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
    /// Yes in this form within 5 yards. Always with "meta melee".
    bool isUseful() override;
};

#endif
