/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ChangeStrategyAction.h"
#include "Event.h"
#include "PlayerbotRepository.h"
#include "Playerbots.h"
#include "StringFormat.h"

/// Helper function for prefixes used by combat and non-combat strategy commands.
static void HandleStrategyCommon(PlayerbotAI* botAI, std::string const& text, BotState state)
{
    bool isChanged = false;
    for (std::string const& part : split(text, ','))
    {
        std::string const change = Acore::String::Trim(part);
        if (change.starts_with('!'))
        {
            botAI->SelectiveResetStrategies(state);
        }

        isChanged |= change.find_first_of("+-~!") == 0;
    }

    // Once for all parts: the map waits for the database.
    if (isChanged)
    {
        PlayerbotRepository::instance().Save(botAI);
    }
}

bool ChangeCombatStrategyAction::Execute(Event event)
{
    std::string const text = event.getParam();
    botAI->ChangeStrategy(text.empty() ? getName() : text, BOT_STATE_COMBAT);
    if (event.GetSource() == "co")
    {
        HandleStrategyCommon(botAI, text, BOT_STATE_COMBAT);
    }

    return true;
}

bool ChangeNonCombatStrategyAction::Execute(Event event)
{
    std::string const text = event.getParam();

    botAI->ChangeStrategy(text, BOT_STATE_NON_COMBAT);
    if (event.GetSource() == "nc")
    {
        HandleStrategyCommon(botAI, text, BOT_STATE_NON_COMBAT);
    }

    return true;
}

bool ChangeDeadStrategyAction::Execute(Event event)
{
    std::string const text = event.getParam();
    botAI->ChangeStrategy(text, BOT_STATE_DEAD);
    return true;
}
