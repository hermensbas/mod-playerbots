/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FIREMAGESTRATEGY_H
#define PLAYERBOTS_FIREMAGESTRATEGY_H

#include "GenericMageStrategy.h"

class PlayerbotAI;

/// A fire mage.
class FireMageStrategy : public GenericMageStrategy
{
public:
    /// The strategy of a bot.
    FireMageStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "fire".
    std::string const getName() override { return "fire"; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
};

/// A fire mage runs into a group of enemies for Blast Wave, which makes Flamestrike free.
class FirestarterStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    FirestarterStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "firestarter".
    std::string const getName() override { return "firestarter"; }
};

#endif
