/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DEATHKNIGHTPULLSTRATEGY_H
#define PLAYERBOTS_DEATHKNIGHTPULLSTRATEGY_H

#include "PullStrategy.h"

/// How a death knight pulls: with Icy Touch.
class DeathKnightPullStrategy : public PullStrategy
{
public:
    /// The strategy "icy touch" of a bot.
    DeathKnightPullStrategy(PlayerbotAI* botAI) : PullStrategy(botAI, "icy touch") {}

    /// With a taunt when the enemy already fights somebody else.
    std::string GetPullActionName() const override;
};

#endif
