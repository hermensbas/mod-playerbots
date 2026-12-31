/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CHATCOMMANDTRIGGER_H
#define PLAYERBOTS_CHATCOMMANDTRIGGER_H

#include "Event.h"
#include "Trigger.h"

class Player;
class PlayerbotAI;

/// A player gave this order in the chat.
class ChatCommandTrigger : public Trigger
{
public:
    /// `command`: the words of the order.
    ChatCommandTrigger(PlayerbotAI* botAI, std::string const command);

    using Trigger::ExternalEvent;  // keep the WorldPacket& overload visible
    /// The order came: keeps it for the next turn.
    void ExternalEvent(std::string const param, Player* owner = nullptr) override;
    /// Yes: an order switches it on.
    bool IsExternal() const override { return true; }
    /// The order, or an empty event.
    Event Check() override;
    /// A bot has more than a hundred of these triggers, and almost never one with an event.
    bool needCheck(uint32 /*now*/) override { return triggered; }
    /// Forgets the order.
    void Reset() override;

private:
    Event event;
    bool triggered;
};

#endif
