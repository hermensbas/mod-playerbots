/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CUSTOMSTRATEGY_H
#define PLAYERBOTS_CUSTOMSTRATEGY_H

#include "Strategy.h"
#include <map>

class PlayerbotAI;

/// A strategy that an owner of a server wrote in the database.
class CustomStrategy : public Strategy, public Qualified
{
public:
    /// The strategy of a bot.
    CustomStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// "custom::" and the name that the owner gave it.
    std::string const getName() override { return std::string("custom::" + qualifier); }
    /// Forgets the lines, so that they come from the database again.
    void Reset();

private:
    std::vector<std::string> actionLines;
    /// Reads the lines of this owner from the database.
    void LoadActionLines(uint32 owner);
};

#endif
