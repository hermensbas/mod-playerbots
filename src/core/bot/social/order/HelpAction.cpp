/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "HelpAction.h"
#include "AiObjectContext.h"
#include "ChatCommandHandlerStrategy.h"
#include "ChatTriggerContext.h"
#include "Event.h"
#include "Playerbots.h"

bool HelpAction::Execute(Event /*event*/)
{
    TellChatCommands();
    TellStrategies();
    return true;
}

void HelpAction::TellChatCommands()
{
    // The words that the strategy "chat" listens to. One without a trigger for the chat does nothing.
    std::set<std::string> const known = ChatTriggerContext().supports();
    std::vector<TriggerNode*> triggers;
    ChatCommandHandlerStrategy(botAI).InitTriggers(triggers);

    std::set<std::string> commands;
    for (TriggerNode* trigger : triggers)
    {
        if (known.contains(trigger->getName()))
        {
            commands.insert(trigger->getName());
        }

        delete trigger;
    }

    // This one is in the strategy of the class.
    if (bot->IsClass(CLASS_DEATH_KNIGHT))
    {
        commands.insert("runeforge");
    }

    TellList("Whisper any of", commands);
    botAI->TellMaster("Also a link to an item, a quest or an object");
}

void HelpAction::TellStrategies()
{
    TellList("Strategies for co, nc and de", botAI->GetAiObjectContext()->GetSupportedStrategies());
}

void HelpAction::TellList(std::string const& title, std::set<std::string> const& words)
{
    constexpr std::size_t MAX_LENGTH = 240;
    std::string line = title + ": ";
    bool isFirst = true;
    for (std::string const& word : words)
    {
        if (line.size() + word.size() + 2 > MAX_LENGTH)
        {
            botAI->TellMaster(line);
            line.clear();
            isFirst = true;
        }

        line += (isFirst ? "" : ", ") + word;
        isFirst = false;
    }

    botAI->TellMaster(line);
}
