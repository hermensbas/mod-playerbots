/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DKTRIGGERS_H
#define PLAYERBOTS_DKTRIGGERS_H

#include "GenericTriggers.h"

class PlayerbotAI;

/// The bot does not have Horn of Winter, or only a weaker one.
class HornOfWinterTrigger : public HighestBuffTrigger
{
public:
    /// The trigger for "horn of winter".
    HornOfWinterTrigger(PlayerbotAI* botAI) : HighestBuffTrigger(botAI, "horn of winter") {}
};

BUFF_TRIGGER(BoneShieldTrigger, "bone shield");
/// The enemy does not have Blood Plague of the bot.
class PlagueStrikeDebuffTrigger : public DebuffTrigger
{
public:
    /// The trigger for "blood plague".
    PlagueStrikeDebuffTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "blood plague", 1, true, .0f) {}
};

/// The enemy does not have Blood Plague.
class PlagueStrike3sDebuffTrigger : public DebuffTrigger
{
public:
    /// The trigger for "blood plague".
    PlagueStrike3sDebuffTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "blood plague", 1, true, .0f, 3000) {}
};

/// The enemy does not have Frost Fever of the bot.
class IcyTouchDebuffTrigger : public DebuffTrigger
{
public:
    /// The trigger for "frost fever".
    IcyTouchDebuffTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "frost fever", 1, true, .0f) {}
};

/// The enemy does not have Frost Fever.
class IcyTouch3sDebuffTrigger : public DebuffTrigger
{
public:
    /// The trigger for "frost fever".
    IcyTouch3sDebuffTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "frost fever", 1, true, .0f, 3000) {}
};

BUFF_TRIGGER(UnbreakableArmorTrigger, "unbreakable armor");
BUFF_TRIGGER(DeathchillTrigger, "deathchill");

/// The bot has no presence.
class DKPresenceTrigger : public BuffTrigger
{
public:
    /// The trigger for "blood presence".
    DKPresenceTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "blood presence") {}

    /// Yes when none of the three is there.
    bool IsActive() override;
};

/// The bot does not have Blood Tap, or it ends soon.
class BloodTapTrigger : public BuffTrigger
{
public:
    /// The trigger for "blood tap".
    BloodTapTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "blood tap") {}
};

/// Outside of a fight, only for a ghoul that stays (Master of Ghouls). The other one is gone after a minute.
class RaiseDeadTrigger : public NoPetTrigger
{
public:
    /// For one bot.
    RaiseDeadTrigger(PlayerbotAI* botAI) : NoPetTrigger(botAI) {}

    /// Yes without a pet, when the ghoul would stay.
    bool IsActive() override;
};

/// The bot can use Rune Strike now.
class RuneStrikeTrigger : public SpellCanBeCastTrigger
{
public:
    /// The trigger for "rune strike".
    RuneStrikeTrigger(PlayerbotAI* botAI) : SpellCanBeCastTrigger(botAI, "rune strike") {}
};

/// The bot can use Death Coil now.
class DeathCoilTrigger : public SpellCanBeCastTrigger
{
public:
    /// The trigger for "death coil".
    DeathCoilTrigger(PlayerbotAI* botAI) : SpellCanBeCastTrigger(botAI, "death coil") {}
};

/// With its glyph, Pestilence should renew the diseases before they end.
class PestilenceGlyphTrigger : public SpellTrigger
{
public:
    /// The trigger for "pestilence".
    PestilenceGlyphTrigger(PlayerbotAI* botAI) : SpellTrigger(botAI, "pestilence") {}
    /// Yes with the glyph, when one of the diseases ends within 3 seconds.
    virtual bool IsActive() override;
};

/// The enemy does not have Howling Blast.
class HowlingBlastTrigger : public DebuffTrigger
{
public:
    /// The trigger for "howling blast".
    HowlingBlastTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "howling blast", 1, true) {}
};

/// An enemy casts a spell at the bot that Anti-magic Shell can stop.
class AntiMagicShellTrigger : public DeflectSpellTrigger
{
public:
    /// The trigger for "anti-magic shell".
    AntiMagicShellTrigger(PlayerbotAI* botAI) : DeflectSpellTrigger(botAI, "anti-magic shell") {}
};

/// The enemy casts something that Mind Freeze can stop.
class MindFreezeInterruptSpellTrigger : public InterruptSpellTrigger
{
public:
    /// The trigger for "mind freeze".
    MindFreezeInterruptSpellTrigger(PlayerbotAI* botAI) : InterruptSpellTrigger(botAI, "mind freeze") {}
};

/// The enemy casts something that Strangulate can stop.
class StrangulateInterruptSpellTrigger : public InterruptSpellTrigger
{
public:
    /// The trigger for "strangulate".
    StrangulateInterruptSpellTrigger(PlayerbotAI* botAI) : InterruptSpellTrigger(botAI, "strangulate") {}
};

/// The fight is hard enough for Killing Machine.
class KillingMachineTrigger : public BoostTrigger
{
public:
    /// The trigger "killing machine" of a bot.
    KillingMachineTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "killing machine") {}
};

/// A healer of the enemy casts something that Mind Freeze can stop.
class MindFreezeOnEnemyHealerTrigger : public InterruptEnemyHealerTrigger
{
public:
    /// The trigger for "mind freeze".
    MindFreezeOnEnemyHealerTrigger(PlayerbotAI* botAI) : InterruptEnemyHealerTrigger(botAI, "mind freeze") {}
};

/// The enemy comes to the bot, and not the bot to the others next to it. In a group only against players, because it is
/// a taunt too.
class DeathGripTrigger : public SpellCanBeCastTrigger
{
public:
    /// The trigger for "death grip".
    DeathGripTrigger(PlayerbotAI* botAI) : SpellCanBeCastTrigger(botAI, "death grip") {}
    /// Yes when the enemy is too far away to strike, and the bot can cast it.
    bool IsActive() override;
};

/// The target gets away: a player out of reach, or a creature that runs for help.
class ChainsOfIceTrigger : public DebuffTrigger
{
public:
    /// The trigger for "chains of ice".
    ChainsOfIceTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "chains of ice") {}
    /// Yes when it runs away and is not slow yet.
    bool IsActive() override;
};

/// A healer of the enemy casts something that Strangulate can stop.
class StrangulateOnEnemyHealerTrigger : public InterruptEnemyHealerTrigger
{
public:
    /// The trigger for "strangulate".
    StrangulateOnEnemyHealerTrigger(PlayerbotAI* botAI) : InterruptEnemyHealerTrigger(botAI, "strangulate") {}
};

/// Both blood runes are ready, or almost.
class HighBloodRuneTrigger : public Trigger
{
public:
    /// The trigger "high blood rune" of a bot.
    HighBloodRuneTrigger(PlayerbotAI* botAI) : Trigger(botAI, "high blood rune") {}
    /// Yes when both are ready within 2 seconds.
    bool IsActive() override;
};

/// Both frost runes are ready, or almost.
class HighFrostRuneTrigger : public Trigger
{
public:
    /// The trigger "high frost rune" of a bot.
    HighFrostRuneTrigger(PlayerbotAI* botAI) : Trigger(botAI, "high frost rune") {}
    /// Yes when both are ready within 2 seconds.
    bool IsActive() override;
};

/// Both unholy runes are ready, or almost.
class HighUnholyRuneTrigger : public Trigger
{
public:
    /// The trigger "high unholy rune" of a bot.
    HighUnholyRuneTrigger(PlayerbotAI* botAI) : Trigger(botAI, "high unholy rune") {}
    /// Yes when both are ready within 2 seconds.
    bool IsActive() override;
};

/// No rune is ready.
class NoRuneTrigger : public Trigger
{
public:
    /// The trigger "no rune" of a bot.
    NoRuneTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no rune") {}
    /// Yes when all of them are used up.
    bool IsActive() override;
};

/// The bot has Freezing Fog.
class FreezingFogTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "freezing fog".
    FreezingFogTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "freezing fog") {}
};

/// The bot has the talent, and the buff of Desolation ends soon.
class DesolationTrigger : public BuffTrigger
{
public:
    /// The trigger for "desolation".
    DesolationTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "desolation", 1, false, true, 10000) {}
    /// Yes when the buff is gone or ends soon.
    bool IsActive() override;
};

/// Death and Decay is not ready, or not worth its runes.
class DeathAndDecayCooldownTrigger : public SpellCooldownTrigger
{
public:
    /// The trigger for "death and decay".
    DeathAndDecayCooldownTrigger(PlayerbotAI* botAI) : SpellCooldownTrigger(botAI, "death and decay") {}
    /// Yes when it takes 2 seconds or longer, or too few enemies are there.
    bool IsActive() override;
};

/// The fight is hard enough for Army of the Dead.
class ArmyOfTheDeadTrigger : public BoostTrigger
{
public:
    /// The trigger "army of the dead" of a bot.
    ArmyOfTheDeadTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "army of the dead") {}
};

/// Raise Ally is ready, and there is a dead member for it.
class RaiseAllyTrigger : public SpellTrigger
{
public:
    /// The trigger for "raise ally".
    RaiseAllyTrigger(PlayerbotAI* botAI) : SpellTrigger(botAI, "raise ally", 2) {}
    /// Yes when both are so.
    bool IsActive() override;
};

/// Hysteria is ready, and there is a member for it.
class HysteriaTrigger : public SpellTrigger
{
public:
    /// The trigger for "hysteria".
    HysteriaTrigger(PlayerbotAI* botAI) : SpellTrigger(botAI, "hysteria", 2) {}

    /// Yes when both are so.
    bool IsActive() override;
};

/// Takes the enemies out of the fight that the death knight cannot hold.
class HungeringColdTrigger : public SpellCanBeCastTrigger
{
public:
    /// The trigger for "hungering cold".
    HungeringColdTrigger(PlayerbotAI* botAI) : SpellCanBeCastTrigger(botAI, "hungering cold") {}
    /// Yes with less than half of its health and two enemies on it.
    bool IsActive() override;
};

#endif
