/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CONSERVEMANASTRATEGY_H
#define PLAYERBOTS_CONSERVEMANASTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// With little mana: forbids heals that cost too much for what they do.
class HealerAutoSaveManaMultiplier : public Multiplier
{
public:
    /// The multiplier "save mana" of a bot.
    HealerAutoSaveManaMultiplier(PlayerbotAI* botAI) : Multiplier(botAI, "save mana") {}

    /// 0 for a heal that is too expensive now, else 1.
    float GetValue(Action* action) override;
};

/// A healer saves its mana.
class HealerAutoSaveManaStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    HealerAutoSaveManaStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its multipliers.
    void InitMultipliers(std::vector<Multiplier*>& multipliers) override;
    /// Its name: "save mana".
    std::string const getName() override { return "save mana"; }
};

#endif
