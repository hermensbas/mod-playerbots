/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DESTRUCTIONWARLOCKSTRATEGY_H
#define PLAYERBOTS_DESTRUCTIONWARLOCKSTRATEGY_H

#include "CombatStrategy.h"
#include "GenericWarlockStrategy.h"

class PlayerbotAI;

/// A destruction warlock: fire.
class DestructionWarlockStrategy : public GenericWarlockStrategy
{
public:
    /// The strategy of a bot.
    DestructionWarlockStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "destro".
    std::string const getName() override { return "destro"; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
};

#endif
