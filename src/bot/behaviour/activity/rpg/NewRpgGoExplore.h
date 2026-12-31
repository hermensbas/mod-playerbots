/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGGOEXPLORE_H
#define PLAYERBOTS_NEWRPGGOEXPLORE_H

#include "NewRpgBaseAction.h"

/// Travels to an area that the bot does not know, and from there on to others nearby. The core gives the experience.
class NewRpgGoExploreAction : public NewRpgBaseAction
{
public:
    /// The action "new rpg go explore" of a bot.
    NewRpgGoExploreAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg go explore") {}
    /// Goes to the area, waits until it is discovered, and chooses the next one.
    bool Execute(Event event) override;
};

#endif
