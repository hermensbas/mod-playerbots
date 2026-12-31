/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BUYFAILEDACTION_H
#define PLAYERBOTS_BUYFAILEDACTION_H

#include "Action.h"

class PlayerbotAI;

/// Tells the player why a vendor did not sell something (cmangos).
class BuyFailedAction : public Action
{
public:
    BuyFailedAction(PlayerbotAI* botAI) : Action(botAI, "buy failed") {}

    bool Execute(Event event) override;
};

#endif
