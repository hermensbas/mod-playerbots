/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CASTTIMESTRATEGY_H
#define PLAYERBOTS_CASTTIMESTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// Forbids a long cast on an enemy that dies soon.
class CastTimeMultiplier : public Multiplier
{
public:
    /// The multiplier "cast time" of a bot.
    CastTimeMultiplier(PlayerbotAI* botAI) : Multiplier(botAI, "cast time") {}

    /// 0 for a long cast on an enemy that is nearly dead, else 1.
    float GetValue(Action* action) override;
};

/// The bot starts no long cast on an enemy that dies soon.
class CastTimeStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    CastTimeStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its multipliers.
    void InitMultipliers(std::vector<Multiplier*>& multipliers) override;
    /// Its name: "cast time".
    std::string const getName() override { return "cast time"; }
};

#endif
