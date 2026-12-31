/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DRUIDPULLSTRATEGY_H
#define PLAYERBOTS_DRUIDPULLSTRATEGY_H

#include "PullStrategy.h"

/// How a druid pulls: with Faerie Fire.
class DruidPullStrategy : public PullStrategy
{
public:
    /// The strategy "faerie fire" of a bot.
    DruidPullStrategy(PlayerbotAI* botAI) : PullStrategy(botAI, "faerie fire", "dire bear form") {}

    /// With Growl when Faerie Fire is not ready.
    std::string GetPullActionName() const override;
    /// A druid without a form for the spell does nothing before it.
    std::string GetPreActionName() const override;
};

#endif
