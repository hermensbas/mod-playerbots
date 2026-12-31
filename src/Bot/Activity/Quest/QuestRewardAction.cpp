/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "QuestRewardAction.h"

#include <map>

#include "Event.h"
#include "Playerbots.h"

std::string QuestRewardValue::GetChoice(PlayerbotAI* botAI)
{
    std::string const choice = botAI->GetAiObjectContext()->GetValue<std::string>("quest reward")->Get();
    return choice.empty() ? sPlayerbotAIConfig.AutoPickReward : choice;
}

bool QuestRewardAction::Execute(Event event)
{
    static std::map<std::string, std::string> const CHOICES = {
        {"auto", "yes"}, {"list", "no"}, {"ask", "ask"}, {"reset", ""}};
    std::string const text = event.getParam();
    auto const choice = CHOICES.find(text);
    if (choice != CHOICES.end())
    {
        SET_AI_VALUE(std::string, "quest reward", choice->second);
    }
    else if (text != "?")
    {
        botAI->TellError("Say: quest reward auto, list, ask, reset or ?");
        return false;
    }

    std::string const now = QuestRewardValue::GetChoice(botAI);
    botAI->TellMaster(now == "yes"  ? "I choose my reward myself"
                      : now == "no" ? "I show you all rewards, and you choose"
                                    : "I ask you when more than one reward is good for me");
    return true;
}
