/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WARRIORACTIONS_H
#define PLAYERBOTS_WARRIORACTIONS_H

#include "AiObject.h"
#include "GenericSpellActions.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "ReachTargetActions.h"

/// All ranks. The spell belongs to the paladins, "Blessing of Protection" (41450) to a boss.
inline bool HasHandOfProtection(Unit const* unit)
{
    return unit->HasAura(1022) || unit->HasAura(5599) || unit->HasAura(10278);
}

// stances
BUFF_ACTION(CastBattleStanceAction, "battle stance");
BUFF_ACTION(CastDefensiveStanceAction, "defensive stance");
BUFF_ACTION(CastBerserkerStanceAction, "berserker stance");

// shouts
BUFF_ACTION(CastBattleShoutAction, "battle shout");
// DEBUFF_ACTION_R(CastDemoralizingShoutAction, "demoralizing shout", 8.0f);                 // low range debuff

/// The bot puts Demoralizing Shout on an enemy near it.
class CastDemoralizingShoutAction : public CastMeleeDebuffSpellAction
{
public:
    /// For the spell "demoralizing shout".
    CastDemoralizingShoutAction(PlayerbotAI* botAI) : CastMeleeDebuffSpellAction(botAI, "demoralizing shout") {}
};

/// The bot puts Demoralizing Shout on an enemy near it.
class CastDemoralizingShoutWithoutLifeTimeCheckAction : public CastMeleeDebuffSpellAction
{
public:
    /// For the spell "demoralizing shout".
    CastDemoralizingShoutWithoutLifeTimeCheckAction(PlayerbotAI* botAI)
        : CastMeleeDebuffSpellAction(botAI, "demoralizing shout", false, 0.0f)
    {
    }
};

MELEE_ACTION(CastChallengingShoutAction, "challenging shout");
DEBUFF_ACTION_R(CastIntimidatingShoutAction, "intimidating shout", 8.0f);
// shouts 2.4.3
BUFF_ACTION(CastCommandingShoutAction, "commanding shout");

// arms
MELEE_ACTION(CastHeroicStrikeAction, "heroic strike");
REACH_ACTION(CastChargeAction, "charge", 8.0f);
DEBUFF_CHECKISOWNER_ACTION(CastRendAction, "rend");
// DEBUFF_ENEMY_ACTION(CastRendOnAttackerAction, "rend");

/// The bot puts Rend on an attacker near it that does not have it.
class CastRendOnAttackerAction : public CastDebuffSpellOnMeleeAttackerAction
{
public:
    /// For the spell "rend".
    CastRendOnAttackerAction(PlayerbotAI* botAI) : CastDebuffSpellOnMeleeAttackerAction(botAI, "rend") {}
};

MELEE_ACTION(CastThunderClapAction, "thunder clap");
SNARE_ACTION(CastHamstringAction, "hamstring");
MELEE_ACTION(CastOverpowerAction, "overpower");
/// It takes the next hit for a hurt group member. The tank of a boss stays where it is, or the boss would follow.
class CastInterveneAction : public CastProtectSpellAction
{
public:
    /// For the spell "intervene".
    CastInterveneAction(PlayerbotAI* botAI) : CastProtectSpellAction(botAI, "intervene") {}

    /// Yes when somebody needs it.
    bool isUseful() override;
};
// BUFF_ACTION(CastRetaliationAction, "retaliation");
// arms 3.3.5
SPELL_ACTION(CastHeroicThrowAction, "heroic throw");
SNARE_ACTION(CastHeroicThrowSnareAction, "heroic throw");
// DEBUFF_ACTION(CastShatteringThrowAction, "shattering throw");

// arms talents
MELEE_ACTION(CastMortalStrikeAction, "mortal strike");
BUFF_ACTION(CastSweepingStrikesAction, "sweeping strikes");
// arms talents 3.3.5
MELEE_ACTION(CastBladestormAction, "bladestorm");

// fury

/// The bot uses Cleave against several enemies near it.
class CastCleaveAction : public CastMeleeSpellAction
{
public:
    /// For the spell "cleave".
    CastCleaveAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "cleave") {}
    /// Yes from 50 rage on.
    bool isUseful() override;
};

MELEE_ACTION(CastExecuteAction, "execute");
REACH_ACTION(CastInterceptAction, "intercept", 8.0f);
SNARE_ACTION(CastInterceptOnSnareTargetAction, "intercept");
MELEE_ACTION(CastSlamAction, "slam");
/// Berserker Rage, when the warrior is afraid, asleep or sapped.
class CastBerserkerRageAction : public CastSpellAction
{
public:
    /// For the spell "berserker rage".
    CastBerserkerRageAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "berserker rage") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes when it is ready. The normal check would refuse it for a bot that is afraid.
    bool isPossible() override;
    /// Yes when it is so.
    bool isUseful() override;
};
MELEE_ACTION(CastWhirlwindAction, "whirlwind");
MELEE_ACTION(CastPummelAction, "pummel");
ENEMY_HEALER_ACTION(CastPummelOnEnemyHealerAction, "pummel");
// fury 2.4.3
MELEE_ACTION(CastVictoryRushAction, "victory rush");
// fury 3.3.5
BUFF_ACTION(CastEnragedRegenerationAction, "enraged regeneration");
BUFF_ACTION(CastHeroicFuryAction, "heroic fury");

// fury talents

/// The bot casts Death Wish on itself.
class CastDeathWishAction : public CastBuffSpellAction
{
public:
    /// For the spell "death wish".
    CastDeathWishAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "death wish") {}

    /// Yes without Hysteria.
    bool isUseful() override;
};

BUFF_ACTION(CastRecklessnessAction, "recklessness");
MELEE_ACTION(CastBloodthirstAction, "bloodthirst");
DEBUFF_ACTION_R(CastPiercingHowlAction, "piercing howl", 8.0f);

// protection

/// Taunt, when the enemy attacks somebody else.
class CastTauntAction : public CastMeleeSpellAction
{
public:
    /// Its name is "taunt", unless a class that builds on it gives another one.
    CastTauntAction(PlayerbotAI* botAI, std::string const spell = "taunt") : CastMeleeSpellAction(botAI, spell) {}

    /// Yes when it is so.
    bool isUseful() override { return GetTarget() && GetTarget()->GetTarget() != bot->GetGUID(); }
};

/// A taunt as well: a raid that stops Taunt, to change the tank, must stop this one too.
class CastMockingBlowAction : public CastTauntAction
{
public:
    /// For the spell "mocking blow".
    CastMockingBlowAction(PlayerbotAI* botAI) : CastTauntAction(botAI, "mocking blow") {}

    /// Yes when it is so and the enemy is near enough.
    bool isUseful() override { return CastTauntAction::isUseful() && CastMeleeSpellAction::isUseful(); }
};
SNARE_ACTION(CastTauntOnSnareTargetAction, "taunt");
BUFF_ACTION(CastBloodrageAction, "bloodrage");
MELEE_ACTION(CastShieldBashAction, "shield bash");
ENEMY_HEALER_ACTION(CastShieldBashOnEnemyHealerAction, "shield bash");
MELEE_ACTION(CastRevengeAction, "revenge");
BUFF_ACTION(CastShieldBlockAction, "shield block");
DEBUFF_ACTION_U(CastDisarmAction, "disarm",
                GetTarget() && GetTarget()->IsPlayer() ? !PlayerbotAI::IsRanged((Player*)GetTarget())
                                                       : CastDebuffSpellAction::isUseful());
DEBUFF_ENEMY_ACTION(CastDisarmOnAttackerAction, "disarm");
BUFF_ACTION(CastShieldWallAction, "shield wall");
// protection 2.4.3
BUFF_ACTION(CastSpellReflectionAction, "spell reflection");

// protection talents
BUFF_ACTION(CastLastStandAction, "last stand");
MELEE_ACTION(CastShieldSlamAction, "shield slam");
MELEE_ACTION(CastConcussionBlowAction, "concussion blow");
// protection talents 2.4.3

/// The bot uses Devastate against an enemy near it.
class CastDevastateAction : public CastMeleeSpellAction
{
public:
    /// For the spell "devastate".
    CastDevastateAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "devastate") {}
    /// Yes when Shield Slam is not possible now.
    bool isUseful() override;
};
// protection talents 3.3.5
DEBUFF_ACTION_R(CastShockwaveAction, "shockwave", 8.0f);
SNARE_ACTION(CastShockwaveSnareAction, "shockwave");

/// Sunder Armor, up to five times. Only in a group, and a warrior who is the tank goes first.
class CastSunderArmorAction : public CastDebuffSpellAction
{
public:
    /// For the spell "sunder armor".
    CastSunderArmorAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "sunder armor")
    {
        range = ATTACK_DISTANCE;
    }

    /// Yes with fewer than five, or when it ends soon.
    bool isUseful() override;
};

/// Vigilance on the member who fits best.
class CastVigilanceAction : public CastBuffSpellAction
{
public:
    /// For the spell "vigilance".
    CastVigilanceAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "vigilance") {}

    /// The first damage dealer in the group, or nullptr.
    Unit* GetTarget() override;
};

/// Retaliation, when several enemies near the warrior attack it.
class CastRetaliationAction : public CastBuffSpellAction
{
public:
    /// For the spell "retaliation".
    CastRetaliationAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "retaliation") {}

    /// Yes with two of them or more.
    bool isUseful() override;
};

/// Shattering Throw against somebody who cannot be hurt otherwise.
class CastShatteringThrowAction : public CastSpellAction
{
public:
    /// For the spell "shattering throw".
    CastShatteringThrowAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "shattering throw") {}

    /// Casts it.
    bool Execute(Event event) override;
    /// Yes when it is ready and there is somebody like that.
    bool isUseful() override;
    /// Yes within 30 yards and in sight.
    bool isPossible() override;
    /// An enemy with Divine Shield, Ice Block or Hand of Protection, or nullptr.
    Unit* GetTarget() override;
};

#endif
