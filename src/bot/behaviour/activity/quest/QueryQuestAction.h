/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_QUERYQUESTACTION_H
#define PLAYERBOTS_QUERYQUESTACTION_H

#include "Action.h"

class PlayerbotAI;

/// Shows how far the bot is with a quest.
class QueryQuestAction : public Action
{
public:
    /// The action "query quest" of a bot.
    QueryQuestAction(PlayerbotAI* botAI) : Action(botAI, "query quest") {}

    /// Tells whether the quest is done, and what is still missing.
    bool Execute(Event event) override;

private:
    /// Tells each part of the quest with its numbers.
    void TellObjectives(uint32 questId);
    /// Tells one part of a quest: how many of how many.
    void TellObjective(std::string const name, uint32 available, uint32 required);
};

#endif
