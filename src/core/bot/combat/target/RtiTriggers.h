/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RTITRIGGERS_H
#define PLAYERBOTS_RTITRIGGERS_H

#include "GenericTriggers.h"
#include "Trigger.h"

class PlayerbotAI;

/// The bot fights, and no enemy has its icon.
class NoRtiTrigger : public Trigger
{
public:
    /// The trigger "no rti target" of a bot.
    NoRtiTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no rti target") {}

    /// Yes in a fight without such an enemy.
    bool IsActive() override;
};

/// An enemy with the icon for it should be taken out of the fight.
class RtiCcTrigger : public HasCcTargetTrigger
{
public:
    /// The trigger with this name.
    RtiCcTrigger(PlayerbotAI* botAI, std::string const name) : HasCcTargetTrigger(botAI, name) {}

    /// Yes when the spell is possible on it, and it is not held yet.
    bool IsActive() override;
};

#endif
