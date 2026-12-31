/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PALADINPULLSTRATEGY_H
#define PLAYERBOTS_PALADINPULLSTRATEGY_H

#include "PullStrategy.h"

/// How a paladin pulls: with Judgement of Light.
class PaladinPullStrategy : public PullStrategy
{
public:
    /// The strategy "judgement of light" of a bot.
    PaladinPullStrategy(PlayerbotAI* botAI) : PullStrategy(botAI, "judgement of light", "seal of righteousness") {}

    /// With a taunt when it is a tank and the spell is ready.
    std::string GetPullActionName() const override;
    /// A tank does nothing before it.
    std::string GetPreActionName() const override;
};

#endif
