/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_KEEPITEMACTION_H
#define PLAYERBOTS_KEEPITEMACTION_H

#include "InventoryAction.h"

class PlayerbotAI;

/// From cmangos: "keep [item]", "keep need|greed|equip|bag|none [item]" and "keep ?".
class KeepItemAction : public InventoryAction
{
public:
    /// The action "keep" of a bot.
    KeepItemAction(PlayerbotAI* botAI) : InventoryAction(botAI, "keep") {}

    /// Reads the order: what the bot should do with this item from now on.
    bool Execute(Event event) override;
};

#endif
