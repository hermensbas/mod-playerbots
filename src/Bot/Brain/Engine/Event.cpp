/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "Event.h"
#include "Playerbots.h"

Event::Event(std::string const source, std::string const param, Player* owner)
    : source(source), param(param), owner(owner ? owner->GetGUID() : ObjectGuid::Empty)
{
}

Event::Event(std::string const source, WorldPacket& packet, Player* owner)
    : source(source), packet(packet), owner(owner ? owner->GetGUID() : ObjectGuid::Empty)
{
}

Event::Event(std::string const source, ObjectGuid object, Player* owner)
    : source(source), owner(owner ? owner->GetGUID() : ObjectGuid::Empty)
{
    packet << object;
}

Player* Event::getOwner() const
{
    return owner.IsEmpty() ? nullptr : ObjectAccessor::FindPlayer(owner);
}

ObjectGuid Event::getObject()
{
    if (packet.empty())
    {
        return ObjectGuid::Empty;
    }

    WorldPacket p(packet);
    p.rpos(0);

    ObjectGuid guid;
    p >> guid;

    return guid;
}
