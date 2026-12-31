/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LOOTNONCOMBATSTRATEGY_H
#define PLAYERBOTS_LOOTNONCOMBATSTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// The bot loots what it finds near it.
class LootNonCombatStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    LootNonCombatStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "loot".
    std::string const getName() override { return "loot"; }
};

/// The bot looks for herbs, ore and skins.
class GatherStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    GatherStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "gather".
    std::string const getName() override { return "gather"; }
};

/// "get [object]" switches it on, until the bot has the object.
class FetchStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    FetchStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "fetch".
    std::string const getName() override { return "fetch"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The bot tells the player about things to gather near it.
class RevealStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    RevealStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "reveal".
    std::string const getName() override { return "reveal"; }
};

#endif
