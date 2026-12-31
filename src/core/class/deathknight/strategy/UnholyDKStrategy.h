/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_UNHOLYDKSTRATEGY_H
#define PLAYERBOTS_UNHOLYDKSTRATEGY_H

#include "GenericDKStrategy.h"

class PlayerbotAI;

/// An unholy death knight: damage near the enemy, with a ghoul.
class UnholyDKStrategy : public GenericDKStrategy
{
public:
    /// The strategy of a bot.
    UnholyDKStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "unholy".
    std::string const getName() override { return "unholy"; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
    /// What it is for: damage, melee combat.
    uint32 GetType() const override { return STRATEGY_TYPE_DPS | STRATEGY_TYPE_MELEE; }
};

/// An unholy death knight against several enemies.
class UnholyDKAoeStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    UnholyDKAoeStrategy(PlayerbotAI* botAI) : CombatStrategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "unholy aoe".
    std::string const getName() override { return "unholy aoe"; }
};

#endif
