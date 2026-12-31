/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_USEPOTIONSSTRATEGY_H
#define PLAYERBOTS_USEPOTIONSSTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// The bot uses potions and healthstones in need.
class UsePotionsStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    UsePotionsStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "potions".
    std::string const getName() override { return "potions"; }
};

/// The bombs, grenades and sapper charges of an engineer. In cmangos they belong to the strategy "aoe" of each class.
class ExplosivesStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    ExplosivesStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// What it is for: fights.
    uint32 GetType() const override { return STRATEGY_TYPE_COMBAT; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "explosives".
    std::string const getName() override { return "explosives"; }
};

#endif
