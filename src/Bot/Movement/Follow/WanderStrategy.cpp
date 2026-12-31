/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "WanderStrategy.h"

void WanderStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    // Before grinding and visits to NPCs. In cmangos before everything else: on a long way back to its player a bot would
    // not eat then.
    constexpr float COME_BACK = 4.05f;
    constexpr float NOTHING_ELSE = 0.1f;
    triggers.push_back(new TriggerNode("wander far", { NextAction("follow", COME_BACK) }));
    triggers.push_back(new TriggerNode("wander medium", { NextAction("follow", NOTHING_ELSE) }));
    triggers.push_back(new TriggerNode("wander near", { NextAction("stop follow", NOTHING_ELSE) }));
}
