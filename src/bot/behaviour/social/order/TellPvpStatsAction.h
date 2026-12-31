/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TELLPVPSTATSACTION_H
#define PLAYERBOTS_TELLPVPSTATSACTION_H

#include "Action.h"

class PlayerbotAI;

/// The order "pvp stats": shows honor, arena points and teams.
class TellPvpStatsAction : public Action
{
public:
    /// The action "tell pvp stats" of a bot.
    TellPvpStatsAction(PlayerbotAI* botAI) : Action(botAI, "tell pvp stats") {}

    /// Shows them to the one who asks.
    bool Execute(Event event) override;
};
#endif
