/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGGOTRAVELFLIGHT_H
#define PLAYERBOTS_NEWRPGGOTRAVELFLIGHT_H

#include "NewRpgBaseAction.h"

/// The bot goes to a flight master, and flies to another zone.
class NewRpgGoTravelFlightAction : public NewRpgBaseAction
{
public:
    /// The action "new rpg go travel flight" of a bot.
    NewRpgGoTravelFlightAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg go travel flight") {}
    /// Goes to the flight master, and waits until the flight is over.
    bool Execute(Event event) override;

protected:
};

#endif
