/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_OPENITEMACTION_H
#define PLAYERBOTS_OPENITEMACTION_H

#include "UseItemAction.h"

class Player;
class Item;
class Event;

/// Containers open via CMSG_OPEN_ITEM; clam-style junk opens by using the item.
class OpenItemAction : public UseItemAction
{
public:
    /// Its name is "open item", unless a class that builds on it gives another one.
    OpenItemAction(PlayerbotAI* botAI, std::string const name = "open item") : UseItemAction(botAI, name, true) {}

    /// The main function that is executed when the action is triggered
    bool Execute(Event event) override;
    /// Always: `Execute` looks for something to open.
    bool isPossible() override { return true; }

private:
    /// Performs the action of opening the item
    void OpenItem(Item* item, uint8 bag, uint8 slot);
};

/// From cmangos: a bot that no player leads opens the clams and boxes in its bags by itself.
class OpenRandomItemAction : public OpenItemAction
{
public:
    /// The action "open random item" of a bot.
    OpenRandomItemAction(PlayerbotAI* botAI) : OpenItemAction(botAI, "open random item") {}

    /// Yes when the bot stands still, has no player and loots nothing else.
    bool isUseful() override;
};

#endif
