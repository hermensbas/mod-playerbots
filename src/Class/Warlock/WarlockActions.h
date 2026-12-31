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
    CastDemonSkinAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "demon skin") {}
};

/// The bot casts Demon Armor on itself.
class CastDemonArmorAction : public CastBuffSpellAction
{
public:
    CastDemonArmorAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "demon armor") {}
};

/// The bot casts Fel Armor on itself.
class CastFelArmorAction : public CastBuffSpellAction
{
public:
    CastFelArmorAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "fel armor") {}
};

/// Soul Link: the demon takes a part of the damage.
class CastSoulLinkAction : public CastBuffSpellAction
{
public:
    CastSoulLinkAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "soul link", false, 5000) {}
    std::string const GetTargetName() override { return "pet target"; }
};

/// The bot casts Unending Breath on itself.
class CastUnendingBreathAction : public CastBuffSpellAction
{
public:
    CastUnendingBreathAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "unending breath") {}
};

/// The bot puts Unending Breath on a member that does not have it.
class CastUnendingBreathOnPartyAction : public BuffOnPartyAction
{
public:
    CastUnendingBreathOnPartyAction(PlayerbotAI* botAI) : BuffOnPartyAction(botAI, "unending breath") {}
};

/// Gives the bot a soul shard, up to six.
class CreateSoulShardAction : public Action
{
public:
    CreateSoulShardAction(PlayerbotAI* botAI) : Action(botAI, "create soul shard") {}
    bool Execute(Event event) override;
    bool isUseful() override;
};

/// Destroys a soul shard, when there are too many.
class DestroySoulShardAction : public InventoryAction
{
public:
    DestroySoulShardAction(PlayerbotAI* botAI) : InventoryAction(botAI, "destroy soul shard") {}

    bool Execute(Event event) override;
};

/// The bot makes a healthstone.
class CastCreateHealthstoneAction : public CastBuffSpellAction
{
public:
    CastCreateHealthstoneAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "create healthstone") {}
};

/// The warlock makes the best firestone it knows.
class CastCreateFirestoneAction : public CastBuffSpellAction
{
public:
    CastCreateFirestoneAction(PlayerbotAI* botAI);
    bool Execute(Event event) override;
    bool isUseful() override;

private:
    static const std::vector<uint32> firestoneSpellIds;
};

/// The bot makes a spellstone.
class CastCreateSpellstoneAction : public CastBuffSpellAction
{
public:
    CastCreateSpellstoneAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "create spellstone") {}
};

/// The warlock makes a soulstone, when it has none.
class CastCreateSoulstoneAction : public CastBuffSpellAction
{
public:
    CastCreateSoulstoneAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "create soulstone") {}
    bool isUseful() override;
};

/// The warlock puts a spellstone or a firestone on its weapon.
class UseWeaponStoneAction : public UseItemAction
{
public:
    UseWeaponStoneAction(PlayerbotAI* botAI, std::string const name) : UseItemAction(botAI, name) {}

    bool isUseful() override { return true; }
    bool Execute(Event event) override;

    static Item* FindStone(PlayerbotAI* botAI, std::string const& name);
};

/// The base for giving a soulstone. Not when the player chose somebody.
class UseSoulstoneAction : public UseSpellItemAction
{
public:
    UseSoulstoneAction(PlayerbotAI* botAI) : UseSpellItemAction(botAI, "soulstone") {}

    // Not while the player chose somebody ("revive target").
    bool isUseful() override;
};

/// For the members that the player chose.
class UseSoulstoneTargetAction : public UseSpellItemAction
{
public:
    UseSoulstoneTargetAction(PlayerbotAI* botAI) : UseSpellItemAction(botAI, "soulstone") {}

    bool isUseful() override { return FindTarget() && UseSpellItemAction::isUseful(); }
    bool Execute(Event event) override;

private:
    Player* FindTarget();
};

/// The warlock uses its soulstone on itself.
class UseSoulstoneSelfAction : public UseSoulstoneAction
{
public:
    UseSoulstoneSelfAction(PlayerbotAI* botAI) : UseSoulstoneAction(botAI) {}
    bool isUseful() override;
    bool Execute(Event event) override;
};

/// The warlock gives its soulstone to its player.
class UseSoulstoneMasterAction : public UseSoulstoneAction
{
public:
    UseSoulstoneMasterAction(PlayerbotAI* botAI) : UseSoulstoneAction(botAI) {}
    bool Execute(Event event) override;
};

/// The warlock gives its soulstone to a tank.
class UseSoulstoneTankAction : public UseSoulstoneAction
{
public:
    UseSoulstoneTankAction(PlayerbotAI* botAI) : UseSoulstoneAction(botAI) {}
    bool Execute(Event event) override;
};

/// The warlock gives its soulstone to a healer.
class UseSoulstoneHealerAction : public UseSoulstoneAction
{
public:
    UseSoulstoneHealerAction(PlayerbotAI* botAI) : UseSoulstoneAction(botAI) {}
    bool Execute(Event event) override;
};

// Summoning Spells

/// Health Funnel heals the demon.
class CastHealthFunnelAction : public CastSpellAction
{
public:
    CastHealthFunnelAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "health funnel") {}
    std::string const GetTargetName() override { return "pet target"; }
};

/// The bot calls its voidwalker.
class CastSummonVoidwalkerAction : public CastBuffSpellAction
{
public:
    CastSummonVoidwalkerAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "summon voidwalker") {}
};

/// The bot calls its felguard.
class CastSummonFelguardAction : public CastBuffSpellAction
{
public:
    CastSummonFelguardAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "summon felguard") {}
};

/// The bot calls its felhunter.
class CastSummonFelhunterAction : public CastBuffSpellAction
{
public:
    CastSummonFelhunterAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "summon felhunter") {}
};

/// The bot calls its imp.
class CastSummonImpAction : public CastBuffSpellAction
{
public:
    CastSummonImpAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "summon imp") {}
};

/// The bot calls its succubus.
class CastSummonSuccubusAction : public CastBuffSpellAction
{
public:
    CastSummonSuccubusAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "summon succubus") {}
};
/// The bot casts Fel Domination on itself.
class CastFelDominationAction : public CastBuffSpellAction
{
public:
    CastFelDominationAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "fel domination") {}
};

// CC and Pet Spells

/// Banish on a demon or an elemental that should be out of the fight.
class CastBanishOnCcAction : public CastCrowdControlSpellAction
{
public:
    CastBanishOnCcAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "banish") {}
    Value<Unit*>* GetTargetValue() override;
    bool isPossible() override;
};

/// Fear on the enemy with the icon for it. Not on undead and machines.
class CastFearOnCcAction : public CastCrowdControlSpellAction
{
public:
    CastFearOnCcAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "fear") {}
    Value<Unit*>* GetTargetValue() override;
    bool isPossible() override;
};

/// Fear on the enemy.
class CastFearAction : public CastAuraSpellAction
{
public:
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
    CastSpellLockAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "spell lock") {}
};

/// The felhunter takes a buff away from the enemy.
class CastDevourMagicPurgeAction : public CastSpellAction
{
public:
    CastDevourMagicPurgeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "devour magic") {}

    std::string const GetTargetName() override { return "current target"; }
};

/// The felhunter takes bad magic away from a member.
class CastDevourMagicCleanseAction : public CurePartyMemberAction
{
public:
    CastDevourMagicCleanseAction(PlayerbotAI* botAI) : CurePartyMemberAction(botAI, "devour magic", DISPEL_MAGIC) {}
    std::string const getName() override { return "cleanse magic on party"; }
};

// Utility Spells

/// The bot casts Shadow Ward on itself.
class CastShadowWardAction : public CastBuffSpellAction
{
public:
    CastShadowWardAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "shadow ward") {}
};

/// Soulshatter lowers the threat. Not for a tank, and not against players.
class CastSoulshatterAction : public CastSpellAction
{
public:
    CastSoulshatterAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "soulshatter") {}
    bool isUseful() override;
};

/// The mana of the pet instead of the health of the bot.
class CastDarkPactAction : public CastSpellAction
{
public:
    CastDarkPactAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "dark pact") {}

    // The core refuses it on anybody but a demon.
    std::string const GetTargetName() override { return "pet target"; }
    bool isUseful() override;
};

/// The infernal takes the place of the demon for one minute.
class CastInfernoAction : public CastSpellAction
{
public:
    CastInfernoAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "inferno") {}

    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// Life Tap changes health to mana, when there is health enough.
class CastLifeTapAction : public CastSpellAction
{
public:
    CastLifeTapAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "life tap") {}

    std::string const GetTargetName() override { return "self target"; }
    bool isUseful() override;
};

/// The bot casts Demon Charge on its enemy.
class DemonChargeAction : public CastSpellAction
{
public:
    DemonChargeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "demon charge") {}
};

// Cooldown Spells

/// The bot casts Metamorphosis on itself.
class CastMetamorphosisAction : public CastBuffSpellAction
{
public:
    CastMetamorphosisAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "metamorphosis") {}
};

/// Demonic Empowerment for the demon.
class CastDemonicEmpowermentAction : public CastBuffSpellAction
{
public:
    CastDemonicEmpowermentAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "demonic empowerment") {}
    std::string const GetTargetName() override { return "pet target"; }
};

// DoT/Curse Spells

/// Corruption, when the enemy has no Seed of Corruption.
class CastCorruptionAction : public CastDebuffSpellAction
{
public:
    CastCorruptionAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "corruption", true) {}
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
    CastCorruptionOnAttackerAction(PlayerbotAI* botAI) : CastDebuffSpellOnAttackerAction(botAI, "corruption", true) {}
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
    CastImmolateAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "immolate", true) {}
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
    CastImmolateOnAttackerAction(PlayerbotAI* botAI) : CastDebuffSpellOnAttackerAction(botAI, "immolate", true) {}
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
    CastUnstableAfflictionAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "unstable affliction", true) {}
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
    CastUnstableAfflictionOnAttackerAction(PlayerbotAI* botAI)
        : CastDebuffSpellOnAttackerAction(botAI, "unstable affliction", true)
    {
    }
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
    CastCurseOfAgonyAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "curse of agony", true) {}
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
    CastCurseOfAgonyOnAttackerAction(PlayerbotAI* botAI)
        : CastDebuffSpellOnAttackerAction(botAI, "curse of agony", true)
    {
    }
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
    CastCurseOfTheElementsAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "curse of the elements", true) {}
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
    CastCurseOfDoomAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "curse of doom", true, 0) {}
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
    CastCurseOfExhaustionAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "curse of exhaustion") {}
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
    CastCurseOfTonguesAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "curse of tongues") {}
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
    CastCurseOfWeaknessAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "curse of weakness") {}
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
    CastShadowBoltAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "shadow bolt") {}
};

/// Drain Soul, until the warlock has 26 soul shards.
class CastDrainSoulAction : public CastSpellAction
{
public:
    CastDrainSoulAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "drain soul") {}

    bool isUseful() override;
};

SPELL_ACTION(CastWarlockDeathCoilAction, "death coil");

/// Howl of Terror, when an enemy is close.
class CastHowlOfTerrorAction : public CastSpellAction
{
public:
    CastHowlOfTerrorAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "howl of terror") {}
    bool isUseful() override;
};

/// The bot casts Drain Life on its enemy.
class CastDrainLifeAction : public CastSpellAction
{
public:
    CastDrainLifeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "drain life") {}
};

/// The Voidwalker gives a part of its health for a shield around its master. A pet never casts it on its own.
class CastSacrificeAction : public CastSpellAction
{
public:
    CastSacrificeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "sacrifice") {}

    std::string const GetTargetName() override { return "self target"; }
    bool Execute(Event event) override;
    bool isPossible() override;
    bool isUseful() override;
};

/// The bot casts Conflagrate on its enemy.
class CastConflagrateAction : public CastSpellAction
{
public:
    CastConflagrateAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "conflagrate") {}
};

/// The bot casts Incinerate on its enemy.
class CastIncinerateAction : public CastSpellAction
{
public:
    CastIncinerateAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "incinerate") {}
};

/// The bot casts Haunt on its enemy.
class CastHauntAction : public CastSpellAction
{
public:
    CastHauntAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "haunt") {}
};

/// The bot casts Soul Fire on its enemy.
class CastSoulFireAction : public CastSpellAction
{
public:
    CastSoulFireAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "soul fire") {}
};

/// The bot casts Shadowburn on its enemy.
class CastShadowburnAction : public CastSpellAction
{
public:
    CastShadowburnAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "shadowburn") {}
};

/// The bot casts Chaos Bolt on its enemy.
class CastChaosBoltAction : public CastSpellAction
{
public:
    CastChaosBoltAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "chaos bolt") {}
};

/// The bot casts Searing Pain on its enemy.
class CastSearingPainAction : public CastSpellAction
{
public:
    CastSearingPainAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "searing pain") {}
};

// AoE Spells

/// Seed of Corruption on several enemies.
class CastSeedOfCorruptionAction : public CastDebuffSpellAction
{
public:
    CastSeedOfCorruptionAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "seed of corruption", true, 0) {}
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// Seed of Corruption on an attacker without it.
class CastSeedOfCorruptionOnAttackerAction : public CastDebuffSpellOnAttackerAction
{
public:
    CastSeedOfCorruptionOnAttackerAction(PlayerbotAI* botAI)
        : CastDebuffSpellOnAttackerAction(botAI, "seed of corruption", true, 0)
    {
    }
    bool isUseful() override
    {
        // Bypass TTL check
        return CastAuraSpellAction::isUseful();
    }
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// Rain of Fire, until the warlock knows Seed of Corruption.
class CastRainOfFireAction : public CastSpellAction
{
public:
    CastRainOfFireAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "rain of fire") {}
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
    bool isUseful() override;
};

/// Shadowflame, when the enemy stands close in front of the warlock.
class CastShadowflameAction : public CastSpellAction
{
public:
    CastShadowflameAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "shadowflame") {}
    bool isUseful() override;
};

/// The bot casts Shadowfury on its enemy.
class CastShadowfuryAction : public CastSpellAction
{
public:
    CastShadowfuryAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "shadowfury") {}
};

/// Immolation Aura, when the warlock is a demon and the enemy is close.
class CastImmolationAuraAction : public CastSpellAction
{
public:
    CastImmolationAuraAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "immolation aura") {}
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
    bool isUseful() override;
};

#endif
