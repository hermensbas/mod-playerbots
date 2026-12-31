/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "Chat.h"
#include "PerfMonitor.h"
#include "PlayerbotCommandHelp.h"
#include "PlayerbotCommands.h"
#include <algorithm>
#include <string_view>

using namespace Acore::ChatCommands;

bool PlayerbotCommands::HandlePerfMon(ChatHandler* handler, char const* args)
{
    if (!PlayerbotCommandHelp::HasWord(args ? args : "", PlayerbotCommandHelp::PERF_MON))
    {
        PlayerbotCommandHelp::Send(handler, "pmon", "what costs time", PlayerbotCommandHelp::PERF_MON);
        return true;
    }

    if (!strcmp(args, "reset"))
    {
        sPerfMonitor.Reset();
        handler->SendSysMessage("The measurement starts at zero.");
        return true;
    }

    if (!strcmp(args, "toggle"))
    {
        PerfMonitor::SetEnabled(!PerfMonitor::IsEnabled());
        handler->PSendSysMessage("The measurement is {}.", PerfMonitor::IsEnabled() ? "on" : "off");
        return true;
    }

    if (!sPerfMonitor.HasData())
    {
        handler->SendSysMessage(PerfMonitor::IsEnabled() ? "There is no measurement yet. Try it again in a moment."
                                                         : "There is no measurement yet. Type first: pmon toggle");
        return true;
    }

    // As in cmangos they go together, such as "tick stack".
    std::string_view const words = args;
    PerfMonitorView view;
    view.perTick = words.find("tick") != std::string_view::npos;
    view.fullStack = words.find("stack") != std::string_view::npos;
    view.showMap = words.find("map") != std::string_view::npos;
    sPerfMonitor.PrintStats(view);
    sPerfMonitor.DumpJson(view.perTick);
    if (handler->GetSession())
    {
        for (std::string line : sPerfMonitor.GetMostCostly(view))
        {
            // The game reads this sign as the begin of a color or a link.
            std::replace(line.begin(), line.end(), '|', '/');
            handler->SendSysMessage(line);
        }
    }

    SendLookInConsole(handler);
    return true;
}
