/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GUILDBANKACTION_H
#define PLAYERBOTS_GUILDBANKACTION_H

#include "InventoryAction.h"

class GameObject;
class Item;
class PlayerbotAI;

/// The order "gb": the bot puts items into the bank of its guild.
class GuildBankAction : public InventoryAction
{
public:
    /// The action "gb" of a bot.
    GuildBankAction(PlayerbotAI* botAI) : InventoryAction(botAI, "gb") {}

    /// Reads the order, and looks for the bank.
    bool Execute(Event event) override;

private:
    /// Puts the items that the text means into this bank.
    bool Execute(std::string const text, GameObject* bank);
    /// Puts one item into the first tab, and tells it.
    bool MoveFromCharToBank(Item* item, GameObject* bank);
};

#endif
