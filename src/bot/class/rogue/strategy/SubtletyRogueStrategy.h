/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SUBTLETYROGUESTRATEGY_H
#define PLAYERBOTS_SUBTLETYROGUESTRATEGY_H

#include "GenericRogueStrategy.h"

class PlayerbotAI;

/// A subtlety rogue.
class SubtletyRogueStrategy : public GenericRogueStrategy
{
public:
    /// The strategy of a bot.
    SubtletyRogueStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "subtlety".
    std::string const getName() override { return "subtlety"; }
    /// What it does when nothing else is needed: "melee".
    std::vector<NextAction> getDefaultActions() override;
};

#endif
