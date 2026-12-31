/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RESTOSHAMANSTRATEGY_H
#define PLAYERBOTS_RESTOSHAMANSTRATEGY_H

#include "GenericShamanStrategy.h"
#include "Strategy.h"

class PlayerbotAI;

/// A restoration shaman: the healer.
class RestoShamanStrategy : public GenericShamanStrategy
{
public:
    /// The strategy of a bot.
    RestoShamanStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "resto".
    std::string const getName() override { return "resto"; }
    /// What it is for: ranged combat, healing.
    uint32 GetType() const override { return STRATEGY_TYPE_RANGED | STRATEGY_TYPE_HEAL; }
};

/// A healing shaman also fights when nobody needs it.
class ShamanHealerDpsStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    ShamanHealerDpsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "healer dps".
    std::string const getName() override { return "healer dps"; }
};

#endif
