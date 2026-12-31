/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "UseFoodStrategy.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"

namespace
{
constexpr uint32 SPELL_CANNIBALIZE = 20577;
}

void UseFoodStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    Strategy::InitTriggers(triggers);

    if (botAI->GetBot()->HasSpell(SPELL_CANNIBALIZE))
    {
        triggers.push_back(new TriggerNode("cannibalize", {NextAction("cannibalize", ACTION_BESIDE_RPG)}));
    }

    if (botAI->HasCheat(BotCheatMask::food))
    {
        triggers.push_back(new TriggerNode("medium health", {NextAction("eat", 4.1f)}));
        triggers.push_back(new TriggerNode("high mana", {NextAction("drink", 4.2f)}));
    }
    else
    {
        triggers.push_back(new TriggerNode("low health", {NextAction("eat", 4.1f)}));
        triggers.push_back(new TriggerNode("medium mana", {NextAction("drink", 4.2f)}));
    }
}
