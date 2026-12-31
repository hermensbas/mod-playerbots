/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DRUIDCATACTIONS_H
#define PLAYERBOTS_DRUIDCATACTIONS_H

#include "GenericSpellActions.h"
#include "ReachTargetActions.h"

constexpr uint32 SPELL_POUNCE_RANK_1 = 9005;
constexpr uint32 SPELL_RAVAGE_RANK_1 = 6785;

class PlayerbotAI;

/// A cat jumps to its enemy, but not while it hides.
class CastFeralChargeCatAction : public CastReachTargetSpellAction
{
public:
    CastFeralChargeCatAction(PlayerbotAI* botAI) : CastReachTargetSpellAction(botAI, "feral charge - cat", 1.5f) {}

    bool isUseful() override
    {
        if (botAI->HasAura("prowl", bot))
        {
            return false;
        }

        return CastReachTargetSpellAction::isUseful();
    }
};

/// Cower lowers the threat. Not against players.
class CastCowerAction : public CastBuffSpellAction
{
public:
    CastCowerAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "cower") {}
    bool isUseful() override;
};

/// The bot casts Berserk on itself.
class CastBerserkAction : public CastBuffSpellAction
{
public:
    CastBerserkAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "berserk") {}
};

/// The bot casts Tiger's Fury on itself.
class CastTigersFuryAction : public CastBuffSpellAction
{
public:
    CastTigersFuryAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "tiger's fury") {}
};

/// Savage Roar uses up the combo points on the enemy.
class CastSavageRoarAction : public CastBuffSpellAction
{
public:
    CastSavageRoarAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "savage roar") {}
    std::string const GetTargetName() override { return "current target"; }
};

/// The bot puts Rake on its enemy.
class CastRakeAction : public CastDebuffSpellAction
{
public:
    CastRakeAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "rake", true, 6.0f) {}
};

/// Claw. A hidden cat only uses it before it knows Pounce.
class CastClawAction : public CastMeleeSpellAction
{
public:
    CastClawAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "claw") {}

    bool isUseful() override
    {
        // Block Claw once Pounce is learned; Claw remains available as the stealth opener before then.
        if (botAI->HasAura("prowl", bot) && bot->HasSpell(SPELL_POUNCE_RANK_1))
        {
            return false;
        }

        return CastMeleeSpellAction::isUseful();
    }
};

/// Mangle of a cat, but not while it hides.
class CastMangleCatAction : public CastMeleeSpellAction
{
public:
    CastMangleCatAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "mangle (cat)") {}

    bool isUseful() override
    {
        if (botAI->HasAura("prowl", bot))
        {
            return false;
        }

        return CastMeleeSpellAction::isUseful();
    }
};

/// Swipe of a cat, but not while it hides.
class CastSwipeCatAction : public CastMeleeSpellAction
{
public:
    CastSwipeCatAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "swipe (cat)") {}

    bool isUseful() override
    {
        if (botAI->HasAura("prowl", bot))
        {
            return false;
        }

        return CastMeleeSpellAction::isUseful();
    }
};

/// The bot uses Ferocious Bite against an enemy near it.
class CastFerociousBiteAction : public CastMeleeSpellAction
{
public:
    CastFerociousBiteAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "ferocious bite") {}
};

/// Maim, only against players.
class CastMaimAction : public CastMeleeSpellAction
{
public:
    CastMaimAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "maim") {}

    bool isUseful() override
    {
        Unit* target = GetTarget();
        if (!target || !target->ToPlayer())
        {
            return false;
        }

        return CastMeleeSpellAction::isUseful();
    }
};

/// The bot puts Rip on an enemy near it.
class CastRipAction : public CastMeleeDebuffSpellAction
{
public:
    CastRipAction(PlayerbotAI* botAI) : CastMeleeDebuffSpellAction(botAI, "rip", true, 12.0f) {}
};

/// Shred. A hidden cat only uses it before it knows Ravage.
class CastShredAction : public CastMeleeSpellAction
{
public:
    CastShredAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "shred") {}

    bool isUseful() override
    {
        if (botAI->HasAura("prowl", bot) && bot->HasSpell(SPELL_RAVAGE_RANK_1))
        {
            return false;
        }

        return CastMeleeSpellAction::isUseful();
    }
};

/// The cat hides, but not while it carries a flag.
class CastProwlAction : public CastBuffSpellAction
{
public:
    CastProwlAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "prowl") {}

    // The core takes the flag of a battleground away from whoever hides.
    bool isPossible() override;
};

/// The cat stops hiding.
class DruidUnstealthAction : public Action
{
public:
    DruidUnstealthAction(PlayerbotAI* botAI) : Action(botAI, "unstealth") {}

    bool Execute(Event event) override;
};

/// The bot casts Dash on itself.
class CastDashAction : public CastBuffSpellAction
{
public:
    CastDashAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "dash") {}
};

/// Ravage, only while the cat hides.
class CastRavageAction : public CastMeleeSpellAction
{
public:
    CastRavageAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "ravage") {}

    bool isUseful() override
    {
        if (!botAI->HasAura("prowl", bot))
        {
            return false;
        }

        return CastMeleeSpellAction::isUseful();
    }
};

/// Pounce, only while the cat hides.
class CastPounceAction : public CastMeleeSpellAction
{
public:
    CastPounceAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "pounce") {}

    bool isUseful() override
    {
        if (!botAI->HasAura("prowl", bot))
        {
            return false;
        }

        return CastMeleeSpellAction::isUseful();
    }
};

#endif
