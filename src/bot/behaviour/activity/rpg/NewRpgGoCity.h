/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGGOCITY_H
#define PLAYERBOTS_NEWRPGGOCITY_H

#include "NewRpgBaseAction.h"

/// Travels to a city, and walks there from one place to the next: a bank, a mailbox, an auctioneer, a trainer.
class NewRpgGoCityAction : public NewRpgBaseAction
{
public:
    /// The action "new rpg go city" of a bot.
    NewRpgGoCityAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg go city") {}
    /// Goes to the next stop in the city, stays there for some time, and does its errands.
    bool Execute(Event event) override;

private:
    /// The nearest creature with a service for which the bot came.
    Creature* FindNpcAtStop();
    /// Begins the stay at a stop: how long, and with a sound now and then.
    void StartStay(NewRpgInfo::GoCity& data);
    /// Moves, speaks or makes a sound from time to time during its stay.
    void LookBusy(NewRpgInfo::GoCity& data, uint32 timeAtStop);
};

#endif
