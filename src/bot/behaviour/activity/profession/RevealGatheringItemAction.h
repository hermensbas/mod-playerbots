/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_REVEALGATHERINGITEMACTION_H
#define PLAYERBOTS_REVEALGATHERINGITEMACTION_H

#include "Action.h"

class PlayerbotAI;

/// The bot tells its group about things to gather near it.
class RevealGatheringItemAction : public Action
{
public:
    /// The action "reveal gathering item" of a bot.
    RevealGatheringItemAction(PlayerbotAI* botAI) : Action(botAI, "reveal gathering item") {}

    /// Says and pings one herb, vein or chest near the group.
    bool Execute(Event event) override;
};

#endif
