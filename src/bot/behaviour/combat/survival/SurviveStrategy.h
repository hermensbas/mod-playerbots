/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SURVIVESTRATEGY_H
#define PLAYERBOTS_SURVIVESTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// How a bot without a group stays alive. The strategies of the classes are made for groups, where a healer heals and a
/// tank keeps the enemies away. Here a bot heals itself, and gets away with the abilities of its class.
class SurviveStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    SurviveStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "survive".
    std::string const getName() override { return "survive"; }
};

/// In a group without a healer nobody heals the bot, so it does that itself when its class can. Not in cmangos: there
/// every class heals itself and others, also next to a healer.
class SelfHealStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    SelfHealStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "self heal".
    std::string const getName() override { return "self heal"; }
};

#endif
