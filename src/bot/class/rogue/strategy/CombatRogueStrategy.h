/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_COMBATROGUESTRATEGY_H
#define PLAYERBOTS_COMBATROGUESTRATEGY_H

#include "GenericRogueStrategy.h"

class PlayerbotAI;

/// A combat rogue.
class CombatRogueStrategy : public GenericRogueStrategy
{
public:
    /// The strategy of a bot.
    CombatRogueStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "combat".
    std::string const getName() override { return "combat"; }
    /// What it does when nothing else is needed: "killing spree" and "melee".
    std::vector<NextAction> getDefaultActions() override;
};

#endif
