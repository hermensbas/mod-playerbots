/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef _PLAYERBOT_BOTSTATEACTIONS_H
#define _PLAYERBOT_BOTSTATEACTIONS_H

#include "Action.h"

class PlayerbotAI;

/// Stops a waiting time or a cast when a fight begins, so that the bot reacts at once.
class WakeOnCombatStartAction : public Action
{
public:
    /// The action "wake on combat start" of a bot.
    WakeOnCombatStartAction(PlayerbotAI* botAI) : Action(botAI, "wake on combat start") {}

    /// Ends the waiting time, or the cast.
    bool Execute(Event event) override;
    /// Yes when the bot waits or casts something, and does not fight yet.
    bool isUseful() override;

private:
    /// Does the bot cast something while somebody attacks it?
    bool IsCastInTheWay();
};

#endif
