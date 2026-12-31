/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGDOGRINDNEAR_H
#define PLAYERBOTS_NEWRPGDOGRINDNEAR_H

#include "NewRpgBaseAction.h"

/// The bot fights creatures around the place where it is.
class NewRpgDoGrindNearAction : public NewRpgBaseAction
{
public:
    /// The action "new rpg do grind near" of a bot.
    NewRpgDoGrindNearAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg do grind near") {}
    /// Walks around, and lets the strategy "grind" find the enemies.
    bool Execute(Event event) override;
};

#endif
