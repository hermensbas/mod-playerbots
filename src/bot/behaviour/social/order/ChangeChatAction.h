/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CHANGECHATACTION_H
#define PLAYERBOTS_CHANGECHATACTION_H

#include "Action.h"

class PlayerbotAI;

/// The order "chat": where the bot answers.
class ChangeChatAction : public Action
{
public:
    /// The action "chat" of a bot.
    ChangeChatAction(PlayerbotAI* botAI) : Action(botAI, "chat") {}

    /// Reads the order: shows or changes it.
    bool Execute(Event event) override;
    /// Yes: an order counts always.
    bool isUsefulWithoutControl() override { return true; }
};

#endif
