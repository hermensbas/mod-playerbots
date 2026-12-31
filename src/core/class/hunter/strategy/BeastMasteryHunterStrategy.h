/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BEASTMASTERYHUNTERSTRATEGY_H
#define PLAYERBOTS_BEASTMASTERYHUNTERSTRATEGY_H

#include "CombatStrategy.h"
#include "GenericHunterStrategy.h"

class PlayerbotAI;

/// A beast mastery hunter: damage together with its pet.
class BeastMasteryHunterStrategy : public GenericHunterStrategy
{
public:
    /// The strategy of a bot.
    BeastMasteryHunterStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "bm".
    std::string const getName() override { return "bm"; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
};

#endif
