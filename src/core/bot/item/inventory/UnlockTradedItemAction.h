/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_UNLOCKTRADEDITEMACTION_H
#define PLAYERBOTS_UNLOCKTRADEDITEMACTION_H

#include "Action.h"

class PlayerbotAI;

/// A rogue opens a locked box in the window of a trade.
class UnlockTradedItemAction : public Action
{
public:
    /// The action "unlock traded item" of a bot.
    UnlockTradedItemAction(PlayerbotAI* botAI) : Action(botAI, "unlock traded item") {}

    /// Opens it, when it can.
    bool Execute(Event event) override;

private:
    /// Is it a locked box, and is the skill good enough? Tells it when not.
    bool CanUnlockItem(Item* item);
    /// Casts Pick Lock on the box, and tells it.
    void UnlockItem(Item* item);
};

#endif
