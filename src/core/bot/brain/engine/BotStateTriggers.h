/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef _PLAYERBOT_BOTSTATETRIGGERS_H
#define _PLAYERBOT_BOTSTATETRIGGERS_H

#include "Trigger.h"
#include "Value.h"

class PlayerbotAI;

/// The first enemy attacks the bot or its group.
class CombatStartTrigger : public Trigger
{
public:
    /// The trigger "combat start" of a bot.
    CombatStartTrigger(PlayerbotAI* botAI) : Trigger(botAI, "combat start") {}

    /// Yes once, when the first attacker comes.
    bool IsActive() override;

private:
    // The reactions check this 10 times a second. A search for the name of the value takes longer than the check.
    Value<GuidVector>* attackers = nullptr;
    bool hadAttackers = false;
};

#endif
