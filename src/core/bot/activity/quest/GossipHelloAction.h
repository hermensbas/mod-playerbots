/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GOSSIPHELLOACTION_H
#define PLAYERBOTS_GOSSIPHELLOACTION_H

#include "Action.h"

class PlayerbotAI;

/// The bot talks to a creature, and chooses from its menu.
class GossipHelloAction : public Action
{
public:
    /// The action "gossip hello" of a bot.
    GossipHelloAction(PlayerbotAI* botAI) : Action(botAI, "gossip hello") {}

    /// Talks to the creature, or chooses the line that the player named.
    bool Execute(Event event) override;
    // Overload for direct usage
    /// The same for this creature, and for this line of its menu. `silent`: tells its player nothing.
    bool Execute(ObjectGuid guid, int32 menuToSelect, bool silent = false);

private:
    /// Tells its player the text and all lines of the menu.
    void TellGossipMenus();
    /// Chooses a line of the menu. `silent`: it does not tell when there is no such line.
    bool ProcessGossip(int32 menuToSelect, bool silent);
    /// Tells its player what the creature says.
    void TellGossipText(uint32 textId);
};

#endif
