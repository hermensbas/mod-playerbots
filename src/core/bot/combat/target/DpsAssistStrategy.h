/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DPSASSISTSTRATEGY_H
#define PLAYERBOTS_DPSASSISTSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// The bot chooses its enemy as a damage dealer.
class DpsAssistStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    DpsAssistStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI) {}

    /// Its name: "dps assist".
    std::string const getName() override { return "dps assist"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The bot chooses its enemy for spells on an area.
class DpsAoeStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    DpsAoeStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI) {}

    /// Its name: "dps aoe".
    std::string const getName() override { return "dps aoe"; }
    /// What it is for: damage.
    uint32 GetType() const override { return STRATEGY_TYPE_DPS; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
