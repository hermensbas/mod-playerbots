/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGGOFISH_H
#define PLAYERBOTS_NEWRPGGOFISH_H

#include "NewRpgBaseAction.h"

/// Travels to a place at the water. The strategy "fish" does the fishing there.
class NewRpgGoFishAction : public NewRpgBaseAction
{
public:
    /// The action "new rpg go fish" of a bot.
    NewRpgGoFishAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg go fish") {}
    /// Goes to the place at the water, and ends when it is no use.
    bool Execute(Event event) override;

private:
    /// Does somebody else fish at this place?
    bool IsSpotTaken(WorldPosition const& spot);
};

#endif
