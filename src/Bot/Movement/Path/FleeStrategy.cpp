/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "FleeStrategy.h"
#include "Playerbots.h"

void FleeStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    // Below the emergency abilities of the classes (last stand, divine shield, ice block): the bot uses those first,
    // and runs when it has none left. In cmangos running away goes first (ACTION_EMERGENCY + 9).
    triggers.push_back(new TriggerNode("panic", { NextAction("flee from enemies", ACTION_EMERGENCY - 1) }));
    triggers.push_back(new TriggerNode("outnumbered", { NextAction("flee from enemies", ACTION_EMERGENCY - 1) }));
}
