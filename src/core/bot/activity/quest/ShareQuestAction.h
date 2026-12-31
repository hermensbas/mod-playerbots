/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SHAREQUESTACTION_H
#define PLAYERBOTS_SHAREQUESTACTION_H

#include "Action.h"

class PlayerbotAI;

/// The order "share": the bot shares a quest with its group.
class ShareQuestAction : public Action
{
public:
    /// Its name is "share quest", unless a class that builds on it gives another one.
    ShareQuestAction(PlayerbotAI* botAI, std::string name = "share quest") : Action(botAI, name) {}
    /// Shares the quest in the link.
    bool Execute(Event event) override;
};

/// The bot shares the quests that its group does not have yet.
class AutoShareQuestAction : public ShareQuestAction
{
public:
    /// The action "auto share quest" of a bot.
    AutoShareQuestAction(PlayerbotAI* botAI) : ShareQuestAction(botAI, "auto share quest") {}
    /// Shares each quest that somebody in the group does not have and could take.
    bool Execute(Event event) override;

    /// Yes for a bot in a group that no player leads.
    bool isUseful() override;
};

#endif
