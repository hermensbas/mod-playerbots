/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DEMONOLOGYWARLOCKSTRATEGY_H
#define PLAYERBOTS_DEMONOLOGYWARLOCKSTRATEGY_H

#include "CombatStrategy.h"
#include "GenericWarlockStrategy.h"

class PlayerbotAI;

/// A demonology warlock: it fights together with its demon.
class DemonologyWarlockStrategy : public GenericWarlockStrategy
{
public:
    /// The strategy of a bot.
    DemonologyWarlockStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "demo".
    std::string const getName() override { return "demo"; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
};

/// As a demon the warlock runs to its enemies for Immolation Aura.
class MetaMeleeAoeStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    MetaMeleeAoeStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "meta melee".
    std::string const getName() override { return "meta melee"; }
};
#endif
