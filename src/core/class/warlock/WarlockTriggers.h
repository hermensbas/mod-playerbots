/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WARLOCKTRIGGERS_H
#define PLAYERBOTS_WARLOCKTRIGGERS_H

#include "CureTriggers.h"
#include "GenericTriggers.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"
#include "RtiTriggers.h"
#include "Trigger.h"
#include <set>

class PlayerbotAI;

// Buff and Out of Combat Triggers

/// The warlock has no armor spell on.
class DemonArmorTrigger : public BuffTrigger
{
public:
    DemonArmorTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "demon armor") {}

    bool IsActive() override;
};

/// The demon is not linked to the warlock.
class SoulLinkTrigger : public BuffTrigger
{
public:
    SoulLinkTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "soul link") {}
    bool IsActive() override;
};

/// The bot swims without Unending Breath.
class UnendingBreathTrigger : public BuffTrigger
{
public:
    UnendingBreathTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "unending breath", 10 * IN_MILLISECONDS) {}
    bool IsActive() override;
};

/// The group swims, and a member does not have Unending Breath.
class UnendingBreathOnPartyTrigger : public BuffOnPartyTrigger
{
public:
    UnendingBreathOnPartyTrigger(PlayerbotAI* botAI) : BuffOnPartyTrigger(botAI, "unending breath", 4 * IN_MILLISECONDS)
    {
    }
    bool IsActive() override;
};

/// The warlock has no soul shard.
class OutOfSoulShardsTrigger : public Trigger
{
public:
    OutOfSoulShardsTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no soul shard", 2) {}
    bool IsActive() override;
};

/// A world bot has more than 25 soul shards.
class TooManySoulShardsTrigger : public Trigger
{
public:
    TooManySoulShardsTrigger(PlayerbotAI* botAI) : Trigger(botAI, "too many soul shards") {}
    bool IsActive() override;
};

/// The warlock has a firestone, and nothing on its weapon.
class FirestoneTrigger : public BuffTrigger
{
public:
    FirestoneTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "firestone") {}
    bool IsActive() override;
};

/// The warlock has a spellstone, and nothing on its weapon.
class SpellstoneTrigger : public BuffTrigger
{
public:
    SpellstoneTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "spellstone") {}
    bool IsActive() override;
};

/// The warlock has no soulstone, and a soul shard to make one.
class OutOfSoulstoneTrigger : public Trigger
{
public:
    OutOfSoulstoneTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no soulstone") {}
    bool IsActive() override;
};

/// The warlock has a soulstone that is ready.
class SoulstoneTrigger : public Trigger
{
public:
    SoulstoneTrigger(PlayerbotAI* botAI) : Trigger(botAI, "soulstone") {}

    bool IsActive() override;
};

/// The warlock does not have this item, and a soul shard to make one.
class WarlockConjuredItemTrigger : public ItemCountTrigger
{
public:
    WarlockConjuredItemTrigger(PlayerbotAI* botAI, std::string const item) : ItemCountTrigger(botAI, item, 1) {}
    bool IsActive() override;
};

/// The warlock can make a spellstone.
class HasSpellstoneTrigger : public WarlockConjuredItemTrigger
{
public:
    HasSpellstoneTrigger(PlayerbotAI* botAI) : WarlockConjuredItemTrigger(botAI, "spellstone") {}
    bool IsActive() override;
};

/// The warlock can make a firestone.
class HasFirestoneTrigger : public WarlockConjuredItemTrigger
{
public:
    HasFirestoneTrigger(PlayerbotAI* botAI) : WarlockConjuredItemTrigger(botAI, "firestone") {}
    bool IsActive() override;
};

/// The warlock has no healthstone, and a soul shard to make one.
class HasHealthstoneTrigger : public WarlockConjuredItemTrigger
{
public:
    HasHealthstoneTrigger(PlayerbotAI* botAI) : WarlockConjuredItemTrigger(botAI, "healthstone") {}
};

/// The warlock has another demon than it should.
class WrongPetTrigger : public Trigger
{
public:
    WrongPetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "wrong pet") {}
    bool IsActive() override;
};

// CC and Pet Triggers

/// An enemy with the icon for it should be taken out of the fight with Banish.
class BanishTrigger : public RtiCcTrigger
{
public:
    BanishTrigger(PlayerbotAI* botAI) : RtiCcTrigger(botAI, "banish") {}
};

/// An enemy with the icon for it should be taken out of the fight with Fear.
class FearTrigger : public RtiCcTrigger
{
public:
    FearTrigger(PlayerbotAI* botAI) : RtiCcTrigger(botAI, "fear") {}
};

/// Low health, and the enemy player that attacks the warlock is close.
class FearPvpTrigger : public Trigger
{
public:
    FearPvpTrigger(PlayerbotAI* botAI) : Trigger(botAI, "fear pvp") {}
    bool IsActive() override;
};

/// The enemy runs away for three seconds. In a dungeon a creature would bring others back.
class DeathCoilInterruptTrigger : public InterruptSpellTrigger
{
public:
    DeathCoilInterruptTrigger(PlayerbotAI* botAI) : InterruptSpellTrigger(botAI, "death coil") {}
    bool IsActive() override;
};

INTERRUPT_HEALER_TRIGGER(DeathCoilOnHealerTrigger, "death coil");
INTERRUPT_HEALER_TRIGGER(SpellLockOnHealerTrigger, "spell lock");

/// The enemy casts something that Spell Lock can stop.
class SpellLockInterruptSpellTrigger : public InterruptSpellTrigger
{
public:
    SpellLockInterruptSpellTrigger(PlayerbotAI* botAI) : InterruptSpellTrigger(botAI, "spell lock") {}
};

/// An enemy casts a spell at the bot that Shadow Ward can stop.
class ShadowWardTrigger : public DeflectSpellTrigger
{
public:
    ShadowWardTrigger(PlayerbotAI* botAI) : DeflectSpellTrigger(botAI, "shadow ward") {}
};

/// The enemy has a buff that Devour Magic takes away.
class DevourMagicPurgeTrigger : public TargetAuraDispelTrigger
{
public:
    DevourMagicPurgeTrigger(PlayerbotAI* botAI) : TargetAuraDispelTrigger(botAI, "devour magic", DISPEL_MAGIC) {}
};

/// A member has bad magic that Devour Magic takes away.
class DevourMagicCleanseTrigger : public PartyMemberNeedCureTrigger
{
public:
    DevourMagicCleanseTrigger(PlayerbotAI* botAI) : PartyMemberNeedCureTrigger(botAI, "devour magic", DISPEL_MAGIC) {}
};

// DoT/Curse Triggers

/// The enemy has neither Corruption nor Seed of Corruption.
class CorruptionTrigger : public DebuffTrigger
{
public:
    CorruptionTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "corruption", 1, true, 0.5f) {}
    bool IsActive() override
    {
        return BuffTrigger::IsActive() && !botAI->HasAura("seed of corruption", GetTarget(), false, true);
    }
};

/// An attacker has neither Corruption nor Seed of Corruption.
class CorruptionOnAttackerTrigger : public DebuffOnAttackerTrigger
{
public:
    CorruptionOnAttackerTrigger(PlayerbotAI* botAI) : DebuffOnAttackerTrigger(botAI, "corruption", true) {}
    bool IsActive() override
    {
        return BuffTrigger::IsActive() && !botAI->HasAura("seed of corruption", GetTarget(), false, true);
    }
};

/// The enemy does not have Immolate.
class ImmolateTrigger : public DebuffTrigger
{
public:
    ImmolateTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "immolate", 1, true, 0.5f) {}
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// An attacker does not have Immolate.
class ImmolateOnAttackerTrigger : public DebuffOnAttackerTrigger
{
public:
    ImmolateOnAttackerTrigger(PlayerbotAI* botAI) : DebuffOnAttackerTrigger(botAI, "immolate", true) {}
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy does not have Unstable Affliction.
class UnstableAfflictionTrigger : public DebuffTrigger
{
public:
    UnstableAfflictionTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "unstable affliction", 1, true, 0.5f) {}
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// An attacker does not have Unstable Affliction.
class UnstableAfflictionOnAttackerTrigger : public DebuffOnAttackerTrigger
{
public:
    UnstableAfflictionOnAttackerTrigger(PlayerbotAI* botAI)
        : DebuffOnAttackerTrigger(botAI, "unstable affliction", true)
    {
    }
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy does not have Haunt.
class HauntTrigger : public DebuffTrigger
{
public:
    HauntTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "haunt", 1, true, 0) {}
};

/// The enemy does not have Curse of Agony.
class CurseOfAgonyTrigger : public DebuffTrigger
{
public:
    CurseOfAgonyTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "curse of agony", 1, true, 0.5f) {}
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// From cmangos: the last hits on an enemy, when the bot has only a few shards.
class DrainSoulForShardTrigger : public Trigger
{
public:
    DrainSoulForShardTrigger(PlayerbotAI* botAI) : Trigger(botAI, "drain soul for shard") {}
    bool IsActive() override;
};

/// From cmangos: somebody else gives Curse of the Elements, or the same effect, already. Then the bot takes this one.
class OtherCurseTrigger : public CurseOfAgonyTrigger
{
public:
    OtherCurseTrigger(PlayerbotAI* botAI) : CurseOfAgonyTrigger(botAI) {}
    bool IsActive() override;
};

/// An attacker does not have Curse of Agony.
class CurseOfAgonyOnAttackerTrigger : public DebuffOnAttackerTrigger
{
public:
    CurseOfAgonyOnAttackerTrigger(PlayerbotAI* botAI) : DebuffOnAttackerTrigger(botAI, "curse of agony", true) {}
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy has no debuff for more magic damage, and lives long enough for it.
class CurseOfTheElementsTrigger : public DebuffTrigger
{
public:
    CurseOfTheElementsTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "curse of the elements", 1, true, 0.5f) {}
    bool IsActive() override;
};

/// The enemy does not have Curse of Doom.
class CurseOfDoomTrigger : public DebuffTrigger
{
public:
    CurseOfDoomTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "curse of doom", 1, true, 0.5f) {}
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy does not have Curse of Exhaustion.
class CurseOfExhaustionTrigger : public DebuffTrigger
{
public:
    CurseOfExhaustionTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "curse of exhaustion", 1, true, 0.5f) {}
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy does not have Curse of Tongues.
class CurseOfTonguesTrigger : public DebuffTrigger
{
public:
    CurseOfTonguesTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "curse of tongues", 1, true, 0.5f) {}
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy has neither Curse of Weakness nor something like it.
class CurseOfWeaknessTrigger : public DebuffTrigger
{
public:
    CurseOfWeaknessTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "curse of weakness", 1, true, 0.5f) {}
    bool IsActive() override;
};

// Proc/Cooldown Triggers

/// The warlock can take mana from its demon.
class DarkPactTrigger : public Trigger
{
public:
    DarkPactTrigger(PlayerbotAI* botAI) : Trigger(botAI, "dark pact") {}

    bool IsActive() override;
};

/// Many enemies, or the end of a fight with a boss.
class InfernoTrigger : public Trigger
{
public:
    InfernoTrigger(PlayerbotAI* botAI) : Trigger(botAI, "inferno", 5) {}

    bool IsActive() override;
};

/// The warlock can use the mana of Life Tap, and has health enough for it.
class LifeTapTrigger : public Trigger
{
public:
    LifeTapTrigger(PlayerbotAI* botAI) : Trigger(botAI, "life tap") {}
    bool IsActive() override;
};

/// The warlock has the glyph of Life Tap, and its buff ends soon.
class LifeTapGlyphBuffTrigger : public BuffTrigger
{
public:
    LifeTapGlyphBuffTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "life tap") {}
    bool IsActive() override;
};

/// The fight is hard enough for Metamorphosis.
class MetamorphosisTrigger : public BoostTrigger
{
public:
    MetamorphosisTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "metamorphosis") {}
};

/// The demon does not have Demonic Empowerment.
class DemonicEmpowermentTrigger : public BuffTrigger
{
public:
    DemonicEmpowermentTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "demonic empowerment") {}
    bool IsActive() override;
};

/// The bot has Immolation Aura.
class ImmolationAuraActiveTrigger : public HasAuraTrigger
{
public:
    ImmolationAuraActiveTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "immolation aura") {}
};

/// The bot has Shadow Trance.
class ShadowTranceTrigger : public HasAuraTrigger
{
public:
    ShadowTranceTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "shadow trance") {}
};

/// The bot has Backlash.
class BacklashTrigger : public HasAuraTrigger
{
public:
    BacklashTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "backlash") {}
};

/// Decimation is on for long enough: Soul Fire is quick now.
class DecimationTrigger : public HasAuraTrigger
{
public:
    DecimationTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "decimation") {}
    bool IsActive() override;
};

/// The bot has Molten Core.
class MoltenCoreTrigger : public HasAuraTrigger
{
public:
    MoltenCoreTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "molten core") {}
};

/// The bot does not have Metamorphosis.
class MetamorphosisNotActiveTrigger : public HasNoAuraTrigger
{
public:
    MetamorphosisNotActiveTrigger(PlayerbotAI* botAI) : HasNoAuraTrigger(botAI, "metamorphosis") {}
};

/// Both: "enemy too close for spell" and "metamorphosis not active".
class MetaMeleeEnemyTooCloseForSpellTrigger : public TwoTriggers
{
public:
    MetaMeleeEnemyTooCloseForSpellTrigger(PlayerbotAI* botAI)
        : TwoTriggers(botAI, "enemy too close for spell", "metamorphosis not active")
    {
    }
};

/// The demon holds the enemies of a warlock that is alone, and is almost dead.
class HealthFunnelTrigger : public Trigger
{
public:
    HealthFunnelTrigger(PlayerbotAI* botAI) : Trigger(botAI, "health funnel") {}
    bool IsActive() override;
};

/// The warlock casts Rain of Fire, but too few enemies stand in it.
class RainOfFireChannelCheckTrigger : public Trigger
{
public:
    RainOfFireChannelCheckTrigger(PlayerbotAI* botAI, uint32 minEnemies = 2)
        : Trigger(botAI, "rain of fire channel check"), minEnemies(minEnemies)
    {
    }

    bool IsActive() override;

protected:
    uint32 minEnemies;
    static const std::set<uint32> RAIN_OF_FIRE_SPELL_IDS;
};

#endif
