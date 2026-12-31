/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BUYBACKACTION_H
#define PLAYERBOTS_BUYBACKACTION_H

#include "Action.h"

class PlayerbotAI;

/// From cmangos: "bb [item]" buys back what the bot sold, "bb" the last item.
class BuyBackAction : public Action
{
public:
    /// The action "bb" of a bot.
    BuyBackAction(PlayerbotAI* botAI) : Action(botAI, "bb") {}

    /// Buys it back.
    bool Execute(Event event) override;
};

#endif
