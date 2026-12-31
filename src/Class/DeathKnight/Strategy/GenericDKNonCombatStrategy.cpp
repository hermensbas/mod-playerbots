/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GenericDKNonCombatStrategy.h"

GenericDKNonCombatStrategy::GenericDKNonCombatStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI)
{
    // No custom ActionNodeFactory needed
}

void GenericDKNonCombatStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    NonCombatStrategy::InitTriggers(triggers);

    triggers.push_back(new TriggerNode("often", { NextAction("apply stone", ACTION_NORMAL) }));
    // From cmangos: the word of a player, and by itself near a runeforge. Above the RPG actions (4.5).
    triggers.push_back(new TriggerNode("runeforge", { NextAction("runeforge", ACTION_PASSTHROUGH) }));
    triggers.push_back(new TriggerNode("can runeforge", { NextAction("runeforge", 6.0f) }));
    triggers.push_back(
        new TriggerNode("horn of winter", { NextAction("horn of winter", 21.0f) }));
    // From cmangos
    triggers.push_back(new TriggerNode("raise dead", { NextAction("raise dead", ACTION_NORMAL + 1) }));
    // The core makes a new ghoul aggressive.
    triggers.push_back(new TriggerNode("new pet", { NextAction("set pet stance", 60.0f),
                                                    NextAction("toggle pet spell", 60.0f) }));
    triggers.push_back(
        new TriggerNode("bone shield", { NextAction("bone shield", 21.0f) }));
}
