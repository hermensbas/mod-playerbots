/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TAXIACTION_H
#define PLAYERBOTS_TAXIACTION_H

#include "Action.h"

class PlayerbotAI;

/// The order "taxi": shows the flights, or takes one, also behind the leader.
class TaxiAction : public Action
{
public:
    /// The action "taxi" of a bot.
    TaxiAction(PlayerbotAI* botAI) : Action(botAI, "taxi") {}

    /// Reads the order and does it, or flies behind its leader.
    bool Execute(Event event) override;
};

#endif
