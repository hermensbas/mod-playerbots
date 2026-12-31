/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GenericHunterNonCombatStrategy.h"
#include "Playerbots.h"

GenericHunterNonCombatStrategy::GenericHunterNonCombatStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI)
{
    // No custom ActionNodeFactory needed
}

void GenericHunterNonCombatStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    NonCombatStrategy::InitTriggers(triggers);

    triggers.push_back(new TriggerNode("trueshot aura", { NextAction("trueshot aura", ACTION_NORMAL + 1) }));
    triggers.push_back(new TriggerNode("often", { NextAction("apply stone", ACTION_NORMAL),
                                                  NextAction("apply oil", ACTION_NORMAL) }));
    triggers.push_back(new TriggerNode("low ammo", { NextAction("say::low ammo", ACTION_NORMAL) }));
    triggers.push_back(new TriggerNode("no track", { NextAction("track humanoids", ACTION_NORMAL) }));
    triggers.push_back(new TriggerNode("stealthed nearby", { NextAction("flare", ACTION_NORMAL + 3) }));
    triggers.push_back(new TriggerNode("cheetah with flag", { NextAction("aspect of the cheetah", ACTION_HIGH + 6) }));
    triggers.push_back(new TriggerNode("cheetah without flag",
                                       { NextAction("remove aspect of the cheetah", ACTION_HIGH + 7) }));
    triggers.push_back(new TriggerNode("no ammo", { NextAction("equip ammo", ACTION_HIGH + 1) }));
    triggers.push_back(new TriggerNode("feign death over", { NextAction("end feign death", ACTION_EMERGENCY) }));
}

void HunterPetStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(new TriggerNode("no pet", { NextAction("call pet", 60.0f) }));
    triggers.push_back(new TriggerNode("has pet", { NextAction("toggle pet spell", 60.0f) }));
    triggers.push_back(new TriggerNode("new pet", { NextAction("set pet stance", 60.0f),
                                                    NextAction("toggle pet spell", 60.0f) }));
    triggers.push_back(new TriggerNode("pet not happy", { NextAction("feed pet", 60.0f) }));
    triggers.push_back(new TriggerNode("hunters pet medium health", { NextAction("mend pet", 60.0f) }));
    triggers.push_back(new TriggerNode("hunters pet dead", { NextAction("revive pet", 60.0f) }));
}
