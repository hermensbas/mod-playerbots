/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_AREATRIGGERACTION_H
#define PLAYERBOTS_AREATRIGGERACTION_H

#include "MovementActions.h"

class PlayerbotAI;

/// The leader went through an entrance: the bot walks to it.
class ReachAreaTriggerAction : public MovementAction
{
public:
    /// The action "reach area trigger" of a bot.
    ReachAreaTriggerAction(PlayerbotAI* botAI) : MovementAction(botAI, "reach area trigger") {}

    /// Finds the entrance, and walks to it.
    bool Execute(Event event) override;
};

/// The bot goes through the entrance that it walked to.
class AreaTriggerAction : public MovementAction
{
public:
    /// The action "area trigger" of a bot.
    AreaTriggerAction(PlayerbotAI* botAI) : MovementAction(botAI, "area trigger") {}

    /// Goes through.
    bool Execute(Event event) override;
};

#endif
