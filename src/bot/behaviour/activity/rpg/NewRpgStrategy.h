/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGSTRATEGY_H
#define PLAYERBOTS_NEWRPGSTRATEGY_H

#include "NewRpgInfo.h"
#include "Strategy.h"
#include "TravelMgr.h"

class PlayerbotAI;

/// A bot with a quest starts fewer other fights on its way.
class NewRpgDoQuestMultiplier : public Multiplier
{
public:
    /// The multiplier "new rpg do quest" of a bot.
    NewRpgDoQuestMultiplier(PlayerbotAI* botAI) : Multiplier(botAI, "new rpg do quest") {}
    /// Below 1 for "attack anything": on the way, and at a place where it does not have to kill.
    float GetValue(Action* action) override;
};

/// What a bot does by itself: quests, fights, towns, flights and more.
class NewRpgStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    NewRpgStrategy(PlayerbotAI* botAI);

    /// Its name: "rpg".
    std::string const getName() override { return "rpg"; }
    /// What it does when nothing else is needed: "new rpg status update".
    std::vector<NextAction> getDefaultActions() override;
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Adds its multipliers.
    void InitMultipliers(std::vector<Multiplier*>& multipliers) override;
};

#endif
