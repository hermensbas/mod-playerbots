/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LFGSTRATEGY_H
#define PLAYERBOTS_LFGSTRATEGY_H

#include "PassThroughStrategy.h"

/// The bot uses the dungeon finder.
class LfgStrategy : public PassThroughStrategy
{
public:
    /// The strategy of a bot.
    LfgStrategy(PlayerbotAI* botAI);

    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "lfg".
    std::string const getName() override { return "lfg"; }
};

#endif
