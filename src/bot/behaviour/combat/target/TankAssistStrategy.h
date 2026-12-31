/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TANKASSISTSTRATEGY_H
#define PLAYERBOTS_TANKASSISTSTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// The bot chooses its enemy as a tank.
class TankAssistStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    TankAssistStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "tank assist".
    std::string const getName() override { return "tank assist"; }
    /// What it is for: tanks.
    uint32 GetType() const override { return STRATEGY_TYPE_TANK; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
