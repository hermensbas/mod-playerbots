/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TELLEMBLEMSACTION_H
#define PLAYERBOTS_TELLEMBLEMSACTION_H

#include "InventoryAction.h"

class PlayerbotAI;

/// The order "emblems": shows how many emblems the bot has.
class TellEmblemsAction : public InventoryAction
{
public:
    /// The action "emblems" of a bot.
    TellEmblemsAction(PlayerbotAI* botAI) : InventoryAction(botAI, "emblems") {}

    /// Shows them.
    bool Execute(Event event) override;
};

#endif
