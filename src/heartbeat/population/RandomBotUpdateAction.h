/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RANDOMBOTUPDATEACTION_H
#define PLAYERBOTS_RANDOMBOTUPDATEACTION_H

#include "Action.h"

class PlayerbotAI;

/// Lets the manager of the random bots look at this bot.
class RandomBotUpdateAction : public Action
{
public:
    /// The action "random bot update" of a bot.
    RandomBotUpdateAction(PlayerbotAI* botAI) : Action(botAI, "random bot update") {}

    /// Lets the manager look at it, but not at a bot in the group of a player.
    bool Execute(Event event) override;
    /// Yes when it is time for it.
    bool isUseful() override;
};

#endif
