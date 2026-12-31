/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ROGUEFINISHINGACTIONS_H
#define PLAYERBOTS_ROGUEFINISHINGACTIONS_H

#include "GenericSpellActions.h"

class PlayerbotAI;

/// The bot uses Eviscerate against an enemy near it.
class CastEviscerateAction : public CastMeleeSpellAction
{
public:
    /// For the spell "eviscerate".
    CastEviscerateAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "eviscerate") {}
};

/// The bot uses Slice and Dice.
class CastSliceAndDiceAction : public CastMeleeSpellAction
{
public:
    /// For the spell "slice and dice".
    CastSliceAndDiceAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "slice and dice") {}
};

/// The bot puts Expose Armor on its enemy.
class CastExposeArmorAction : public CastDebuffSpellAction
{
public:
    /// For the spell "expose armor".
    CastExposeArmorAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "expose armor", false, 25.0f) {}
};

/// The bot puts Rupture on its enemy.
class CastRuptureAction : public CastDebuffSpellAction
{
public:
    /// For the spell "rupture".
    CastRuptureAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "rupture", true, 6.0f) {}
};

/// With a throwing weapon: slows an enemy that runs away from the rogue.
class CastDeadlyThrowAction : public CastSpellAction
{
public:
    /// For the spell "deadly throw".
    CastDeadlyThrowAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "deadly throw") {}
    /// Casts it.
    bool Execute(Event event) override;
};

/// The bot uses Kidney Shot against an enemy near it.
class CastKidneyShotAction : public CastMeleeSpellAction
{
public:
    /// For the spell "kidney shot".
    CastKidneyShotAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "kidney shot") {}
};

#endif
