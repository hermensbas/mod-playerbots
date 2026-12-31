/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICROGUESTRATEGY_H
#define PLAYERBOTS_GENERICROGUESTRATEGY_H

#include "CombatStrategy.h"

class PlayerbotAI;

/// What all rogues do in a fight.
class GenericRogueStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    GenericRogueStrategy(PlayerbotAI* botAI);

    /// Its name: "rogue".
    std::string const getName() override { return "rogue"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Adds its multipliers.
    void InitMultipliers(std::vector<Multiplier*>& multipliers) override;
    /// It fights near the enemy and makes damage.
    uint32 GetType() const override { return CombatStrategy::GetType() | STRATEGY_TYPE_DPS | STRATEGY_TYPE_MELEE; }
};

/// How a hidden rogue begins a fight.
class StealthedRogueStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    StealthedRogueStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "stealthed".
    std::string const getName() override { return "stealthed"; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
};

/// The rogue hides before a fight.
class StealthStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    StealthStrategy(PlayerbotAI* botAI) : Strategy(botAI) {};

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "stealth".
    std::string const getName() override { return "stealth"; }
};

/// A rogue against several enemies.
class RogueAoeStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    RogueAoeStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "aoe".
    std::string const getName() override { return "aoe"; }
};

/// A rogue uses its strong spells in hard fights.
class RogueBoostStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    RogueBoostStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "boost".
    std::string const getName() override { return "boost"; }
};

/// A rogue takes an enemy out of the fight with Sap.
class RogueCcStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    RogueCcStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "cc".
    std::string const getName() override { return "cc"; }
};

#endif
