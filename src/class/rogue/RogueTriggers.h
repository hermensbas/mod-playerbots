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
    KickInterruptSpellTrigger(PlayerbotAI* botAI) : InterruptSpellTrigger(botAI, "kick") {}
};

/// Take the weapon of the enemy that hits the rogue.
class DismantleTrigger : public DebuffTrigger
{
public:
    DismantleTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "dismantle") {}
    bool IsActive() override;
};

/// From cmangos: harmful magic on the rogue.
class CloakOfShadowsTrigger : public NeedCureTrigger
{
public:
    CloakOfShadowsTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "cloak of shadows", DISPEL_MAGIC) {}
};

/// Slice and Dice ends soon, and the enemy lives long enough for it.
class SliceAndDiceTrigger : public BuffTrigger
{
public:
    SliceAndDiceTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "slice and dice") {}

    bool IsActive() override;
};

constexpr int32 HFB_REFRESH_EARLY_MS = 5 * IN_MILLISECONDS;

/// The bot does not have Hunger for Blood, or it ends soon.
class HungerForBloodTrigger : public BuffTrigger
{
public:
    HungerForBloodTrigger(PlayerbotAI* botAI)
        : BuffTrigger(botAI, "hunger for blood", 1, false, true, HFB_REFRESH_EARLY_MS)
    {
    }
};

/// Hunger for Blood ends soon, and needs a bleeding enemy.
class RuptureForHungerTrigger : public Trigger
{
public:
    RuptureForHungerTrigger(PlayerbotAI* botAI) : Trigger(botAI, "rupture for hunger", 1) {}
    bool IsActive() override;
};

/// The fight is hard enough for Adrenaline Rush.
class AdrenalineRushTrigger : public BoostTrigger
{
public:
    AdrenalineRushTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "adrenaline rush") {}

    // bool isPossible();
};

/// The fight is hard enough for Blade Flurry.
class BladeFlurryTrigger : public BoostTrigger
{
public:
    BladeFlurryTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "blade flurry") {}
};

/// Not before there is energy for Ambush, and an enemy to use it on.
class ShadowDanceTrigger : public BoostTrigger
{
public:
    ShadowDanceTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "shadow dance") {}
    bool IsActive() override;
};

/// Its combo points are lost after 20 seconds, so only close to the enemy.
class PremeditationTrigger : public SpellCanBeCastTrigger
{
public:
    PremeditationTrigger(PlayerbotAI* botAI) : SpellCanBeCastTrigger(botAI, "premeditation") {}
    bool IsActive() override;
};

/// Makes Evasion and Vanish ready again.
class PreparationTrigger : public Trigger
{
public:
    PreparationTrigger(PlayerbotAI* botAI) : Trigger(botAI, "preparation") {}
    bool IsActive() override;
};

/// Stuns for an enemy player that can still act.
class StunPlayerTrigger : public SpellCanBeCastTrigger
{
public:
    StunPlayerTrigger(PlayerbotAI* botAI, std::string const spell, uint8 comboPoints)
        : SpellCanBeCastTrigger(botAI, spell), _comboPoints(comboPoints)
    {
    }

    bool IsActive() override;

private:
    uint8 _comboPoints;
};

/// The bot can use Riposte now.
class RiposteAvailableTrigger : public SpellCanBeCastTrigger
{
public:
    RiposteAvailableTrigger(PlayerbotAI* botAI) : SpellCanBeCastTrigger(botAI, "riposte") {}
};

/// In a group: the enemy has neither Expose Armor nor Sunder Armor.
class ExposeArmorTrigger : public DebuffTrigger
{
public:
    ExposeArmorTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "expose armor") {}
    virtual bool IsActive() override;
};

/// A healer of the enemy casts something that Kick can stop.
class KickInterruptEnemyHealerSpellTrigger : public InterruptEnemyHealerTrigger
{
public:
    KickInterruptEnemyHealerSpellTrigger(PlayerbotAI* botAI) : InterruptEnemyHealerTrigger(botAI, "kick") {}
};

/// The bot does not have Stealth.
class NoStealthTrigger : public HasNoAuraTrigger
{
public:
    NoStealthTrigger(PlayerbotAI* botAI) : HasNoAuraTrigger(botAI, "stealth") {}
};

/// The rogue hides for nothing, and should stop with it.
class UnstealthTrigger : public BuffTrigger
{
public:
    UnstealthTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "stealth", 3) {}

    bool IsActive() override;
};

/// An enemy is near, and the rogue can hide.
class StealthTrigger : public Trigger
{
public:
    StealthTrigger(PlayerbotAI* botAI) : Trigger(botAI, "stealth") {}

    bool IsActive() override;
};

/// An enemy that the rogue cannot reach: a player, or a creature that flees.
class DeadlyThrowTrigger : public SpellCanBeCastTrigger
{
public:
    DeadlyThrowTrigger(PlayerbotAI* botAI) : SpellCanBeCastTrigger(botAI, "deadly throw") {}

    bool IsActive() override;
};

/// What it is good for depends on the poison of the off hand. Anesthetic Poison ends a rage. Any other one that lasts
/// is renewed before it runs out, and an enemy player gets it at once.
class ShivTrigger : public SpellCanBeCastTrigger
{
public:
    ShivTrigger(PlayerbotAI* botAI) : SpellCanBeCastTrigger(botAI, "shiv") {}

    bool IsActive() override;
};

/// Hurt, and with two enemies at the bot.
class GougeOnAttackerTrigger : public Trigger
{
public:
    GougeOnAttackerTrigger(PlayerbotAI* botAI) : Trigger(botAI, "gouge on attacker") {}

    bool IsActive() override;
};

/// There is an enemy for Sap.
class SapTrigger : public HasCcTargetTrigger
{
public:
    SapTrigger(PlayerbotAI* botAI) : HasCcTargetTrigger(botAI, "sap") {}

    bool IsPossible();
};

/// The enemy is far away, and the rogue runs to it.
class SprintTrigger : public BuffTrigger
{
public:
    SprintTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "sprint", 3) {}

    bool IsPossible();
    bool IsActive() override;
};

/// There is no poison on the weapon in the main hand.
class MainHandWeaponNoEnchantTrigger : public BuffTrigger
{
public:
    MainHandWeaponNoEnchantTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "main hand", 1) {}
    virtual bool IsActive();
};

/// There is no poison on the weapon in the off hand, or the wrong one.
class OffHandWeaponNoEnchantTrigger : public BuffTrigger
{
public:
    OffHandWeaponNoEnchantTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "off hand", 1) {}
    virtual bool IsActive();
};

/// After the command "lockpick", until the lock is open.
class LockpickTargetTrigger : public Trigger
{
public:
    LockpickTargetTrigger(PlayerbotAI* botAI) : Trigger(botAI, "lockpick target") {}

    bool IsActive() override;
};

#endif
