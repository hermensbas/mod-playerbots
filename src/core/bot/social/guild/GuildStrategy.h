/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GUILDSTRATEGY_H
#define PLAYERBOTS_GUILDSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// A bot starts a guild with others, invites them, and works for its guild (GuildOrderMgr), as in cmangos.
class GuildStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    GuildStrategy(PlayerbotAI* botAI) : NonCombatStrategy(botAI) {}

    /// Its name: "guild".
    std::string const getName() override { return "guild"; }
    /// What it is for: everything.
    uint32 GetType() const override { return STRATEGY_TYPE_GENERIC; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
