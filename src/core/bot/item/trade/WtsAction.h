/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WTSACTION_H
#define PLAYERBOTS_WTSACTION_H

#include "InventoryAction.h"

class PlayerbotAI;

/// A player offers an item in the chat: the bot says that it wants to buy it.
class WtsAction : public InventoryAction
{
public:
    /// The action "wts" of a bot.
    WtsAction(PlayerbotAI* botAI) : InventoryAction(botAI, "wts") {}

    /// Whispers how much it would pay.
    bool Execute(Event event) override;
};

#endif
