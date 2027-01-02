/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "Chat.h"
#include "Log.h"
#include "Player.h"
#include "PlayerbotCommandHelp.h"
#include "PlayerbotCommands.h"
#include "TravelNode.h"

using namespace Acore::ChatCommands;

namespace
{
/// Shows the help of `.playerbots travel`.
bool HandleTravelHelpCommand(ChatHandler* handler, char const* /*args*/)
{
    PlayerbotCommandHelp::Send(handler, "travel", "the travel nodes", PlayerbotCommandHelp::TRAVEL);
    return true;
}

/// .playerbots travel stats: the same as "rndbot nodes"
bool HandleTravelStatsCommand(ChatHandler* handler, char const* /*args*/)
{
    return PlayerbotCommands::HandleRandomBots(handler, "nodes");
}

/// .playerbots travel missing: the same as "rndbot nodes missing"
bool HandleMissingTravelNodesCommand(ChatHandler* handler, char const* /*args*/)
{
    return PlayerbotCommands::HandleRandomBots(handler, "nodes missing");
}

/// The path search of the new links starts from the player. It takes a way through the air for a player who can fly,
/// and finds nothing for a player on a transport.
bool CanLinkTravelNodes(ChatHandler* handler, Player* player)
{
    if (!player->CanFly() && !player->IsInFlight() && !player->GetTransport())
    {
        return true;
    }

    handler->PSendSysMessage("Stand on the ground with flying off (.gm fly off), not on a transport.");
    return false;
}

/// .playerbots travel addnode [name] (cmangos "debug add node")
bool HandleAddTravelNodeCommand(ChatHandler* handler, char const* args)
{
    Player* player = handler->GetSession()->GetPlayer();
    if (!CanLinkTravelNodes(handler, player))
    {
        return true;
    }

    WorldPosition pos(player);
    uint32 const startTime = getMSTime();

    // The map threads read the nodes under the shared lock.
    std::lock_guard<std::shared_timed_mutex> lock(sTravelNodeMap.m_nMapMtx);

    if (TravelNode* node = sTravelNodeMap.getNode(pos, nullptr, 5.0f))
    {
        handler->PSendSysMessage("There is already a travel node here: {}.", node->getName());
        return true;
    }

    std::string const name = args && *args ? args : pos.getAreaName();
    TravelNode* newNode = sTravelNodeMap.InsertNode(pos, name, player);
    std::size_t const links = newNode->getLinks()->size();

    LOG_INFO("playerbots", "Travel node {} added with {} links in {} ms.", newNode->getName(), links,
             GetMSTimeDiffToNow(startTime));
    handler->PSendSysMessage(
        "Travel node {} added with {} links. Bots use it now. '.playerbots travel savenode' "
        "keeps it after a restart.",
        newNode->getName(), links);
    if (!links)
    {
        handler->PSendSysMessage("There is no way on foot from here to another node: bots cannot use this node.");
    }

    return true;
}

/// .playerbots travel remnode (cmangos "debug rem node")
bool HandleRemoveTravelNodeCommand(ChatHandler* handler, char const* /*args*/)
{
    Player* player = handler->GetSession()->GetPlayer();
    if (!CanLinkTravelNodes(handler, player))
    {
        return true;
    }

    uint32 const startTime = getMSTime();
    std::lock_guard<std::shared_timed_mutex> lock(sTravelNodeMap.m_nMapMtx);

    TravelNode* node = sTravelNodeMap.getNode(WorldPosition(player), nullptr, 50.0f);
    if (!node)
    {
        handler->PSendSysMessage("There is no travel node within 50 yards.");
        return true;
    }

    // Every node from the database counts as important, so that is no reason to keep it. cmangos says that it
    // cannot remove such a node, and then removes it. A generation does not bring back every flight and ride.
    std::string const name = node->getName();
    if (sTravelNodeMap.HasRide(node))
    {
        handler->PSendSysMessage("Travel node {} has a flight, ship, lift or portal, so it stays.", name);
        return true;
    }

    sTravelNodeMap.DeleteNode(node, player);

    LOG_INFO("playerbots", "Travel node {} removed in {} ms.", name, GetMSTimeDiffToNow(startTime));
    handler->PSendSysMessage(
        "Travel node {} removed. Bots do not use it now. '.playerbots travel savenode' keeps "
        "the change after a restart.",
        name);
    return true;
}

/// .playerbots travel savenode (cmangos "debug save node")
bool HandleSaveTravelNodesCommand(ChatHandler* handler, char const* /*args*/)
{
    std::lock_guard<std::shared_timed_mutex> lock(sTravelNodeMap.m_nMapMtx);
    if (sTravelNodeMap.SaveNodeChanges())
    {
        handler->PSendSysMessage("Travel node changes saved. The next server start makes the final links.");
    }
    else
    {
        handler->PSendSysMessage("There are no travel node changes to save.");
    }

    return true;
}

/// .playerbots travel generatenode
/// Generation uses and changes the navmesh of each map, which is not safe while the maps run. The
/// command stores a request; the next server start generates before any map runs, then saves.
bool HandleGenerateTravelNodesCommand(ChatHandler* handler, char const* /*args*/)
{
    if (!TravelNodeMap::RequestGeneration())
    {
        handler->PSendSysMessage("Could not store the travel node generation request. See the server log.");
        return false;
    }

    handler->PSendSysMessage(
        "At the next server start, missing travel nodes are added and all walk links are made "
        "new. That start takes longer.");
    LOG_INFO("playerbots", "Full travel node generation requested for the next server start.");
    return true;
}
}  // namespace

ChatCommandTable const& PlayerbotCommands::GetTravelTable()
{
    static ChatCommandTable const table = {
        {"", HandleTravelHelpCommand, SEC_GAMEMASTER, Console::Yes},
        {"show", PlayerbotCommands::HandleShowTravelNodes, SEC_GAMEMASTER, Console::No},
        {"stats", HandleTravelStatsCommand, SEC_GAMEMASTER, Console::Yes},
        {"missing", HandleMissingTravelNodesCommand, SEC_GAMEMASTER, Console::Yes},
        {"addnode", HandleAddTravelNodeCommand, SEC_GAMEMASTER, Console::No},
        {"remnode", HandleRemoveTravelNodeCommand, SEC_GAMEMASTER, Console::No},
        {"savenode", HandleSaveTravelNodesCommand, SEC_GAMEMASTER, Console::Yes},
        {"generatenode", HandleGenerateTravelNodesCommand, SEC_GAMEMASTER, Console::Yes},
    };

    return table;
}
