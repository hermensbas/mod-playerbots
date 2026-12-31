/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ROGUEOPENINGACTIONS_H
#define PLAYERBOTS_ROGUEOPENINGACTIONS_H

#include "GenericSpellActions.h"

class PlayerbotAI;
class Unit;

/// Sap takes an enemy out of the fight before it begins.
class CastSapAction : public CastMeleeSpellAction
{
public:
    /// For the spell "sap".
    CastSapAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "sap") {}

    /// Its target is the value "cc target".
    Value<Unit*>* GetTargetValue() override;
    /// Always.
    bool isUseful() override { return true; }
};

/// The bot puts Garrote on its enemy.
class CastGarroteAction : public CastDebuffSpellAction
{
public:
    /// For the spell "garrote".
    CastGarroteAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "garrote", true, 8.0f) {}
};

/// The bot uses Cheap Shot against an enemy near it.
class CastCheapShotAction : public CastMeleeSpellAction
{
public:
    /// For the spell "cheap shot".
    CastCheapShotAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "cheap shot") {}
};

/// The bot uses Ambush against an enemy near it.
class CastAmbushAction : public CastMeleeSpellAction
{
public:
    /// For the spell "ambush".
    CastAmbushAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "ambush") {}
};

#endif
