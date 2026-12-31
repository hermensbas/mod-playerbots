/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TELLMASTERACTION_H
#define PLAYERBOTS_TELLMASTERACTION_H

#include "MovementActions.h"

class PlayerbotAI;

/// The bot tells its player a fixed text.
class TellMasterAction : public Action
{
public:
    /// `text`: what the bot says.
    TellMasterAction(PlayerbotAI* botAI, std::string const text) : Action(botAI, "tell master"), text(text) {}

    /// Says it.
    bool Execute(Event event) override;

private:
    std::string const text;
};

/// The bot asks its player to wait.
class OutOfReactRangeAction : public MovementAction
{
public:
    /// The action "tell out of react range" of a bot.
    OutOfReactRangeAction(PlayerbotAI* botAI) : MovementAction(botAI, "tell out of react range") {}

    /// Says it.
    bool Execute(Event event) override;
    /// Yes when it could follow, and its player is far away.
    bool isUseful() override;
};

#endif
