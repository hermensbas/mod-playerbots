/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_MAGETRIGGERS_H
#define PLAYERBOTS_MAGETRIGGERS_H

#include "CureTriggers.h"
#include "GenericTriggers.h"
#include "Playerbots.h"
#include "SharedDefines.h"
#include "Trigger.h"
#include <unordered_set>

// Buff and Out of Combat Triggers

/// A member does not have Arcane Intellect.
class ArcaneIntellectOnPartyTrigger : public BuffOnPartyTrigger
{
public:
    /// The trigger for "arcane intellect".
    ArcaneIntellectOnPartyTrigger(PlayerbotAI* botAI)
        : BuffOnPartyTrigger(botAI, "arcane intellect", 8 * IN_MILLISECONDS)
    {
    }
};

/// The bot has neither Arcane Intellect nor Arcane Brilliance.
class ArcaneIntellectTrigger : public BuffTrigger
{
public:
    /// The trigger for "arcane intellect".
    ArcaneIntellectTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "arcane intellect", 8 * IN_MILLISECONDS) {}
    /// Yes when both are gone.
    bool IsActive() override;
};

/// The mage has no armor spell on.
class MageArmorTrigger : public BuffTrigger
{
public:
    /// The trigger for "mage armor".
    MageArmorTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "mage armor", 10 * IN_MILLISECONDS) {}
    /// Yes when it has none.
    bool IsActive() override;
};

/// The mage has no armor spell on.
class MoltenArmorTrigger : public BuffTrigger
{
public:
    /// The trigger for "molten armor".
    MoltenArmorTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "molten armor", 10 * IN_MILLISECONDS) {}
    /// Yes when it has none.
    bool IsActive() override;
};

/// The mage has not given Focus Magic to anybody.
class NoFocusMagicTrigger : public Trigger
{
public:
    /// The trigger "no focus magic" of a bot.
    NoFocusMagicTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no focus magic") {}
    /// Yes in a group, when nobody has it from this mage.
    bool IsActive() override;
};

/// The mage has no mana gem.
class NoManaGemTrigger : public Trigger
{
public:
    /// The trigger "no mana gem" of a bot.
    NoManaGemTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no mana gem") {}
    /// Yes when there is none in its bags.
    bool IsActive() override;
};

/// From cmangos: the mage is rooted or stunned.
class BlinkTrigger : public Trigger
{
public:
    /// The trigger "blink" of a bot.
    BlinkTrigger(PlayerbotAI* botAI) : Trigger(botAI, "blink", 2) {}
    /// Yes for both.
    bool IsActive() override { return bot->HasRootAura() || bot->HasStunAura(); }
};

/// An enemy casts a spell at the bot that Fire Ward can stop.
class FireWardTrigger : public DeflectSpellTrigger
{
public:
    /// The trigger for "fire ward".
    FireWardTrigger(PlayerbotAI* botAI) : DeflectSpellTrigger(botAI, "fire ward") {}
};

/// An enemy casts a spell at the bot that Frost Ward can stop.
class FrostWardTrigger : public DeflectSpellTrigger
{
public:
    /// The trigger for "frost ward".
    FrostWardTrigger(PlayerbotAI* botAI) : DeflectSpellTrigger(botAI, "frost ward") {}
};

// Proc and Boost Triggers

/// The bot has Hot Streak.
class HotStreakTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "hot streak".
    HotStreakTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "hot streak") {}
};

/// The bot has Firestarter.
class FirestarterTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "firestarter".
    FirestarterTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "firestarter") {}
};

/// The bot has Missile Barrage.
class MissileBarrageTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "missile barrage".
    MissileBarrageTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "missile barrage") {}
};

/// The mage has four stacks of Arcane Blast.
class ArcaneBlastStackTrigger : public HasAuraStackTrigger
{
public:
    /// The trigger for "arcane blast".
    ArcaneBlastStackTrigger(PlayerbotAI* botAI) : HasAuraStackTrigger(botAI, "arcane blast", 4, 1) {}
};

/// Both: "arcane blast stack" and "missile barrage".
class ArcaneBlast4StacksAndMissileBarrageTrigger : public TwoTriggers
{
public:
    /// The trigger "arcane blast stack" of a bot.
    ArcaneBlast4StacksAndMissileBarrageTrigger(PlayerbotAI* botAI)
        : TwoTriggers(botAI, "arcane blast stack", "missile barrage")
    {
    }
};

/// The fight is hard enough for Combustion.
class CombustionTrigger : public BoostTrigger
{
public:
    /// The trigger "combustion" of a bot.
    CombustionTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "combustion") {}
};

/// Icy Veins is not ready.
class IcyVeinsCooldownTrigger : public SpellCooldownTrigger
{
public:
    /// The trigger for "icy veins".
    IcyVeinsCooldownTrigger(PlayerbotAI* botAI) : SpellCooldownTrigger(botAI, "icy veins") {}
};

/// Deep Freeze is not ready, or the mage does not know it.
class DeepFreezeCooldownTrigger : public SpellCooldownTrigger
{
public:
    /// The trigger for "deep freeze".
    DeepFreezeCooldownTrigger(PlayerbotAI* botAI) : SpellCooldownTrigger(botAI, "deep freeze") {}

    /// Yes for both.
    bool IsActive() override;
};

/// Both: "icy veins on cd" and "deep freeze on cd".
class ColdSnapTrigger : public TwoTriggers
{
public:
    /// The trigger "icy veins on cd" of a bot.
    ColdSnapTrigger(PlayerbotAI* botAI) : TwoTriggers(botAI, "icy veins on cd", "deep freeze on cd") {}
};

/// The fight is hard enough for Mirror Image.
class MirrorImageTrigger : public BoostTrigger
{
public:
    /// The trigger "mirror image" of a bot.
    MirrorImageTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "mirror image") {}
};

/// The fight is hard enough for Icy Veins.
class IcyVeinsTrigger : public BoostTrigger
{
public:
    /// The trigger "icy veins" of a bot.
    IcyVeinsTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "icy veins") {}
};

/// The fight is hard enough for Arcane Power.
class ArcanePowerTrigger : public BoostTrigger
{
public:
    /// The trigger "arcane power" of a bot.
    ArcanePowerTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "arcane power") {}
};
/// The fight is hard enough for Presence of Mind.
class PresenceOfMindTrigger : public BoostTrigger
{
public:
    /// The trigger "presence of mind" of a bot.
    PresenceOfMindTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "presence of mind") {}
};

// CC, Interrupt, and Dispel Triggers

/// There is an enemy that Polymorph should take out of the fight.
class PolymorphTrigger : public HasCcTargetTrigger
{
public:
    /// The trigger "polymorph" of a bot.
    PolymorphTrigger(PlayerbotAI* botAI) : HasCcTargetTrigger(botAI, "polymorph") {}
};

/// The bot has a curse that Remove Curse takes away.
class RemoveCurseTrigger : public NeedCureTrigger
{
public:
    /// The trigger "remove curse" of a bot.
    RemoveCurseTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "remove curse", DISPEL_CURSE) {}
};

/// A member has a curse that Remove Curse takes away.
class PartyMemberRemoveCurseTrigger : public PartyMemberNeedCureTrigger
{
public:
    /// The trigger "remove curse" of a bot.
    PartyMemberRemoveCurseTrigger(PlayerbotAI* botAI) : PartyMemberNeedCureTrigger(botAI, "remove curse", DISPEL_CURSE)
    {
    }
};

/// The enemy has a buff that Spellsteal takes away.
class SpellstealTrigger : public TargetAuraDispelTrigger
{
public:
    /// The trigger for "spellsteal".
    SpellstealTrigger(PlayerbotAI* botAI) : TargetAuraDispelTrigger(botAI, "spellsteal", DISPEL_MAGIC) {}
};

/// A healer of the enemy casts something that Counterspell can stop.
class CounterspellEnemyHealerTrigger : public InterruptEnemyHealerTrigger
{
public:
    /// The trigger for "counterspell".
    CounterspellEnemyHealerTrigger(PlayerbotAI* botAI) : InterruptEnemyHealerTrigger(botAI, "counterspell") {}
};

/// The enemy casts something that Counterspell can stop.
class CounterspellInterruptSpellTrigger : public InterruptSpellTrigger
{
public:
    /// The trigger for "counterspell".
    CounterspellInterruptSpellTrigger(PlayerbotAI* botAI) : InterruptSpellTrigger(botAI, "counterspell") {}
};

// Damage and Debuff Triggers

/// The enemy does not have Living Bomb.
class LivingBombTrigger : public DebuffTrigger
{
public:
    /// The trigger for "living bomb".
    LivingBombTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "living bomb", 1, true) {}
    /// Yes when it is gone, also when the enemy dies soon.
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// An attacker does not have Living Bomb.
class LivingBombOnAttackersTrigger : public DebuffOnAttackerTrigger
{
public:
    /// The trigger for "living bomb".
    LivingBombOnAttackersTrigger(PlayerbotAI* botAI) : DebuffOnAttackerTrigger(botAI, "living bomb", true) {}
    /// Yes when it is gone, also when the attacker dies soon.
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The mage has the talent, and the enemy does not have its debuff.
class ImprovedScorchTrigger : public DebuffTrigger
{
public:
    /// The trigger for "improved scorch".
    ImprovedScorchTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "improved scorch", 1, true, 0.5f) {}
    /// Yes when neither this debuff nor something like it is there.
    bool IsActive() override;
};

/// The bot has Fingers of Frost.
class FingersOfFrostTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "fingers of frost".
    FingersOfFrostTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "fingers of frost") {}
};

/// The bot has Fireball!.
class BrainFreezeTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "fireball!".
    BrainFreezeTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "fireball!") {}
};

/// The enemy stands still in Frost Nova.
class FrostNovaOnTargetTrigger : public DebuffTrigger
{
public:
    /// The trigger for "frost nova".
    FrostNovaOnTargetTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "frost nova", 1, false) {}
    /// Yes when it is so.
    bool IsActive() override;
};

/// The enemy stands still because of Frostbite.
class FrostbiteOnTargetTrigger : public DebuffTrigger
{
public:
    /// The trigger for "frostbite".
    FrostbiteOnTargetTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "frostbite", 1, false) {}
    /// Yes when it is so.
    bool IsActive() override;
};

/// A Flamestrike of the mage burns near its enemy.
class FlamestrikeNearbyTrigger : public Trigger
{
public:
    /// `radius`: how near.
    FlamestrikeNearbyTrigger(PlayerbotAI* botAI, float radius = 30.0f)
        : Trigger(botAI, "flamestrike nearby"), radius(radius)
    {
    }
    /// Yes when one burns there.
    bool IsActive() override;

protected:
    float radius;
    static const std::unordered_set<uint32> FLAMESTRIKE_SPELL_IDS;
};

/// Both: "flamestrike nearby" and "medium aoe".
class FlamestrikeBlizzardTrigger : public TwoTriggers
{
public:
    /// The trigger "flamestrike nearby" of a bot.
    FlamestrikeBlizzardTrigger(PlayerbotAI* botAI) : TwoTriggers(botAI, "flamestrike nearby", "medium aoe") {}
};

/// The mage casts Blizzard, but too few enemies stand in it.
class BlizzardChannelCheckTrigger : public Trigger
{
public:
    /// `minEnemies`: from how many on it is worth it.
    BlizzardChannelCheckTrigger(PlayerbotAI* botAI, uint32 minEnemies = 2)
        : Trigger(botAI, "blizzard channel check"), minEnemies(minEnemies)
    {
    }

    /// Yes when there are fewer.
    bool IsActive() override;

protected:
    uint32 minEnemies;
    static const std::unordered_set<uint32> BLIZZARD_SPELL_IDS;
};

/// Blast Wave is ready, and "firestarter" may use it.
class BlastWaveOffCdTrigger : public SpellNoCooldownTrigger
{
public:
    /// The trigger for "blast wave".
    BlastWaveOffCdTrigger(PlayerbotAI* botAI) : SpellNoCooldownTrigger(botAI, "blast wave") {}
    /// Yes when both are so.
    bool IsActive() override;
};

/// Both: "blast wave off cd" and "medium aoe".
class BlastWaveOffCdTriggerAndMediumAoeTrigger : public TwoTriggers
{
public:
    /// The trigger "blast wave off cd" of a bot.
    BlastWaveOffCdTriggerAndMediumAoeTrigger(PlayerbotAI* botAI) : TwoTriggers(botAI, "blast wave off cd", "medium aoe")
    {
    }
};

/// The mage does not use "firestarter" now.
class NoFirestarterStrategyTrigger : public Trigger
{
public:
    /// The trigger "no firestarter strategy" of a bot.
    NoFirestarterStrategyTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no firestarter strategy") {}

    /// Yes when the strategy is off or cannot work.
    bool IsActive() override;
};

/// Both: "enemy is close" and "no firestarter strategy".
class EnemyIsCloseAndNoFirestarterStrategyTrigger : public TwoTriggers
{
public:
    /// The trigger "enemy is close" of a bot.
    EnemyIsCloseAndNoFirestarterStrategyTrigger(PlayerbotAI* botAI)
        : TwoTriggers(botAI, "enemy is close", "no firestarter strategy")
    {
    }
};

/// Both: "enemy too close for spell" and "no firestarter strategy".
class EnemyTooCloseForSpellAndNoFirestarterStrategyTrigger : public TwoTriggers
{
public:
    /// The trigger "enemy too close for spell" of a bot.
    EnemyTooCloseForSpellAndNoFirestarterStrategyTrigger(PlayerbotAI* botAI)
        : TwoTriggers(botAI, "enemy too close for spell", "no firestarter strategy")
    {
    }
};

#endif
