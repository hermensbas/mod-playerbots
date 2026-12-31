/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ChatCommandTrigger.h"
#include "Playerbots.h"

ChatCommandTrigger::ChatCommandTrigger(PlayerbotAI* botAI, std::string const command)
    : Trigger(botAI, command), triggered(false)
{
}

void ChatCommandTrigger::ExternalEvent(std::string const param, Player* owner)
{
    event = Event(getName(), param, owner);
    triggered = true;
}

Event ChatCommandTrigger::Check()
{
    return triggered ? event : Event();
}

void ChatCommandTrigger::Reset()
{
    triggered = false;
}
