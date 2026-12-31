/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_QUESTREWARDACTION_H
#define PLAYERBOTS_QUESTREWARDACTION_H

#include "Action.h"
#include "Value.h"

class PlayerbotAI;

/// How this bot chooses the reward of a quest, as in Playerbots.AutoPickReward. Without a text it does as the settings.
class QuestRewardValue : public ManualSetValue<std::string>
{
public:
    QuestRewardValue(PlayerbotAI* botAI) : ManualSetValue<std::string>(botAI, "", "quest reward") {}

    static std::string GetChoice(PlayerbotAI* botAI);
};

/// The order "quest reward auto|list|ask|reset|?": who chooses the rewards (from cmangos).
class QuestRewardAction : public Action
{
public:
    QuestRewardAction(PlayerbotAI* botAI) : Action(botAI, "quest reward") {}

    bool Execute(Event event) override;
};

#endif
