/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_UNLOCKITEMACTION_H
#define PLAYERBOTS_UNLOCKITEMACTION_H

#include "Action.h"

class PlayerbotAI;

/// A rogue opens the locked boxes in its bags.
class UnlockItemAction : public Action
{
public:
    /// The action "unlock item" of a bot.
    UnlockItemAction(PlayerbotAI* botAI) : Action(botAI, "unlock item") {}

    /// Opens the first one.
    bool Execute(Event event) override;

private:
    /// Casts Pick Lock on the box, and tells it.
    void UnlockItem(Item* item);
};

#endif
