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
/// The commands behind `.playerbots travel`.
Acore::ChatCommands::ChatCommandTable const& GetTravelTable();
/// The commands behind `.playerbots ah`.
Acore::ChatCommands::ChatCommandTable const& GetAuctionHouseTable();
/// The commands behind `.playerbots debug`.
Acore::ChatCommands::ChatCommandTable const& GetDebugTable();
/// The commands behind `.playerbots account`.
Acore::ChatCommands::ChatCommandTable const& GetAccountTable();
/// `.playerbots bot ...`: get bots, and let the own character play by itself.
bool HandleBot(ChatHandler* handler, char const* args);
/// `.playerbots rndbot ...`: how the random bots do, and commands for all of them.
bool HandleRandomBots(ChatHandler* handler, char const* args);
/// `.playerbots travel show [node|link]`: the travel nodes around the player as lights, or the ways of a battleground.
bool HandleShowTravelNodes(ChatHandler* handler, char const* args);
/// `.playerbots pmon ...`: measures what costs time.
bool HandlePerfMon(ChatHandler* handler, char const* args);

/// Long tables and measurements only fit in the console.
inline void SendLookInConsole(ChatHandler* handler)
{
    if (handler->GetSession())
    {
        handler->SendSysMessage("The complete answer is in the console of the server, and in Playerbots.log.");
    }
}
}  // namespace PlayerbotCommands

/// Registers the `.playerbots` commands with AzerothCore.
void AddPlayerbotsCommandscripts();

#endif
