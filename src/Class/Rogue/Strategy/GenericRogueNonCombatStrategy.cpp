/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GenericRogueNonCombatStrategy.h"
#include "Playerbots.h"

GenericRogueNonCombatStrategy::GenericRogueNonCombatStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI)
{
}

void GenericRogueNonCombatStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    NonCombatStrategy::InitTriggers(triggers);

    triggers.push_back(new TriggerNode("player has flag",
                                       { NextAction("sprint", ACTION_EMERGENCY + 1) }));
    triggers.push_back(new TriggerNode("enemy flagcarrier near",
                                       { NextAction("sprint", ACTION_EMERGENCY + 2) }));

    triggers.push_back(
        new TriggerNode("main hand weapon no enchant",
                        { NextAction("use best main hand poison", ACTION_HIGH) }));

    triggers.push_back(
        new TriggerNode("off hand weapon no enchant",
                        { NextAction("use best off hand poison", ACTION_HIGH - 1) }));

    // cmangos: when it walks on. A rogue that rests after Vanish stays hidden.
    triggers.push_back(new TriggerNode("unstealth", { NextAction("unstealth", 30.0f) }));

    // Before "return to stay position", which would take the bot away from the lock.
    triggers.push_back(new TriggerNode("lockpick target", { NextAction("pick lock target", ACTION_MOVE + 1) }));

    triggers.push_back(new TriggerNode("weapon without ammo", { NextAction("equip ammo", ACTION_HIGH + 1) }));
}
