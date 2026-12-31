/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PLAYERBOTCOMMANDS_H
#define PLAYERBOTS_PLAYERBOTCOMMANDS_H

#include "Chat.h"
#include "ChatCommand.h"

// The commands of `.playerbots`. Each part has its own file here, and PlayerbotCommands.cpp has the list of them.
// The texts of the menu are in PlayerbotCommandHelp.h.
namespace PlayerbotCommands
{
Acore::ChatCommands::ChatCommandTable const& GetTravelTable();
Acore::ChatCommands::ChatCommandTable const& GetAuctionHouseTable();
Acore::ChatCommands::ChatCommandTable const& GetDebugTable();
Acore::ChatCommands::ChatCommandTable const& GetAccountTable();
bool HandleBot(ChatHandler* handler, char const* args);
bool HandleRandomBots(ChatHandler* handler, char const* args);
bool HandlePerfMon(ChatHandler* handler, char const* args);

// Long tables and measurements only fit in the console.
inline void SendLookInConsole(ChatHandler* handler)
{
    if (handler->GetSession())
    {
        handler->SendSysMessage("The complete answer is in the console of the server, and in Playerbots.log.");
    }
}
}  // namespace PlayerbotCommands

void AddPlayerbotsCommandscripts();

#endif
