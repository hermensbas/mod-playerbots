/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DROPQUESTACTION_H
#define PLAYERBOTS_DROPQUESTACTION_H

#include "Action.h"

class Player;
class PlayerbotAI;
class Quest;

/// The order "drop": the bot gives up a quest, or all.
class DropQuestAction : public Action
{
public:
    /// The action "drop quest" of a bot.
    DropQuestAction(PlayerbotAI* botAI) : Action(botAI, "drop quest") {}

    /// Gives up the quest in the link, or all, or all that are too easy.
    bool Execute(Event event) override;
};

/// The bot gives up quests that are no use to it any more.
class CleanQuestLogAction : public Action
{
public:
    /// The action "clean quest log" of a bot.
    CleanQuestLogAction(PlayerbotAI* botAI) : Action(botAI, "clean quest log") {}

    /// Gives up quests that are of no use any more. Never those of a player.
    bool Execute(Event event) override;
};

#endif
