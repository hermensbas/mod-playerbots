/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DRUIDBEARACTIONS_H
#define PLAYERBOTS_DRUIDBEARACTIONS_H

#include "GenericSpellActions.h"
#include "ReachTargetActions.h"

class PlayerbotAI;

/// The bot gets to its enemy with Feral Charge - Bear.
class CastFeralChargeBearAction : public CastReachTargetSpellAction
{
public:
    /// For the spell "feral charge - bear".
    CastFeralChargeBearAction(PlayerbotAI* botAI) : CastReachTargetSpellAction(botAI, "feral charge - bear", 1.5f) {}
};

/// The bot casts Growl on its enemy.
class CastGrowlAction : public CastSpellAction
{
public:
    /// For the spell "growl".
    CastGrowlAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "growl") {}
};

/// The bot puts Challenging Roar on an enemy near it.
class CastChallengingRoarAction : public CastMeleeDebuffSpellAction
{
public:
    /// For the spell "challenging roar".
    CastChallengingRoarAction(PlayerbotAI* botAI) : CastMeleeDebuffSpellAction(botAI, "challenging roar") {}
};

/// Maul, when the bear has rage enough to spare.
class CastMaulAction : public CastMeleeSpellAction
{
public:
    /// For the spell "maul".
    CastMaulAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "maul") {}

    /// Yes from 45 rage on.
    bool isUseful() override;
};

/// The bot uses Bash against an enemy near it.
class CastBashAction : public CastMeleeSpellAction
{
public:
    /// For the spell "bash".
    CastBashAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "bash") {}
};

/// The bot puts Demoralizing Roar on an enemy near it.
class CastDemoralizingRoarAction : public CastMeleeDebuffSpellAction
{
public:
    /// For the spell "demoralizing roar".
    CastDemoralizingRoarAction(PlayerbotAI* botAI) : CastMeleeDebuffSpellAction(botAI, "demoralizing roar") {}
};

/// The bot uses Mangle (Bear) against an enemy near it.
class CastMangleBearAction : public CastMeleeSpellAction
{
public:
    /// For the spell "mangle (bear)".
    CastMangleBearAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "mangle (bear)") {}
};

/// The bot uses Swipe (Bear) on the enemies around it.
class CastSwipeBearAction : public CastMeleeSpellAction
{
public:
    /// For the spell "swipe (bear)".
    CastSwipeBearAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "swipe (bear)") {}
};

/// The bot uses Lacerate against an enemy near it.
class CastLacerateAction : public CastMeleeSpellAction
{
public:
    /// For the spell "lacerate".
    CastLacerateAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "lacerate") {}
};

/// The bot uses Bash on a healer of the enemy.
class CastBashOnEnemyHealerAction : public CastSpellOnEnemyHealerAction
{
public:
    /// For the spell "bash".
    CastBashOnEnemyHealerAction(PlayerbotAI* botAI) : CastSpellOnEnemyHealerAction(botAI, "bash") {}
};

#endif
