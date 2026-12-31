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
    NewRpgGoCityAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg go city") {}
    bool Execute(Event event) override;

private:
    Creature* FindNpcAtStop();
    void StartStay(NewRpgInfo::GoCity& data);
    void LookBusy(NewRpgInfo::GoCity& data, uint32 timeAtStop);
};

#endif
