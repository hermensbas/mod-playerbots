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
    /// The trigger for "demon armor".
    DemonArmorTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "demon armor") {}

    /// Yes when it has none.
    bool IsActive() override;
};

/// The demon is not linked to the warlock.
class SoulLinkTrigger : public BuffTrigger
{
public:
    /// The trigger for "soul link".
    SoulLinkTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "soul link") {}
    /// Yes when it is so.
    bool IsActive() override;
};

/// The bot swims without Unending Breath.
class UnendingBreathTrigger : public BuffTrigger
{
public:
    /// The trigger for "unending breath".
    UnendingBreathTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "unending breath", 10 * IN_MILLISECONDS) {}
    /// Yes when it is so.
    bool IsActive() override;
};

/// The group swims, and a member does not have Unending Breath.
class UnendingBreathOnPartyTrigger : public BuffOnPartyTrigger
{
public:
    /// The trigger for "unending breath".
    UnendingBreathOnPartyTrigger(PlayerbotAI* botAI) : BuffOnPartyTrigger(botAI, "unending breath", 4 * IN_MILLISECONDS)
    {
    }
    /// Yes when it is so.
    bool IsActive() override;
};

/// The warlock has no soul shard.
class OutOfSoulShardsTrigger : public Trigger
{
public:
    /// The trigger "no soul shard" of a bot.
    OutOfSoulShardsTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no soul shard", 2) {}
    /// Yes when it is so.
    bool IsActive() override;
};

/// A world bot has more than 25 soul shards.
class TooManySoulShardsTrigger : public Trigger
{
public:
    /// The trigger "too many soul shards" of a bot.
    TooManySoulShardsTrigger(PlayerbotAI* botAI) : Trigger(botAI, "too many soul shards") {}
    /// Yes when it is so.
    bool IsActive() override;
};

/// The warlock has a firestone, and nothing on its weapon.
class FirestoneTrigger : public BuffTrigger
{
public:
    /// The trigger for "firestone".
    FirestoneTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "firestone") {}
    /// Yes when both are so.
    bool IsActive() override;
};

/// The warlock has a spellstone, and nothing on its weapon.
class SpellstoneTrigger : public BuffTrigger
{
public:
    /// The trigger for "spellstone".
    SpellstoneTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "spellstone") {}
    /// Yes when both are so.
    bool IsActive() override;
};

/// The warlock has no soulstone, and a soul shard to make one.
class OutOfSoulstoneTrigger : public Trigger
{
public:
    /// The trigger "no soulstone" of a bot.
    OutOfSoulstoneTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no soulstone") {}
    /// Yes when both are so.
    bool IsActive() override;
};

/// The warlock has a soulstone that is ready.
class SoulstoneTrigger : public Trigger
{
public:
    /// The trigger "soulstone" of a bot.
    SoulstoneTrigger(PlayerbotAI* botAI) : Trigger(botAI, "soulstone") {}

    /// Yes when it is so.
    bool IsActive() override;
};

/// The warlock does not have this item, and a soul shard to make one.
class WarlockConjuredItemTrigger : public ItemCountTrigger
{
public:
    /// `item`: which item, by its name or kind.
    WarlockConjuredItemTrigger(PlayerbotAI* botAI, std::string const item) : ItemCountTrigger(botAI, item, 1) {}
    /// Yes when both are so.
    bool IsActive() override;
};

/// The warlock can make a spellstone.
class HasSpellstoneTrigger : public WarlockConjuredItemTrigger
{
public:
    /// The trigger "spellstone" of a bot.
    HasSpellstoneTrigger(PlayerbotAI* botAI) : WarlockConjuredItemTrigger(botAI, "spellstone") {}
    /// Yes when it is so.
    bool IsActive() override;
};

/// The warlock can make a firestone.
class HasFirestoneTrigger : public WarlockConjuredItemTrigger
{
public:
    /// The trigger "firestone" of a bot.
    HasFirestoneTrigger(PlayerbotAI* botAI) : WarlockConjuredItemTrigger(botAI, "firestone") {}
    /// Yes when it is so.
    bool IsActive() override;
};

/// The warlock has no healthstone, and a soul shard to make one.
class HasHealthstoneTrigger : public WarlockConjuredItemTrigger
{
public:
    /// The trigger "healthstone" of a bot.
    HasHealthstoneTrigger(PlayerbotAI* botAI) : WarlockConjuredItemTrigger(botAI, "healthstone") {}
};

/// The warlock has another demon than it should.
class WrongPetTrigger : public Trigger
{
public:
    /// The trigger "wrong pet" of a bot.
    WrongPetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "wrong pet") {}
    /// Yes when it is so, and the warlock knows the spell for the right one.
    bool IsActive() override;
};

// CC and Pet Triggers

/// An enemy with the icon for it should be taken out of the fight with Banish.
class BanishTrigger : public RtiCcTrigger
{
public:
    /// The trigger "banish" of a bot.
    BanishTrigger(PlayerbotAI* botAI) : RtiCcTrigger(botAI, "banish") {}
};

/// An enemy with the icon for it should be taken out of the fight with Fear.
class FearTrigger : public RtiCcTrigger
{
public:
    /// The trigger "fear" of a bot.
    FearTrigger(PlayerbotAI* botAI) : RtiCcTrigger(botAI, "fear") {}
};

/// Low health, and the enemy player that attacks the warlock is close.
class FearPvpTrigger : public Trigger
{
public:
    /// The trigger "fear pvp" of a bot.
    FearPvpTrigger(PlayerbotAI* botAI) : Trigger(botAI, "fear pvp") {}
    /// Yes when it is so, and the warlock frightens nobody else yet.
    bool IsActive() override;
};

/// The enemy runs away for three seconds. In a dungeon a creature would bring others back.
class DeathCoilInterruptTrigger : public InterruptSpellTrigger
{
public:
    /// The trigger for "death coil".
    DeathCoilInterruptTrigger(PlayerbotAI* botAI) : InterruptSpellTrigger(botAI, "death coil") {}
    /// Yes when it casts something that this stops.
    bool IsActive() override;
};

INTERRUPT_HEALER_TRIGGER(DeathCoilOnHealerTrigger, "death coil");
INTERRUPT_HEALER_TRIGGER(SpellLockOnHealerTrigger, "spell lock");

/// The enemy casts something that Spell Lock can stop.
class SpellLockInterruptSpellTrigger : public InterruptSpellTrigger
{
public:
    /// The trigger for "spell lock".
    SpellLockInterruptSpellTrigger(PlayerbotAI* botAI) : InterruptSpellTrigger(botAI, "spell lock") {}
};

/// An enemy casts a spell at the bot that Shadow Ward can stop.
class ShadowWardTrigger : public DeflectSpellTrigger
{
public:
    /// The trigger for "shadow ward".
    ShadowWardTrigger(PlayerbotAI* botAI) : DeflectSpellTrigger(botAI, "shadow ward") {}
};

/// The enemy has a buff that Devour Magic takes away.
class DevourMagicPurgeTrigger : public TargetAuraDispelTrigger
{
public:
    /// The trigger for "devour magic".
    DevourMagicPurgeTrigger(PlayerbotAI* botAI) : TargetAuraDispelTrigger(botAI, "devour magic", DISPEL_MAGIC) {}
};

/// A member has bad magic that Devour Magic takes away.
class DevourMagicCleanseTrigger : public PartyMemberNeedCureTrigger
{
public:
    /// The trigger "devour magic" of a bot.
    DevourMagicCleanseTrigger(PlayerbotAI* botAI) : PartyMemberNeedCureTrigger(botAI, "devour magic", DISPEL_MAGIC) {}
};

// DoT/Curse Triggers

/// The enemy has neither Corruption nor Seed of Corruption.
class CorruptionTrigger : public DebuffTrigger
{
public:
    /// The trigger for "corruption".
    CorruptionTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "corruption", 1, true, 0.5f) {}
    /// Yes when both are gone, also when the enemy dies soon.
    bool IsActive() override
    {
        return BuffTrigger::IsActive() && !botAI->HasAura("seed of corruption", GetTarget(), false, true);
    }
};

/// An attacker has neither Corruption nor Seed of Corruption.
class CorruptionOnAttackerTrigger : public DebuffOnAttackerTrigger
{
public:
    /// The trigger for "corruption".
    CorruptionOnAttackerTrigger(PlayerbotAI* botAI) : DebuffOnAttackerTrigger(botAI, "corruption", true) {}
    /// Yes when both are gone, also when the attacker dies soon.
    bool IsActive() override
    {
        return BuffTrigger::IsActive() && !botAI->HasAura("seed of corruption", GetTarget(), false, true);
    }
};

/// The enemy does not have Immolate.
class ImmolateTrigger : public DebuffTrigger
{
public:
    /// The trigger for "immolate".
    ImmolateTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "immolate", 1, true, 0.5f) {}
    /// Yes when it is gone, also when the enemy dies soon.
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// An attacker does not have Immolate.
class ImmolateOnAttackerTrigger : public DebuffOnAttackerTrigger
{
public:
    /// The trigger for "immolate".
    ImmolateOnAttackerTrigger(PlayerbotAI* botAI) : DebuffOnAttackerTrigger(botAI, "immolate", true) {}
    /// Yes when it is gone, also when the attacker dies soon.
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy does not have Unstable Affliction.
class UnstableAfflictionTrigger : public DebuffTrigger
{
public:
    /// The trigger for "unstable affliction".
    UnstableAfflictionTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "unstable affliction", 1, true, 0.5f) {}
    /// Yes when it is gone, also when the enemy dies soon.
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// An attacker does not have Unstable Affliction.
class UnstableAfflictionOnAttackerTrigger : public DebuffOnAttackerTrigger
{
public:
    /// The trigger for "unstable affliction".
    UnstableAfflictionOnAttackerTrigger(PlayerbotAI* botAI)
        : DebuffOnAttackerTrigger(botAI, "unstable affliction", true)
    {
    }
    /// Yes when it is gone, also when the attacker dies soon.
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy does not have Haunt.
class HauntTrigger : public DebuffTrigger
{
public:
    /// The trigger for "haunt".
    HauntTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "haunt", 1, true, 0) {}
};

/// The enemy does not have Curse of Agony.
class CurseOfAgonyTrigger : public DebuffTrigger
{
public:
    /// The trigger for "curse of agony".
    CurseOfAgonyTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "curse of agony", 1, true, 0.5f) {}
    /// Yes when it is gone, also when the enemy dies soon.
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// From cmangos: the last hits on an enemy, when the bot has only a few shards.
class DrainSoulForShardTrigger : public Trigger
{
public:
    /// The trigger "drain soul for shard" of a bot.
    DrainSoulForShardTrigger(PlayerbotAI* botAI) : Trigger(botAI, "drain soul for shard") {}
    /// Yes below 15% of its health, when the enemy is worth experience.
    bool IsActive() override;
};

/// From cmangos: somebody else gives Curse of the Elements, or the same effect, already. Then the bot takes this one.
class OtherCurseTrigger : public CurseOfAgonyTrigger
{
public:
    /// For one bot.
    OtherCurseTrigger(PlayerbotAI* botAI) : CurseOfAgonyTrigger(botAI) {}
    /// Yes when it is so, and the enemy lives for 15 seconds or longer.
    bool IsActive() override;
};

/// An attacker does not have Curse of Agony.
class CurseOfAgonyOnAttackerTrigger : public DebuffOnAttackerTrigger
{
public:
    /// The trigger for "curse of agony".
    CurseOfAgonyOnAttackerTrigger(PlayerbotAI* botAI) : DebuffOnAttackerTrigger(botAI, "curse of agony", true) {}
    /// Yes when it is gone, also when the attacker dies soon.
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy has no debuff for more magic damage, and lives long enough for it.
class CurseOfTheElementsTrigger : public DebuffTrigger
{
public:
    /// The trigger for "curse of the elements".
    CurseOfTheElementsTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "curse of the elements", 1, true, 0.5f) {}
    /// Yes when both are so.
    bool IsActive() override;
};

/// The enemy does not have Curse of Doom.
class CurseOfDoomTrigger : public DebuffTrigger
{
public:
    /// The trigger for "curse of doom".
    CurseOfDoomTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "curse of doom", 1, true, 0.5f) {}
    /// Yes when it is gone, also when the enemy dies soon.
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy does not have Curse of Exhaustion.
class CurseOfExhaustionTrigger : public DebuffTrigger
{
public:
    /// The trigger for "curse of exhaustion".
    CurseOfExhaustionTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "curse of exhaustion", 1, true, 0.5f) {}
    /// Yes when it is gone, also when the enemy dies soon.
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy does not have Curse of Tongues.
class CurseOfTonguesTrigger : public DebuffTrigger
{
public:
    /// The trigger for "curse of tongues".
    CurseOfTonguesTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "curse of tongues", 1, true, 0.5f) {}
    /// Yes when it is gone, also when the enemy dies soon.
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy has neither Curse of Weakness nor something like it.
class CurseOfWeaknessTrigger : public DebuffTrigger
{
public:
    /// The trigger for "curse of weakness".
    CurseOfWeaknessTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "curse of weakness", 1, true, 0.5f) {}
    /// Yes when none of them is there.
    bool IsActive() override;
};

// Proc/Cooldown Triggers

/// The warlock can take mana from its demon.
class DarkPactTrigger : public Trigger
{
public:
    /// The trigger "dark pact" of a bot.
    DarkPactTrigger(PlayerbotAI* botAI) : Trigger(botAI, "dark pact") {}

    /// Yes when the warlock needs mana.
    bool IsActive() override;
};

/// Many enemies, or the end of a fight with a boss.
class InfernoTrigger : public Trigger
{
public:
    /// The trigger "inferno" of a bot.
    InfernoTrigger(PlayerbotAI* botAI) : Trigger(botAI, "inferno", 5) {}

    /// Yes when it is ready and worth it.
    bool IsActive() override;
};

/// The warlock can use the mana of Life Tap, and has health enough for it.
class LifeTapTrigger : public Trigger
{
public:
    /// The trigger "life tap" of a bot.
    LifeTapTrigger(PlayerbotAI* botAI) : Trigger(botAI, "life tap") {}
    /// Yes when both are so. Without a healer only in a fight and with little mana.
    bool IsActive() override;
};

/// The warlock has the glyph of Life Tap, and its buff ends soon.
class LifeTapGlyphBuffTrigger : public BuffTrigger
{
public:
    /// The trigger for "life tap".
    LifeTapGlyphBuffTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "life tap") {}
    /// Yes when both are so.
    bool IsActive() override;
};

/// The fight is hard enough for Metamorphosis.
class MetamorphosisTrigger : public BoostTrigger
{
public:
    /// The trigger "metamorphosis" of a bot.
    MetamorphosisTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "metamorphosis") {}
};

/// The demon does not have Demonic Empowerment.
class DemonicEmpowermentTrigger : public BuffTrigger
{
public:
    /// The trigger for "demonic empowerment".
    DemonicEmpowermentTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "demonic empowerment") {}
    /// Yes when it is gone.
    bool IsActive() override;
};

/// The bot has Immolation Aura.
class ImmolationAuraActiveTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "immolation aura".
    ImmolationAuraActiveTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "immolation aura") {}
};

/// The bot has Shadow Trance.
class ShadowTranceTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "shadow trance".
    ShadowTranceTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "shadow trance") {}
};

/// The bot has Backlash.
class BacklashTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "backlash".
    BacklashTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "backlash") {}
};

/// Decimation is on for long enough: Soul Fire is quick now.
class DecimationTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "decimation".
    DecimationTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "decimation") {}
    /// Yes for more than 3 seconds.
    bool IsActive() override;
};

/// The bot has Molten Core.
class MoltenCoreTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "molten core".
    MoltenCoreTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "molten core") {}
};

/// The bot does not have Metamorphosis.
class MetamorphosisNotActiveTrigger : public HasNoAuraTrigger
{
public:
    /// The trigger for "metamorphosis".
    MetamorphosisNotActiveTrigger(PlayerbotAI* botAI) : HasNoAuraTrigger(botAI, "metamorphosis") {}
};

/// Both: "enemy too close for spell" and "metamorphosis not active".
class MetaMeleeEnemyTooCloseForSpellTrigger : public TwoTriggers
{
public:
    /// The trigger "enemy too close for spell" of a bot.
    MetaMeleeEnemyTooCloseForSpellTrigger(PlayerbotAI* botAI)
        : TwoTriggers(botAI, "enemy too close for spell", "metamorphosis not active")
    {
    }
};

/// The demon holds the enemies of a warlock that is alone, and is almost dead.
class HealthFunnelTrigger : public Trigger
{
public:
    /// The trigger "health funnel" of a bot.
    HealthFunnelTrigger(PlayerbotAI* botAI) : Trigger(botAI, "health funnel") {}
    /// Yes when it is so, and the warlock itself has health enough.
    bool IsActive() override;
};

/// The warlock casts Rain of Fire, but too few enemies stand in it.
class RainOfFireChannelCheckTrigger : public Trigger
{
public:
    /// `minEnemies`: from how many on it is worth it.
    RainOfFireChannelCheckTrigger(PlayerbotAI* botAI, uint32 minEnemies = 2)
        : Trigger(botAI, "rain of fire channel check"), minEnemies(minEnemies)
    {
    }

    /// Yes when there are fewer.
    bool IsActive() override;

protected:
    uint32 minEnemies;
    static const std::set<uint32> RAIN_OF_FIRE_SPELL_IDS;
};

#endif
