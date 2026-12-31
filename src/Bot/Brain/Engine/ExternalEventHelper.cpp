/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ExternalEventHelper.h"
#include "ChatHelper.h"
#include "Playerbots.h"
#include "Timer.h"
#include "Trigger.h"

std::pair<Trigger*, std::string> ExternalEventHelper::FindOrder(std::string const& command)
{
    if (Trigger* trigger = aiObjectContext->GetTrigger(command))
    {
        return {trigger, ""};
    }

    // The longest name first: "pull back" is not "pull".
    size_t i = std::string::npos;
    while (true)
    {
        size_t found = command.rfind(" ", i);
        if (found == std::string::npos || !found)
        {
            break;
        }

        if (Trigger* trigger = aiObjectContext->GetTrigger(command.substr(0, found)))
        {
            return {trigger, command.substr(found + 1)};
        }

        i = found - 1;
    }

    return {nullptr, ""};
}

bool ExternalEventHelper::ParseChatCommand(std::string const command, Player* owner)
{
    if (auto const [trigger, param] = FindOrder(command); trigger)
    {
        trigger->ExternalEvent(param, owner);
        ++aiObjectContext->externalEvents;
        return true;
    }

    if (!ChatHelper::parseableItem(command))
    {
        return false;
    }

    if (sPlayerbotAIConfig.EnableAutoTradeOnItemMention)
    {
        HandleCommand("c", command, owner);
        HandleCommand("t", command, owner);
    }

    return true;
}

bool ExternalEventHelper::HandlePacket(std::string const& triggerName, WorldPacket const& packet, Player* owner)
{
    Trigger* trigger = aiObjectContext->GetTrigger(triggerName);
    if (!trigger)
    {
        return true;
    }

    if (trigger->IsExternal() && trigger->needCheck(getMSTime()))
    {
        return false;
    }

    WorldPacket p(packet);
    trigger->ExternalEvent(p, owner);
    ++aiObjectContext->externalEvents;
    return true;
}

bool ExternalEventHelper::HandleCommand(std::string const name, std::string const param, Player* owner)
{
    Trigger* trigger = aiObjectContext->GetTrigger(name);
    if (!trigger)
    {
        return false;
    }

    trigger->ExternalEvent(param, owner);
    ++aiObjectContext->externalEvents;

    return true;
}
