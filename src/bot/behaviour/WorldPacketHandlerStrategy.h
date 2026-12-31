/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WORLDPACKETHANDLERSTRATEGY_H
#define PLAYERBOTS_WORLDPACKETHANDLERSTRATEGY_H

#include "PassThroughStrategy.h"

class PlayerbotAI;

/// What every bot does with messages of the server: invites, trades, loot rolls, quests.
class WorldPacketHandlerStrategy : public PassThroughStrategy
{
public:
    /// The strategy of a bot.
    WorldPacketHandlerStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "default".
    std::string const getName() override { return "default"; }
};

/// The bot says by itself when it is ready.
class ReadyCheckStrategy : public PassThroughStrategy
{
public:
    /// The strategy of a bot.
    ReadyCheckStrategy(PlayerbotAI* botAI) : PassThroughStrategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "ready check".
    std::string const getName() override { return "ready check"; }
};

#endif
