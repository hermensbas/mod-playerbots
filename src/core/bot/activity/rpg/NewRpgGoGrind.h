/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGGOGRIND_H
#define PLAYERBOTS_NEWRPGGOGRIND_H

#include "NewRpgBaseAction.h"

/// The bot goes to a place with creatures to fight.
class NewRpgGoGrindAction : public NewRpgBaseAction
{
public:
    /// The action "new rpg go grind" of a bot.
    NewRpgGoGrindAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg go grind") {}
    /// Goes there, and looks for quests on arrival.
    bool Execute(Event event) override;
};

#endif
