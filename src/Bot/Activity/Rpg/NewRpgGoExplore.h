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
    NewRpgGoExploreAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg go explore") {}
    bool Execute(Event event) override;
};

#endif
