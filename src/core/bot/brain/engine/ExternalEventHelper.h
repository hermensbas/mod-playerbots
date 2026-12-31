/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_EXTERNALEVENTHELPER_H
#define PLAYERBOTS_EXTERNALEVENTHELPER_H

#include "Common.h"
#include <string>
#include <utility>

class AiObjectContext;
class Player;
class Trigger;
class WorldPacket;

/// Gives a chat command or a packet to the trigger that waits for it.
class ExternalEventHelper
{
public:
    /// For one bot.
    ExternalEventHelper(AiObjectContext* aiObjectContext) : aiObjectContext(aiObjectContext) {}

    /// Gives an order from the chat to its trigger.
    /// @return false when there is none
    bool ParseChatCommand(std::string const command, Player* owner = nullptr);
    /// The trigger of an order, and the text behind its name. Without a trigger: not an order.
    std::pair<Trigger*, std::string> FindOrder(std::string const& command);
    /// False: the trigger still has a packet that the bot did not think about.
    bool HandlePacket(std::string const& triggerName, WorldPacket const& packet, Player* owner = nullptr);
    /// Tells the trigger with this name that something happened.
    /// @return false when there is none
    bool HandleCommand(std::string const name, std::string const param, Player* owner = nullptr);

private:
    AiObjectContext* aiObjectContext;
};

#endif
