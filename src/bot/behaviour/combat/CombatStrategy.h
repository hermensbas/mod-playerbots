/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_COMBATSTRATEGY_H
#define PLAYERBOTS_COMBATSTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// What every bot does in a fight.
class CombatStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    CombatStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// What it is for: fights.
    uint32 GetType() const override { return STRATEGY_TYPE_COMBAT; }
};

/// The bot leaves fire and other harmful places on the ground.
class AvoidAoeStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    explicit AvoidAoeStrategy(PlayerbotAI* botAI);
    /// Its name: "avoid aoe".
    const std::string getName() override { return "avoid aoe"; }
    /// What it does when nothing else is needed: "avoid aoe".
    std::vector<NextAction> getDefaultActions() override;
    /// Adds its multipliers.
    void InitMultipliers(std::vector<Multiplier*>& multipliers) override;
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// A tank turns its enemy away from the group.
class TankFaceStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    explicit TankFaceStrategy(PlayerbotAI* botAI);
    /// Its name: "tank face".
    const std::string getName() override { return "tank face"; }
    /// What it does when nothing else is needed: "tank face".
    std::vector<NextAction> getDefaultActions() override;
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// In a fight the bots keep some distance from each other.
class CombatFormationStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    CombatFormationStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}
    /// Its name: "formation".
    const std::string getName() override { return "formation"; }
    /// What it does when nothing else is needed: "combat formation move".
    std::vector<NextAction> getDefaultActions() override;
};

#endif
