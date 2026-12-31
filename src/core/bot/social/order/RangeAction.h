/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RANGEACTION_H
#define PLAYERBOTS_RANGEACTION_H

#include "Action.h"

class PlayerbotAI;

/// The order "range": the distances that the bot keeps.
class RangeAction : public Action
{
public:
    /// The action "range" of a bot.
    RangeAction(PlayerbotAI* botAI) : Action(botAI, "range") {}

    /// Reads the order: shows or changes a distance.
    bool Execute(Event event) override;

private:
    /// Shows one distance, and whether it is the one of the settings.
    void PrintRange(std::string const type);
};

#endif
