/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_AFFLICTIONWARLOCKSTRATEGY_H
#define PLAYERBOTS_AFFLICTIONWARLOCKSTRATEGY_H

#include "CombatStrategy.h"
#include "GenericWarlockStrategy.h"

class PlayerbotAI;

/// An affliction warlock: curses and other debuffs.
class AfflictionWarlockStrategy : public GenericWarlockStrategy
{
public:
    /// The strategy of a bot.
    AfflictionWarlockStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "affli".
    std::string const getName() override { return "affli"; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
};

#endif
