/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ARCANEMAGESTRATEGY_H
#define PLAYERBOTS_ARCANEMAGESTRATEGY_H

#include "GenericMageStrategy.h"

class PlayerbotAI;

/// An arcane mage.
class ArcaneMageStrategy : public GenericMageStrategy
{
public:
    /// The strategy of a bot.
    ArcaneMageStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "arcane".
    std::string const getName() override { return "arcane"; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
};

#endif
