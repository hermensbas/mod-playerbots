/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FROSTMAGESTRATEGY_H
#define PLAYERBOTS_FROSTMAGESTRATEGY_H

#include "GenericMageStrategy.h"

class PlayerbotAI;

/// A frost mage, with a water elemental.
class FrostMageStrategy : public GenericMageStrategy
{
public:
    /// The strategy of a bot.
    FrostMageStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "frost".
    std::string const getName() override { return "frost"; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
};

#endif
