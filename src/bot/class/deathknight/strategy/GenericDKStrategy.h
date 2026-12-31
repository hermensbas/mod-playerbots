/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICDKSTRATEGY_H
#define PLAYERBOTS_GENERICDKSTRATEGY_H

#include "MeleeCombatStrategy.h"

class PlayerbotAI;

/// What all death knights do in a fight.
class GenericDKStrategy : public MeleeCombatStrategy
{
public:
    /// The strategy of a bot.
    GenericDKStrategy(PlayerbotAI* botAI);

    /// Its name: "DK".
    std::string const getName() override { return "DK"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
