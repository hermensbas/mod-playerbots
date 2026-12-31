/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_EVENT_H
#define PLAYERBOTS_EVENT_H

#include "ObjectGuid.h"
#include "WorldPacket.h"

class Player;

/// Why an action runs: a trigger, an order with its text and player, or a packet.
class Event
{
public:
    /// Begins empty.
    Event(Event const& other) = default;
    /// A copy.
    Event& operator=(Event const& other) = default;
    /// Without a cause.
    Event() {}
    /// `source`: the name of the trigger or the order.
    Event(std::string const source) : source(source) {}
    /// `param`: the text of the order. `owner`: who gave it.
    Event(std::string const source, std::string const param, Player* owner = nullptr);
    /// With a packet of the game.
    Event(std::string const source, WorldPacket& packet, Player* owner = nullptr);
    /// About somebody or something.
    Event(std::string const source, ObjectGuid object, Player* owner = nullptr);
    /// Nothing to clean up.
    virtual ~Event() {}

    /// The name of the trigger or the order.
    std::string const GetSource() { return source; }
    /// The text of the order.
    std::string const getParam() { return param; }
    /// The packet that caused it. Empty when there is none.
    WorldPacket& getPacket() { return packet; }
    /// About whom or what it is, or an empty one.
    ObjectGuid getObject();
    /// Null when nobody caused the event, or when the player is not in the world any more.
    Player* getOwner() const;
    /// Did somebody give this order?
    bool HasOwner() const { return !owner.IsEmpty(); }
    /// Something that a player said to the bot, and not a packet. It always counts: no multiplier can stop it.
    bool IsOrder() const { return HasOwner() && packet.empty(); }
    /// Is there no cause?
    bool operator!() const { return source.empty(); }

protected:
    std::string source;
    std::string param;
    WorldPacket packet;
    // Not a pointer: the event can wait for some seconds in the queue of the engine, and the player can log out.
    ObjectGuid owner;
};

#endif
