/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LOGLEVELACTION_H
#define PLAYERBOTS_LOGLEVELACTION_H

#include "Action.h"
#include "LogCommon.h"

class PlayerbotAI;

/// The order "log": shows or changes the log level of the bot.
class LogLevelAction : public Action
{
public:
    /// The action "log" of a bot.
    LogLevelAction(PlayerbotAI* botAI) : Action(botAI, "log") {}

    /// Shows it, or sets a new one.
    bool Execute(Event event) override;

public:
    /// The name of the level.
    static std::string const logLevel2string(LogLevel level);
    /// The level with this name.
    static LogLevel string2logLevel(std::string const level);
};

#endif
