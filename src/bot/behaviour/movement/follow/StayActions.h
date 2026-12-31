/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_STAYACTIONS_H
#define PLAYERBOTS_STAYACTIONS_H

#include "MovementActions.h"

class PlayerbotAI;

/// The base for standing still.
class StayActionBase : public MovementAction
{
public:
    /// The action with this name.
    StayActionBase(PlayerbotAI* botAI, std::string const name) : MovementAction(botAI, name) {}

protected:
    /// Stops, and remembers since when it stands.
    bool Stay();
};

/// The bot stops and stays at its place.
class StayAction : public StayActionBase
{
public:
    /// The action "stay" of a bot.
    StayAction(PlayerbotAI* botAI) : StayActionBase(botAI, "stay") {}

    /// Stops.
    bool Execute(Event event) override;
    /// Yes while it moves and is not where it should stay.
    bool isUseful() override;
};

/// The bot sits down.
class SitAction : public StayActionBase
{
public:
    /// The action "sit" of a bot.
    SitAction(PlayerbotAI* botAI) : StayActionBase(botAI, "sit") {}

    /// Sits down.
    bool Execute(Event event) override;
    /// Yes when it stands still.
    bool isUseful() override;
};

#endif
