/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FOCUSTARGETSTRATEGY_H
#define PLAYERBOTS_FOCUSTARGETSTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// The bot heals only the members that a player chose.
class FocusHealTargetsStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    FocusHealTargetsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}
    /// Its name: "focus heal targets".
    std::string const getName() override { return "focus heal targets"; }
};

#endif
