/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_MARKSMANSHIPHUNTERSTRATEGY_H
#define PLAYERBOTS_MARKSMANSHIPHUNTERSTRATEGY_H

#include "CombatStrategy.h"
#include "GenericHunterStrategy.h"

class PlayerbotAI;

/// A marksmanship hunter: damage with aimed shots.
class MarksmanshipHunterStrategy : public GenericHunterStrategy
{
public:
    /// The strategy of a bot.
    MarksmanshipHunterStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "mm".
    std::string const getName() override { return "mm"; }
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
};

#endif
