/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RTIACTION_H
#define PLAYERBOTS_RTIACTION_H

#include "Action.h"

class PlayerbotAI;

/// The order "rti": which icon the bot fights, or takes out of the fight.
class RtiAction : public Action
{
public:
    /// The action "rti" of a bot.
    RtiAction(PlayerbotAI* botAI) : Action(botAI, "rti") {}

    /// Shows or changes the icon.
    bool Execute(Event event) override;

private:
    /// Adds the icon, and the enemy that has it.
    void AppendRti(std::ostringstream& out, std::string const type);
};

/// Puts an icon on the enemy with the least health.
class MarkRtiAction : public Action
{
public:
    /// The action "mark rti" of a bot.
    MarkRtiAction(PlayerbotAI* botAI) : Action(botAI, "mark rti") {}

    /// Gives the icon to an enemy that has none yet.
    bool Execute(Event event) override;
};

#endif
