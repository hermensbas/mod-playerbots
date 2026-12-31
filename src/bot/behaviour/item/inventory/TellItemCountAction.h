/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TELLITEMCOUNTACTION_H
#define PLAYERBOTS_TELLITEMCOUNTACTION_H

#include "InventoryAction.h"

class PlayerbotAI;

/// The order "c": shows how many of an item the bot has.
class TellItemCountAction : public InventoryAction
{
public:
    /// The action "c" of a bot.
    TellItemCountAction(PlayerbotAI* botAI) : InventoryAction(botAI, "c") {}

    /// Shows them.
    bool Execute(Event event) override;
};

#endif
