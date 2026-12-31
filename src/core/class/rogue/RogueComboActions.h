/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ROGUECOMBOACTIONS_H
#define PLAYERBOTS_ROGUECOMBOACTIONS_H

#include "GenericSpellActions.h"

class PlayerbotAI;

/// A strike that gives combo points: only within reach, and not when it already has five (cmangos).
class CastComboAction : public CastMeleeSpellAction
{
public:
    /// The action with this name.
    CastComboAction(PlayerbotAI* botAI, std::string const name) : CastMeleeSpellAction(botAI, name) {}

    /// Yes with fewer than five.
    bool isUseful() override;
};

/// The bot makes combo points with Sinister Strike.
class CastSinisterStrikeAction : public CastComboAction
{
public:
    /// For the spell "sinister strike".
    CastSinisterStrikeAction(PlayerbotAI* botAI) : CastComboAction(botAI, "sinister strike") {}
};

/// The bot makes combo points with Mutilate.
class CastMutilateAction : public CastComboAction
{
public:
    /// For the spell "mutilate".
    CastMutilateAction(PlayerbotAI* botAI) : CastComboAction(botAI, "mutilate") {}
};

/// The bot makes combo points with Riposte.
class CastRiposteAction : public CastComboAction
{
public:
    /// For the spell "riposte".
    CastRiposteAction(PlayerbotAI* botAI) : CastComboAction(botAI, "riposte") {}
};

/// The bot makes combo points with Gouge.
class CastGougeAction : public CastComboAction
{
public:
    /// For the spell "gouge".
    CastGougeAction(PlayerbotAI* botAI) : CastComboAction(botAI, "gouge") {}
};

/// Puts the poison of the off hand on the enemy for sure.
class CastShivAction : public CastMeleeSpellAction
{
public:
    /// For the spell "shiv".
    CastShivAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "shiv") {}
    /// Casts it.
    bool Execute(Event event) override;
};

/// On another enemy than the target, so that the bot has one attacker less for some seconds.
class CastGougeOnAttackerAction : public CastSpellAction
{
public:
    /// For the spell "gouge".
    CastGougeOnAttackerAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "gouge") {}

    /// Its name: "gouge on attacker".
    std::string const getName() override { return "gouge on attacker"; }
    /// The other enemy.
    Unit* GetTarget() override { return FindTarget(botAI); }
    /// Casts it.
    bool Execute(Event event) override;

    /// Another attacker in front of the bot that is no boss, or nullptr.
    static Unit* FindTarget(PlayerbotAI* botAI);
};

/// The bot makes combo points with Backstab.
class CastBackstabAction : public CastComboAction
{
public:
    /// For the spell "backstab".
    CastBackstabAction(PlayerbotAI* botAI) : CastComboAction(botAI, "backstab") {}
};

/// The bot makes combo points with Hemorrhage.
class CastHemorrhageAction : public CastComboAction
{
public:
    /// For the spell "hemorrhage".
    CastHemorrhageAction(PlayerbotAI* botAI) : CastComboAction(botAI, "hemorrhage") {}
};

/// The bot makes combo points with Ghostly Strike.
class CastGhostlyStrikeAction : public CastComboAction
{
public:
    /// For the spell "ghostly strike".
    CastGhostlyStrikeAction(PlayerbotAI* botAI) : CastComboAction(botAI, "ghostly strike") {}
};

#endif
