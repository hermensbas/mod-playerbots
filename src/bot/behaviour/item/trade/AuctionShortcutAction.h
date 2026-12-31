/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_AUCTIONSHORTCUTACTION_H
#define PLAYERBOTS_AUCTIONSHORTCUTACTION_H

#include "Action.h"
#include "Event.h"
#include "PlayerbotAI.h"

/// "ah [item] 5g" and "ah bid [item] 5g", as in cmangos: the short form of "auction add" and "auction bid".
class AuctionShortcutAction : public Action
{
public:
    /// The action "ah" of a bot.
    AuctionShortcutAction(PlayerbotAI* botAI) : Action(botAI, "ah") {}

    /// Gives it to the action "auction".
    bool Execute(Event event) override
    {
        std::string const text = event.getParam();
        bool const isWhole = text.empty() || text.starts_with("bid ");
        return botAI->DoSpecificAction("auction", Event("ah", isWhole ? text : "add " + text, event.getOwner()), true);
    }
};

#endif
