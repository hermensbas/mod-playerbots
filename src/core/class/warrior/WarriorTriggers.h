/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WARRIORTRIGGERS_H
#define PLAYERBOTS_WARRIORTRIGGERS_H

#include "GenericTriggers.h"
#include "PlayerbotAI.h"

/// The warrior has neither Battle Shout nor its own Commanding Shout.
class BattleShoutTrigger : public HighestBuffTrigger
{
public:
    /// The trigger for "battle shout".
    BattleShoutTrigger(PlayerbotAI* botAI) : HighestBuffTrigger(botAI, "battle shout") {}
    /// Yes when both are gone.
    bool IsActive() override;
};

/// The bot does not have Commanding Shout, or only a weaker one.
class CommandingShoutTrigger : public HighestBuffTrigger
{
public:
    /// The trigger for "commanding shout".
    CommandingShoutTrigger(PlayerbotAI* botAI) : HighestBuffTrigger(botAI, "commanding shout") {}
};

BUFF_TRIGGER(BattleStanceTrigger, "battle stance");
BUFF_TRIGGER(DefensiveStanceTrigger, "defensive stance");
BUFF_TRIGGER(BerserkerStanceTrigger, "berserker stance");
BUFF_TRIGGER(ShieldBlockTrigger, "shield block");
DEBUFF_TRIGGER(DisarmDebuffTrigger, "disarm");
DEBUFF_TRIGGER(SunderArmorDebuffTrigger, "sunder armor");

/// The main attack of Arms, not only for its debuff.
class MortalStrikeTrigger : public SpellNoCooldownTrigger
{
public:
    /// The trigger for "mortal strike".
    MortalStrikeTrigger(PlayerbotAI* botAI) : SpellNoCooldownTrigger(botAI, "mortal strike") {}
};

/// From cmangos: the main strike of a warrior without Mortal Strike and Bloodthirst, else only for rage to spare.
class HeroicStrikeTrigger : public Trigger
{
public:
    /// The trigger "heroic strike" of a bot.
    HeroicStrikeTrigger(PlayerbotAI* botAI) : Trigger(botAI, "heroic strike") {}

    /// Yes from 60 rage on, without the better strikes from 15 on.
    bool IsActive() override;
};

// DEBUFF_ENEMY_TRIGGER(RendDebuffOnAttackerTrigger, "rend");

/// An attacker near the bot does not have Rend.
class RendDebuffOnAttackerTrigger : public DebuffOnMeleeAttackerTrigger
{
public:
    /// The trigger for "rend".
    RendDebuffOnAttackerTrigger(PlayerbotAI* botAI) : DebuffOnMeleeAttackerTrigger(botAI, "rend") {}
};

CAN_CAST_TRIGGER(RevengeAvailableTrigger, "revenge");
CAN_CAST_TRIGGER(OverpowerAvailableTrigger, "overpower");
BUFF_TRIGGER_A(BloodrageBuffTrigger, "bloodrage");
CAN_CAST_TRIGGER(VictoryRushTrigger, "victory rush");
HAS_AURA_TRIGGER(SwordAndBoardTrigger, "sword and board");
SNARE_TRIGGER(ConcussionBlowTrigger, "concussion blow");
SNARE_TRIGGER(HamstringTrigger, "hamstring");
DEBUFF_TRIGGER(ThunderClapTrigger, "thunder clap");
SNARE_TRIGGER(TauntSnareTrigger, "taunt");
SNARE_TRIGGER(InterceptSnareTrigger, "intercept");
SNARE_TRIGGER(ShockwaveSnareTrigger, "shockwave");
BOOST_TRIGGER(DeathWishTrigger, "death wish");
BOOST_TRIGGER(RecklessnessTrigger, "recklessness");
BUFF_TRIGGER(BloodthirstBuffTrigger, "bloodthirst");
BUFF_TRIGGER(WhirlwindTrigger, "whirlwind");
INTERRUPT_HEALER_TRIGGER(ShieldBashInterruptEnemyHealerSpellTrigger, "shield bash");
INTERRUPT_TRIGGER(ShieldBashInterruptSpellTrigger, "shield bash");
INTERRUPT_HEALER_TRIGGER(PummelInterruptEnemyHealerSpellTrigger, "pummel");
INTERRUPT_TRIGGER(PummelInterruptSpellTrigger, "pummel");
DEFLECT_TRIGGER(SpellReflectionTrigger, "spell reflection");
HAS_AURA_TRIGGER(SuddenDeathTrigger, "sudden death");
HAS_AURA_TRIGGER(SlamInstantTrigger, "slam!");
HAS_AURA_TRIGGER(TasteForBloodTrigger, "taste for blood");

/// The enemy does not have Rend.
class RendDebuffTrigger : public DebuffTrigger
{
public:
    /// The trigger for "rend".
    RendDebuffTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "rend", 1, true) {}
};

/// A member should get Vigilance, or a better one than the one who has it.
class VigilanceTrigger : public BuffTrigger
{
public:
    /// The trigger for "vigilance".
    VigilanceTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "vigilance", 5 * IN_MILLISECONDS) {}

    /// Yes when nobody has it from this warrior.
    bool IsActive() override;
};

/// Shattering Throw is ready, and there is an enemy for it.
class ShatteringThrowTrigger : public Trigger
{
public:
    /// The search takes time, and against creatures the spell is always ready.
    ShatteringThrowTrigger(PlayerbotAI* botAI) : Trigger(botAI, "shattering throw trigger", 1 * IN_MILLISECONDS) {}

    /// Yes when both are so.
    bool IsActive() override;
};

/// Heroic Fury ends a root. Not when the warrior reaches its target anyway.
class HeroicFuryTrigger : public Trigger
{
public:
    /// The trigger "heroic fury" of a bot.
    HeroicFuryTrigger(PlayerbotAI* botAI) : Trigger(botAI, "heroic fury") {}

    /// Yes when it is so.
    bool IsActive() override;
};

// class SlamTrigger : public HasAuraTrigger
// {
// public:
//     SlamTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "slam!") {}
// };

#endif
