/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_QUESTCONFIRMACCEPTACTION_H
#define PLAYERBOTS_QUESTCONFIRMACCEPTACTION_H

#include "Player.h"
#include "PlayerbotAI.h"
#include "QuestAction.h"

class ObjectGuid;
class Quest;
class Player;
class PlayerbotAI;
class WorldObject;

/// The bot says yes when a member of its group starts a quest for all.
class QuestConfirmAcceptAction : public Action
{
public:
    /// The action "quest confirm accept" of a bot.
    QuestConfirmAcceptAction(PlayerbotAI* botAI) : Action(botAI, "quest confirm accept") {}
    /// Joins the quest, when it can take it.
    bool Execute(Event event) override;
};

#endif
