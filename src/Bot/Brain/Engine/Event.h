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
    Event(Event const& other) = default;
    Event& operator=(Event const& other) = default;
    Event() {}
    Event(std::string const source) : source(source) {}
    Event(std::string const source, std::string const param, Player* owner = nullptr);
    Event(std::string const source, WorldPacket& packet, Player* owner = nullptr);
    Event(std::string const source, ObjectGuid object, Player* owner = nullptr);
    virtual ~Event() {}

    std::string const GetSource() { return source; }
    std::string const getParam() { return param; }
    WorldPacket& getPacket() { return packet; }
    ObjectGuid getObject();
    // Null when nobody caused the event, or when the player is not in the world any more.
    Player* getOwner() const;
    bool HasOwner() const { return !owner.IsEmpty(); }
    // Something that a player said to the bot, and not a packet. It always counts: no multiplier can stop it.
    bool IsOrder() const { return HasOwner() && packet.empty(); }
    bool operator!() const { return source.empty(); }

protected:
    std::string source;
    std::string param;
    WorldPacket packet;
    // Not a pointer: the event can wait for some seconds in the queue of the engine, and the player can log out.
    ObjectGuid owner;
};

#endif
