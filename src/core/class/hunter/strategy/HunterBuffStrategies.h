/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_HUNTERBUFFSTRATEGIES_H
#define PLAYERBOTS_HUNTERBUFFSTRATEGIES_H

#include "Strategy.h"

class PlayerbotAI;

/// The hunter keeps Aspect of the Pack on: the group runs faster.
class HunterBuffSpeedStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    HunterBuffSpeedStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "bspeed".
    std::string const getName() override { return "bspeed"; }
};

/// The hunter keeps its aspect for damage on.
class HunterBuffDpsStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    HunterBuffDpsStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "bdps".
    std::string const getName() override { return "bdps"; }
};

/// The hunter keeps Aspect of the Wild on.
class HunterNatureResistanceStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    HunterNatureResistanceStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "rnature".
    std::string const getName() override { return "rnature"; }
};

#endif
