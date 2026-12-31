/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TELLREPUTATIONACTION_H
#define PLAYERBOTS_TELLREPUTATIONACTION_H

#include "Action.h"
#include <string>

struct FactionEntry;
class PlayerbotAI;

/// The order "rep": shows the reputation of the bot.
class TellReputationAction : public Action
{
public:
    /// The action "reputation" of a bot.
    TellReputationAction(PlayerbotAI* botAI) : Action(botAI, "reputation") {}

    /// Shows the one with the target or this name, or all.
    bool Execute(Event event) override;

private:
    /// The reputation with one faction as text.
    std::string BuildReputationLine(FactionEntry const* entry);
};

#endif
