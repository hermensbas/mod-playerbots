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
    CombatStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    uint32 GetType() const override { return STRATEGY_TYPE_COMBAT; }
};

/// The bot leaves fire and other harmful places on the ground.
class AvoidAoeStrategy : public Strategy
{
public:
    explicit AvoidAoeStrategy(PlayerbotAI* botAI);
    const std::string getName() override { return "avoid aoe"; }
    std::vector<NextAction> getDefaultActions() override;
    void InitMultipliers(std::vector<Multiplier*>& multipliers) override;
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// A tank turns its enemy away from the group.
class TankFaceStrategy : public Strategy
{
public:
    explicit TankFaceStrategy(PlayerbotAI* botAI);
    const std::string getName() override { return "tank face"; }
    std::vector<NextAction> getDefaultActions() override;
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// In a fight the bots keep some distance from each other.
class CombatFormationStrategy : public Strategy
{
public:
    CombatFormationStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}
    const std::string getName() override { return "formation"; }
    std::vector<NextAction> getDefaultActions() override;
};

#endif
