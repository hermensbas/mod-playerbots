/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ASSASSINATIONROGUESTRATEGY_H
#define PLAYERBOTS_ASSASSINATIONROGUESTRATEGY_H

#include "GenericRogueStrategy.h"

/// An assassination rogue: poison and daggers.
class AssassinationRogueStrategy : public GenericRogueStrategy
{
public:
    /// The strategy of a bot.
    AssassinationRogueStrategy(PlayerbotAI* botAI);

public:
    /// Adds its triggers, each with the actions that it asks for.
    virtual void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "assassin".
    virtual std::string const getName() override { return "assassin"; }
    /// What it does when nothing else is needed: "melee".
    virtual std::vector<NextAction> getDefaultActions() override;
};

#endif
