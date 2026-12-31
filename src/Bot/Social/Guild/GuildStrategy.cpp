/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GuildStrategy.h"
#include "Playerbots.h"

void GuildStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(new TriggerNode("random", { NextAction("offer petition nearby", ACTION_BESIDE_RPG) }));
    triggers.push_back(new TriggerNode("random", { NextAction("guild manage nearby", ACTION_BESIDE_RPG) }));
    triggers.push_back(new TriggerNode("petition signed", { NextAction("turn in petition", 10.0f) }));
    triggers.push_back(new TriggerNode("buy tabard", { NextAction("buy tabard", 10.0f) }));
    triggers.push_back(new TriggerNode("leave large guild", { NextAction("guild leave", ACTION_BESIDE_RPG) }));

    // The work for the leader of the guild.
    triggers.push_back(new TriggerNode("very often", { NextAction("guild accept quest order", 11.0f) }));
    triggers.push_back(new TriggerNode("very often", { NextAction("guild craft order", 10.0f) }));
    triggers.push_back(new TriggerNode("very often", { NextAction("guild share item", 9.0f) }));
    triggers.push_back(new TriggerNode("random", { NextAction("buy guild bank tab", ACTION_BESIDE_RPG) }));
    triggers.push_back(new TriggerNode("often", { NextAction("guild auction buy", ACTION_BESIDE_RPG) }));
}
