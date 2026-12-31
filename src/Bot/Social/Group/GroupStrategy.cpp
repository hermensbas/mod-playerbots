/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GroupStrategy.h"
#include "Playerbots.h"

void GroupStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(new TriggerNode("often", { NextAction("invite nearby", ACTION_BESIDE_RPG) }));
    triggers.push_back(new TriggerNode("random", { NextAction("invite guild", ACTION_BESIDE_RPG) }));
    triggers.push_back(new TriggerNode("seldom", { NextAction("leave far away", ACTION_BESIDE_RPG) }));
    triggers.push_back(new TriggerNode("leader is afk", { NextAction("leave far away", ACTION_BESIDE_RPG) }));
}
