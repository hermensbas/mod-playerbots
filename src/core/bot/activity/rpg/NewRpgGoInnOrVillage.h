/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGGOINNORVILLAGE_H
#define PLAYERBOTS_NEWRPGGOINNORVILLAGE_H

#include "NewRpgBaseAction.h"

/// The bot goes to an inn or a village.
class NewRpgGoInnOrVillageAction : public NewRpgBaseAction
{
public:
    /// The action "new rpg go inn or village" of a bot.
    NewRpgGoInnOrVillageAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg go inn or village") {}
    /// Goes there, and looks for quests on arrival.
    bool Execute(Event event) override;
};

#endif
