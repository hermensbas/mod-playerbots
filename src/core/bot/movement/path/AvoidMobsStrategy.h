/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_AVOIDMOBSSTRATEGY_H
#define PLAYERBOTS_AVOIDMOBSSTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// Port of cmangos AvoidMobsStrategy: marks the navmesh around hostile mobs so bots route around them.
class AvoidMobsStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    AvoidMobsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "avoid mobs".
    std::string const getName() override { return "avoid mobs"; }
};

#endif
