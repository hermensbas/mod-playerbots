/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WORLDPACKETTRIGGER_H
#define PLAYERBOTS_WORLDPACKETTRIGGER_H

#include "Event.h"
#include "Trigger.h"

class Player;
class PlayerbotAI;
class WorldPacket;

/// A packet of this kind came in.
class WorldPacketTrigger : public Trigger
{
public:
    /// `command`: the name of the packet.
    WorldPacketTrigger(PlayerbotAI* botAI, std::string const command) : Trigger(botAI, command), triggered(false) {}

    using Trigger::ExternalEvent;  // keep the std::string overload visible
    /// A packet came: keeps it for the next turn.
    void ExternalEvent(WorldPacket& packet, Player* owner = nullptr) override;
    /// Yes: the packets switch it on.
    bool IsExternal() const override { return true; }
    /// The packet, or an empty event.
    Event Check() override;
    /// A bot has more than a hundred of these triggers, and almost never one with an event.
    bool needCheck(uint32 /*now*/) override { return triggered; }
    /// Forgets the packet.
    void Reset() override;

private:
    Event event;
    bool triggered;
};

#endif
