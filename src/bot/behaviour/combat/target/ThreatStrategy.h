/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_THREATSTRATEGY_H
#define PLAYERBOTS_THREATSTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// Forbids attacks that would take the enemy away from the tank.
class ThreatMultiplier : public Multiplier
{
public:
    /// The multiplier "threat" of a bot.
    ThreatMultiplier(PlayerbotAI* botAI) : Multiplier(botAI, "threat") {}

    /// 0 for an attack when the bot has nearly as much threat as the tank, else 1.
    float GetValue(Action* action) override;
};

/// The bot takes care not to take the enemy away from the tank.
class ThreatStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    ThreatStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its multipliers.
    void InitMultipliers(std::vector<Multiplier*>& multipliers) override;
    /// Its name: "threat".
    std::string const getName() override { return "threat"; }
};

/// Forbids spells on an area.
class FocusMultiplier : public Multiplier
{
public:
    /// The multiplier "focus" of a bot.
    FocusMultiplier(PlayerbotAI* botAI) : Multiplier(botAI, "focus") {}

    /// 0 for a spell that makes threat on several enemies, else 1.
    float GetValue(Action* action) override;
};

/// The bot only attacks one enemy, and uses no spells on an area.
class FocusStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    FocusStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its multipliers.
    void InitMultipliers(std::vector<Multiplier*>& multipliers) override;
    /// Its name: "focus".
    std::string const getName() override { return "focus"; }
};

#endif
