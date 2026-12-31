/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LISTQUESTSACTIONS_H
#define PLAYERBOTS_LISTQUESTSACTIONS_H

#include "Action.h"

class PlayerbotAI;

enum QuestListFilter
{
    QUEST_LIST_FILTER_SUMMARY = 0,
    QUEST_LIST_FILTER_COMPLETED = 1,
    QUEST_LIST_FILTER_INCOMPLETED = 2,
    QUEST_LIST_FILTER_ALL = QUEST_LIST_FILTER_COMPLETED | QUEST_LIST_FILTER_INCOMPLETED
};

/// The order "quests": shows the quests of the bot.
class ListQuestsAction : public Action
{
public:
    /// The action "quests" of a bot.
    ListQuestsAction(PlayerbotAI* botAI) : Action(botAI, "quests") {}

    /// Tells its quests: all, only those that are done, or only the others.
    bool Execute(Event event) override;

private:
    /// Tells the quests of this kind, with their number.
    void ListQuests(QuestListFilter filter);
    /// Tells the quests that are done, or the others. `silent`: only counts them.
    /// @return how many there are
    uint32 ListQuests(bool completed, bool silent);
};

#endif
