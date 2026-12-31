/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ROGUETRIGGERS_H
#define PLAYERBOTS_ROGUETRIGGERS_H

#include "CureTriggers.h"
#include "GenericTriggers.h"

class PlayerbotAI;

/// The enemy casts something that Kick can stop.
class KickInterruptSpellTrigger : public InterruptSpellTrigger
{
public:
    /// The trigger for "kick".
    KickInterruptSpellTrigger(PlayerbotAI* botAI) : InterruptSpellTrigger(botAI, "kick") {}
};

/// Take the weapon of the enemy that hits the rogue.
class DismantleTrigger : public DebuffTrigger
{
public:
    /// The trigger for "dismantle".
    DismantleTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "dismantle") {}
    /// Yes when the enemy has a weapon and the rogue is hurt.
    bool IsActive() override;
};

/// From cmangos: harmful magic on the rogue.
class CloakOfShadowsTrigger : public NeedCureTrigger
{
public:
    /// The trigger "cloak of shadows" of a bot.
    CloakOfShadowsTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "cloak of shadows", DISPEL_MAGIC) {}
};

/// Slice and Dice ends soon, and the enemy lives long enough for it.
class SliceAndDiceTrigger : public BuffTrigger
{
public:
    /// The trigger for "slice and dice".
    SliceAndDiceTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "slice and dice") {}

    /// Yes when both are so.
    bool IsActive() override;
};

constexpr int32 HFB_REFRESH_EARLY_MS = 5 * IN_MILLISECONDS;

/// The bot does not have Hunger for Blood, or it ends soon.
class HungerForBloodTrigger : public BuffTrigger
{
public:
    /// The trigger for "hunger for blood".
    HungerForBloodTrigger(PlayerbotAI* botAI)
        : BuffTrigger(botAI, "hunger for blood", 1, false, true, HFB_REFRESH_EARLY_MS)
    {
    }
};

/// Hunger for Blood ends soon, and needs a bleeding enemy.
class RuptureForHungerTrigger : public Trigger
{
public:
    /// The trigger "rupture for hunger" of a bot.
    RuptureForHungerTrigger(PlayerbotAI* botAI) : Trigger(botAI, "rupture for hunger", 1) {}
    /// Yes with the talent and a few combo points.
    bool IsActive() override;
};

/// The fight is hard enough for Adrenaline Rush.
class AdrenalineRushTrigger : public BoostTrigger
{
public:
    /// The trigger "adrenaline rush" of a bot.
    AdrenalineRushTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "adrenaline rush") {}

    // bool isPossible();
};

/// The fight is hard enough for Blade Flurry.
class BladeFlurryTrigger : public BoostTrigger
{
public:
    /// The trigger "blade flurry" of a bot.
    BladeFlurryTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "blade flurry") {}
};

/// Not before there is energy for Ambush, and an enemy to use it on.
class ShadowDanceTrigger : public BoostTrigger
{
public:
    /// The trigger "shadow dance" of a bot.
    ShadowDanceTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "shadow dance") {}
    /// Yes when both are there.
    bool IsActive() override;
};

/// Its combo points are lost after 20 seconds, so only close to the enemy.
class PremeditationTrigger : public SpellCanBeCastTrigger
{
public:
    /// The trigger for "premeditation".
    PremeditationTrigger(PlayerbotAI* botAI) : SpellCanBeCastTrigger(botAI, "premeditation") {}
    /// Yes when the enemy is near and there are few points.
    bool IsActive() override;
};

/// Makes Evasion and Vanish ready again.
class PreparationTrigger : public Trigger
{
public:
    /// The trigger "preparation" of a bot.
    PreparationTrigger(PlayerbotAI* botAI) : Trigger(botAI, "preparation") {}
    /// Yes when the rogue is nearly dead and Evasion is not ready.
    bool IsActive() override;
};

/// Stuns for an enemy player that can still act.
class StunPlayerTrigger : public SpellCanBeCastTrigger
{
public:
    /// `comboPoints`: how many it needs for the spell.
    StunPlayerTrigger(PlayerbotAI* botAI, std::string const spell, uint8 comboPoints)
        : SpellCanBeCastTrigger(botAI, spell), _comboPoints(comboPoints)
    {
    }

    /// Yes against such a player, with enough points.
    bool IsActive() override;

private:
    uint8 _comboPoints;
};

/// The bot can use Riposte now.
class RiposteAvailableTrigger : public SpellCanBeCastTrigger
{
public:
    /// The trigger for "riposte".
    RiposteAvailableTrigger(PlayerbotAI* botAI) : SpellCanBeCastTrigger(botAI, "riposte") {}
};

/// In a group: the enemy has neither Expose Armor nor Sunder Armor.
class ExposeArmorTrigger : public DebuffTrigger
{
public:
    /// The trigger for "expose armor".
    ExposeArmorTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "expose armor") {}
    /// Yes when none of them is there.
    virtual bool IsActive() override;
};

/// A healer of the enemy casts something that Kick can stop.
class KickInterruptEnemyHealerSpellTrigger : public InterruptEnemyHealerTrigger
{
public:
    /// The trigger for "kick".
    KickInterruptEnemyHealerSpellTrigger(PlayerbotAI* botAI) : InterruptEnemyHealerTrigger(botAI, "kick") {}
};

/// The bot does not have Stealth.
class NoStealthTrigger : public HasNoAuraTrigger
{
public:
    /// The trigger for "stealth".
    NoStealthTrigger(PlayerbotAI* botAI) : HasNoAuraTrigger(botAI, "stealth") {}
};

/// The rogue hides for nothing, and should stop with it.
class UnstealthTrigger : public BuffTrigger
{
public:
    /// The trigger for "stealth".
    UnstealthTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "stealth", 3) {}

    /// Yes when nothing attacks and its player walks on.
    bool IsActive() override;
};

/// An enemy is near, and the rogue can hide.
class StealthTrigger : public Trigger
{
public:
    /// The trigger "stealth" of a bot.
    StealthTrigger(PlayerbotAI* botAI) : Trigger(botAI, "stealth") {}

    /// Yes when it is ready and an enemy is near enough.
    bool IsActive() override;
};

/// An enemy that the rogue cannot reach: a player, or a creature that flees.
class DeadlyThrowTrigger : public SpellCanBeCastTrigger
{
public:
    /// The trigger for "deadly throw".
    DeadlyThrowTrigger(PlayerbotAI* botAI) : SpellCanBeCastTrigger(botAI, "deadly throw") {}

    /// Yes when it runs and is not slow yet.
    bool IsActive() override;
};

/// What it is good for depends on the poison of the off hand. Anesthetic Poison ends a rage. Any other one that lasts
/// is renewed before it runs out, and an enemy player gets it at once.
class ShivTrigger : public SpellCanBeCastTrigger
{
public:
    /// The trigger for "shiv".
    ShivTrigger(PlayerbotAI* botAI) : SpellCanBeCastTrigger(botAI, "shiv") {}

    /// Yes when it is time for the poison.
    bool IsActive() override;
};

/// Hurt, and with two enemies at the bot.
class GougeOnAttackerTrigger : public Trigger
{
public:
    /// The trigger "gouge on attacker" of a bot.
    GougeOnAttackerTrigger(PlayerbotAI* botAI) : Trigger(botAI, "gouge on attacker") {}

    /// Yes when both are so.
    bool IsActive() override;
};

/// There is an enemy for Sap.
class SapTrigger : public HasCcTargetTrigger
{
public:
    /// The trigger "sap" of a bot.
    SapTrigger(PlayerbotAI* botAI) : HasCcTargetTrigger(botAI, "sap") {}

    /// Yes when it knows the spell and does not fight.
    bool IsPossible();
};

/// The enemy is far away, and the rogue runs to it.
class SprintTrigger : public BuffTrigger
{
public:
    /// The trigger for "sprint".
    SprintTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "sprint", 3) {}

    /// Yes when it knows the spell.
    bool IsPossible();
    /// Yes when it is ready and the enemy is far enough away.
    bool IsActive() override;
};

/// There is no poison on the weapon in the main hand.
class MainHandWeaponNoEnchantTrigger : public BuffTrigger
{
public:
    /// The trigger for "main hand".
    MainHandWeaponNoEnchantTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "main hand", 1) {}
    /// Yes when there is none.
    virtual bool IsActive();
};

/// There is no poison on the weapon in the off hand, or the wrong one.
class OffHandWeaponNoEnchantTrigger : public BuffTrigger
{
public:
    /// The trigger for "off hand".
    OffHandWeaponNoEnchantTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "off hand", 1) {}
    /// Yes when it is so.
    virtual bool IsActive();
};

/// After the command "lockpick", until the lock is open.
class LockpickTargetTrigger : public Trigger
{
public:
    /// The trigger "lockpick target" of a bot.
    LockpickTargetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "lockpick target") {}

    /// Yes while there is such a lock.
    bool IsActive() override;
};

#endif
