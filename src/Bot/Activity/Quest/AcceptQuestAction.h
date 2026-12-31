/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ACCEPTQUESTACTION_H
#define PLAYERBOTS_ACCEPTQUESTACTION_H

#include "QuestAction.h"

class Quest;
class PlayerbotAI;
class WorldObject;

/// The bot takes every quest that it is offered.
class AcceptAllQuestsAction : public QuestAction
{
public:
    AcceptAllQuestsAction(PlayerbotAI* botAI, std::string const name = "accept all quests") : QuestAction(botAI, name)
    {
    }

protected:
    bool ProcessQuest(Quest const* quest, Object* questGiver) override;
};

/// The order "accept": the bot takes one quest, or all.
class AcceptQuestAction : public AcceptAllQuestsAction
{
public:
    AcceptQuestAction(PlayerbotAI* botAI) : AcceptAllQuestsAction(botAI, "accept quest") {}
    bool Execute(Event event) override;
};

/// The bot takes a quest that somebody shares.
class AcceptQuestShareAction : public Action
{
public:
    AcceptQuestShareAction(PlayerbotAI* botAI, std::string const name = "accept quest share") : Action(botAI, name) {}
    bool Execute(Event event) override;

protected:
    // The one who shares the quest is the "divider" of the bot.
    bool AcceptSharedQuest(uint32 questId);
};

/// A quest that anybody in the group shares (cmangos). "accept quest share" only sees what the player of the bot
/// shares.
class QuestDetailsAction : public AcceptQuestShareAction
{
public:
    QuestDetailsAction(PlayerbotAI* botAI) : AcceptQuestShareAction(botAI, "quest details") {}
    bool Execute(Event event) override;
};

/// The bot joins a quest that a member of its group has started.
class ConfirmQuestAction : public Action
{
public:
    ConfirmQuestAction(PlayerbotAI* botAI) : Action(botAI, "confirm quest") {}
    bool Execute(Event event);
};

#endif
