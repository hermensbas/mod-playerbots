/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WARRIORPULLSTRATEGY_H
#define PLAYERBOTS_WARRIORPULLSTRATEGY_H

#include "PullStrategy.h"

/// How a warrior pulls: with Shoot.
class WarriorPullStrategy : public PullStrategy
{
public:
    /// The strategy "shoot" of a bot.
    WarriorPullStrategy(PlayerbotAI* botAI) : PullStrategy(botAI, "shoot") {}

    /// With Heroic Throw when it is ready.
    std::string GetPullActionName() const override;
};

#endif
