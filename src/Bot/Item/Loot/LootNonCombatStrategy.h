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
    LootNonCombatStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "loot"; }
};

/// The bot looks for herbs, ore and skins.
class GatherStrategy : public Strategy
{
public:
    GatherStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "gather"; }
};

/// "get [object]" switches it on, until the bot has the object.
class FetchStrategy : public Strategy
{
public:
    FetchStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    std::string const getName() override { return "fetch"; }
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The bot tells the player about things to gather near it.
class RevealStrategy : public Strategy
{
public:
    RevealStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "reveal"; }
};

#endif
