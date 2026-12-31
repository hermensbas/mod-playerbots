/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_POSITIONACTION_H
#define PLAYERBOTS_POSITIONACTION_H

#include "MovementActions.h"

class PlayerbotAI;

/// The order "position": remembers, shows or forgets a place with a name.
class PositionAction : public Action
{
public:
    /// The action "position" of a bot.
    PositionAction(PlayerbotAI* botAI) : Action(botAI, "position") {}

    /// Reads the order and does it.
    bool Execute(Event event) override;
};

/// The bot goes to a place with a name.
class MoveToPositionAction : public MovementAction
{
public:
    /// `qualifier`: the name of the place. `idle`: as a movement for a quiet moment.
    MoveToPositionAction(PlayerbotAI* botAI, std::string const name, std::string const qualifier, bool idle = false)
        : MovementAction(botAI, name), qualifier(qualifier), idle(idle)
    {
    }

    /// Goes there, and travels when it is far.
    bool Execute(Event event) override;
    /// Yes when there is such a place, and the bot is not there.
    bool isUseful() override;

protected:
    std::string const qualifier;
    bool idle;
};

/// The bot goes back to the place that it guards.
class GuardAction : public MoveToPositionAction
{
public:
    /// The action "move to position" of a bot.
    GuardAction(PlayerbotAI* botAI) : MoveToPositionAction(botAI, "move to position", "guard") {}

    /// Yes when the bot is away from it. In a fight it may leave the place for an enemy that is near.
    bool isUseful() override;
};

/// The bot goes back to the place where it should stay.
class ReturnToStayPositionAction : public MoveToPositionAction
{
public:
    /// The action "move to position" of a bot.
    ReturnToStayPositionAction(PlayerbotAI* botAI) : MoveToPositionAction(botAI, "move to position", "stay") {}
    /// Yes when there is such a place. Sets it when there is none yet.
    virtual bool isPossible();
};

/// Chooses a point near the place to return to.
class SetReturnPositionAction : public Action
{
public:
    /// The action "set return position" of a bot.
    SetReturnPositionAction(PlayerbotAI* botAI) : Action(botAI, "set return position") {}

    /// Chooses the point.
    bool Execute(Event event) override;
    /// Yes when there is a place to return to, and no point yet.
    bool isUseful() override;
};

/// The bot goes back to the place to return to.
class ReturnAction : public MoveToPositionAction
{
public:
    /// The action "return" of a bot.
    ReturnAction(PlayerbotAI* botAI) : MoveToPositionAction(botAI, "return", "return", true) {}

    /// Yes when the bot is away from the point.
    bool isUseful() override;
};

#endif
