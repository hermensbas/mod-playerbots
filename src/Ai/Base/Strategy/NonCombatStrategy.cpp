/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NonCombatStrategy.h"

void NonCombatStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(new TriggerNode("random", { NextAction("clean quest log", 1.0f) }));
    triggers.push_back(new TriggerNode("timer", { NextAction("check mount state", 1.0f) }));
    triggers.push_back(new TriggerNode("can join group ritual", { NextAction("join group ritual", 40.0f) }));
    triggers.push_back(new TriggerNode("can use group ritual", { NextAction("use group ritual", 22.0f) }));
}

void CollisionStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(
        new TriggerNode("collision", { NextAction("move out of collision", ACTION_BESIDE_RPG) }));
}

void MountStrategy::InitTriggers(std::vector<TriggerNode*>& /*triggers*/)
{
}

void WorldBuffStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(
        new TriggerNode(
            "need world buff",
            {
                NextAction("world buff", ACTION_BESIDE_RPG)
            }
        )
    );
}

// From cmangos. The fight engine has it too, because a bot does not fight with its fishing pole.
void FishStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(new TriggerNode("can join fishing", { NextAction("join fishing", 11.0f) }));
    triggers.push_back(
        new TriggerNode("can fish", { NextAction("move to fish", 5.0f), NextAction("fish", 10.0f) }));
    triggers.push_back(new TriggerNode("can open fishing bobber", { NextAction("use fishing bobber", 99.0f) }));
    triggers.push_back(new TriggerNode("done fishing", { NextAction("put away fishing pole", 99.0f) }));
}
