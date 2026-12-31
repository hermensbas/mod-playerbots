/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CHATCOMMANDHANDLERSTRATEGY_H
#define PLAYERBOTS_CHATCOMMANDHANDLERSTRATEGY_H

#include "PassThroughStrategy.h"

class PlayerbotAI;

/// Which action belongs to which order in the chat.
class ChatCommandHandlerStrategy : public PassThroughStrategy
{
public:
    /// The strategy of a bot.
    ChatCommandHandlerStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Adds its triggers for the engine that reacts at once.
    void InitReactionTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "chat".
    std::string const getName() override { return "chat"; }
};

#endif
