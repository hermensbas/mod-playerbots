/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TANKWARLOCKSTRATEGY_H
#define PLAYERBOTS_TANKWARLOCKSTRATEGY_H

#include "GenericWarlockStrategy.h"

class PlayerbotAI;

/// A warlock as the tank, for bosses that need one: Shadow Ward and Searing Pain.
class TankWarlockStrategy : public GenericWarlockStrategy
{
public:
    /// The strategy of a bot.
    TankWarlockStrategy(PlayerbotAI* botAI);

    /// Its name: "tank".
    std::string const getName() override { return "tank"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// What it does when nothing else is needed: "shadow ward" and "searing pain".
    std::vector<NextAction> getDefaultActions() override;
};

#endif
