/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AhBot.h"
#include "BattleGroundTactics.h"
#include "Chat.h"
#include "ChatCommandTags.h"
#include "GuildTaskMgr.h"
#include "PerfMonitor.h"
#include "PlayerbotAI.h"
#include "PlayerbotMgr.h"
#include "RandomPlayerbotMgr.h"
#include "ScriptMgr.h"
#include "TravelNode.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <set>
#include <shared_mutex>

using namespace Acore::ChatCommands;

class playerbots_commandscript : public CommandScript
{
public:
    playerbots_commandscript() : CommandScript("playerbots_commandscript") {}

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable playerbotsDebugCommandTable = {
            {"bg", HandleDebugBGCommand, SEC_GAMEMASTER, Console::Yes},
            {"zone", HandleDebugZoneCommand, SEC_GAMEMASTER, Console::No},
        };

        static ChatCommandTable playerbotsAccountCommandTable = {
            {"setKey", HandleSetSecurityKeyCommand, SEC_PLAYER, Console::No},
            {"link", HandleLinkAccountCommand, SEC_PLAYER, Console::No},
            {"linkedAccounts", HandleViewLinkedAccountsCommand, SEC_PLAYER, Console::No},
            {"unlink", HandleUnlinkAccountCommand, SEC_PLAYER, Console::No},
        };

        static ChatCommandTable playerbotsTravelCommandTable = {
            {"addnode", HandleAddTravelNodeCommand, SEC_GAMEMASTER, Console::No},
            {"remnode", HandleRemoveTravelNodeCommand, SEC_GAMEMASTER, Console::No},
            {"savenode", HandleSaveTravelNodesCommand, SEC_GAMEMASTER, Console::Yes},
            {"generatenode", HandleGenerateTravelNodesCommand, SEC_GAMEMASTER, Console::Yes},
        };

        static ChatCommandTable playerbotsAuctionHouseCommandTable = {
            {"stats", HandleAuctionHouseStatsCommand, SEC_GAMEMASTER, Console::Yes},
            {"price", HandleAuctionHousePriceCommand, SEC_GAMEMASTER, Console::Yes},
            {"update", HandleAuctionHouseUpdateCommand, SEC_GAMEMASTER, Console::Yes},
            {"clear", HandleAuctionHouseClearCommand, SEC_GAMEMASTER, Console::Yes},
        };

        static ChatCommandTable playerbotsCommandTable = {
            {"bot", HandlePlayerbotCommand, SEC_PLAYER, Console::No},
            {"exec", HandleExecCommand, SEC_GAMEMASTER, Console::Yes},
            {"inspect", HandleInspectCommand, SEC_GAMEMASTER, Console::Yes},
            {"gtask", HandleGuildTaskCommand, SEC_GAMEMASTER, Console::Yes},
            {"pmon", HandlePerfMonCommand, SEC_GAMEMASTER, Console::Yes},
            {"rndbot", HandleRandomPlayerbotCommand, SEC_GAMEMASTER, Console::Yes},
            {"travel", playerbotsTravelCommandTable},
            {"ah", playerbotsAuctionHouseCommandTable},
            {"debug", playerbotsDebugCommandTable},
            {"account", playerbotsAccountCommandTable},
        };

        static ChatCommandTable commandTable = {
            {"playerbots", playerbotsCommandTable},
        };

        return commandTable;
    }

    static bool HandlePlayerbotCommand(ChatHandler* handler, char const* args)
    {
        return PlayerbotMgr::HandlePlayerbotMgrCommand(handler, args);
    }

    // Sends its own error so the core does not append its generic help text.
    static PlayerbotAI* GetOnlineBotAI(ChatHandler* handler, PlayerIdentifier const& target)
    {
        Player* player = target.GetConnectedPlayer();
        PlayerbotAI* botAI = player ? PlayerbotsMgr::instance().GetPlayerbotAI(player) : nullptr;
        if (!botAI)
            handler->SendErrorMessage("{} is not an online bot", target.GetName());
        return botAI;
    }

    // From the console or SOAP there is no player object to send the command, so the bot sends it to itself.
    // The bot's security check always lets a bot command itself.
    static bool HandleExecCommand(ChatHandler* handler, PlayerIdentifier target, Tail command)
    {
        PlayerbotAI* botAI = GetOnlineBotAI(handler, target);
        if (!botAI)
            return false;

        if (command.empty())
        {
            handler->SendErrorMessage("Usage: .playerbots exec <bot> <command> (state-changing commands; "
                                      "query replies go to the bot's master - use inspect)");
            return false;
        }

        Player* from = handler->GetSession() ? handler->GetSession()->GetPlayer() : botAI->GetBot();
        botAI->HandleCommand(CHAT_MSG_WHISPER, std::string(command), from);
        handler->PSendSysMessage("{}: '{}' sent", target.GetName(), std::string(command));
        return true;
    }

    static bool HandleInspectCommand(ChatHandler* handler, PlayerIdentifier target, Tail command)
    {
        PlayerbotAI* botAI = GetOnlineBotAI(handler, target);
        if (!botAI)
            return false;

        if (command.empty())
        {
            handler->SendErrorMessage("Usage: .playerbots inspect <bot> <query> (state, position, tpos, "
                                      "movement, target, hp, strategy, action, values, travel, budget)");
            return false;
        }

        std::string const result = botAI->HandleRemoteCommand(std::string(command));
        handler->PSendSysMessage("{}: {}", target.GetName(), result.empty() ? "<empty>" : result);
        return true;
    }

    static bool HandleRandomPlayerbotCommand(ChatHandler* handler, char const* args)
    {
        return RandomPlayerbotMgr::HandlePlayerbotConsoleCommand(handler, args);
    }

    static bool HandleGuildTaskCommand(ChatHandler* handler, char const* args)
    {
        return GuildTaskMgr::HandleConsoleCommand(handler, args);
    }

    static bool IsAuctionHouseBotEnabled(ChatHandler* handler)
    {
        if (sAhBot.IsEnabled())
            return true;

        handler->SendErrorMessage("Set Playerbots.AH.Enabled = 1 in playerbots-ah.conf first");
        return false;
    }

    static bool HandleAuctionHouseStatsCommand(ChatHandler* handler)
    {
        if (!IsAuctionHouseBotEnabled(handler))
            return false;

        for (std::string const& line : sAhBot.GetStats())
            handler->SendSysMessage(line);

        return true;
    }

    static bool HandleAuctionHousePriceCommand(ChatHandler* handler, ItemTemplate const* item)
    {
        if (!IsAuctionHouseBotEnabled(handler))
            return false;

        std::vector<std::string> const prices = sAhBot.GetPrices(item);
        if (prices.empty())
            handler->PSendSysMessage("Bots do not trade {}", item->Name1);

        for (std::string const& line : prices)
            handler->SendSysMessage(line);

        return true;
    }

    static bool HandleAuctionHouseUpdateCommand(ChatHandler* handler)
    {
        if (!IsAuctionHouseBotEnabled(handler))
            return false;

        sAhBot.StartPass();
        handler->PSendSysMessage("The bots check the auction houses now");
        return true;
    }

    // For new prices and amounts after a change of the configuration.
    static bool HandleAuctionHouseClearCommand(ChatHandler* handler)
    {
        if (!IsAuctionHouseBotEnabled(handler))
            return false;

        handler->PSendSysMessage("{} auctions of bots without a bid end within a minute", sAhBot.EndAuctions());
        return true;
    }

    static bool HandlePerfMonCommand(ChatHandler* /*handler*/, char const* args)
    {
        if (!strcmp(args, "reset"))
        {
            sPerfMonitor.Reset();
            return true;
        }

        if (!strcmp(args, "tick"))
        {
            sPerfMonitor.PrintStats(true, false);
            sPerfMonitor.DumpJson(true);
            return true;
        }

        if (!strcmp(args, "stack"))
        {
            sPerfMonitor.PrintStats(false, true);
            sPerfMonitor.DumpJson(false);
            return true;
        }

        if (!strcmp(args, "toggle"))
        {
            sPlayerbotAIConfig.PerfMonEnabled = !sPlayerbotAIConfig.PerfMonEnabled;
            if (sPlayerbotAIConfig.PerfMonEnabled)
                LOG_INFO("playerbots", "Performance monitor enabled");
            else
                LOG_INFO("playerbots", "Performance monitor disabled");
            return true;
        }

        sPerfMonitor.PrintStats();
        sPerfMonitor.DumpJson(false);
        return true;
    }

    // The path search of the new links starts from the player. It takes a way through the air for a player who can fly,
    // and finds nothing for a player on a transport.
    static bool CanLinkTravelNodes(ChatHandler* handler, Player* player)
    {
        if (!player->CanFly() && !player->IsInFlight() && !player->GetTransport())
            return true;

        handler->PSendSysMessage("Stand on the ground with flying off (.gm fly off), not on a transport.");
        return false;
    }

    // .playerbots travel addnode [name] (cmangos "debug add node")
    static bool HandleAddTravelNodeCommand(ChatHandler* handler, char const* args)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!CanLinkTravelNodes(handler, player))
            return true;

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
        TravelNode* newNode = sTravelNodeMap.InsertNode(pos, "USER:" + name, player);
        std::size_t const links = newNode->getLinks()->size();

        LOG_INFO("playerbots", "Travel node {} added with {} links in {} ms.", newNode->getName(), links,
                 GetMSTimeDiffToNow(startTime));
        handler->PSendSysMessage("Travel node {} added with {} links. Bots use it now. '.playerbots travel savenode' "
                                 "keeps it after a restart.", newNode->getName(), links);
        if (!links)
            handler->PSendSysMessage("There is no way on foot from here to another node: bots cannot use this node.");

        return true;
    }

    // .playerbots travel remnode (cmangos "debug rem node")
    static bool HandleRemoveTravelNodeCommand(ChatHandler* handler, char const* /*args*/)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!CanLinkTravelNodes(handler, player))
            return true;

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
        handler->PSendSysMessage("Travel node {} removed. Bots do not use it now. '.playerbots travel savenode' keeps "
                                 "the change after a restart.", name);
        return true;
    }

    // .playerbots travel savenode (cmangos "debug save node")
    static bool HandleSaveTravelNodesCommand(ChatHandler* handler, char const* /*args*/)
    {
        std::lock_guard<std::shared_timed_mutex> lock(sTravelNodeMap.m_nMapMtx);
        if (sTravelNodeMap.SaveNodeChanges())
            handler->PSendSysMessage("Travel node changes saved. The next server start makes the final links.");
        else
            handler->PSendSysMessage("There are no travel node changes to save.");

        return true;
    }

    // .playerbots travel generatenode
    // Generation uses and changes the navmesh of each map, which is not safe while the maps run. The
    // command stores a request; the next server start generates before any map runs, then saves.
    static bool HandleGenerateTravelNodesCommand(ChatHandler* handler, char const* /*args*/)
    {
        if (!TravelNodeMap::RequestGeneration())
        {
            handler->PSendSysMessage("Could not store the travel node generation request. See the server log.");
            return false;
        }

        handler->PSendSysMessage("At the next server start, missing travel nodes are added and all walk links are made "
                                 "new. That start takes longer.");
        LOG_INFO("playerbots", "Full travel node generation requested for the next server start.");
        return true;
    }

    static bool HandleDebugBGCommand(ChatHandler* handler, char const* args)
    {
        return BGTactics::HandleConsoleCommand(handler, args);
    }

    // Visual constants for showpath markers.
    //   nodes → 15897, a tall light
    //   links → 2334, an invisible creature with the ground effect of a
    //           spell (Slow), as the debug commands of cmangos show them
    static constexpr uint32 SHOWPATH_NODE_CREATURE = 15897;
    static constexpr uint32 SHOWPATH_PATH_CREATURE = 2334;
    static constexpr uint32 SHOWPATH_PATH_EFFECT = 246;
    static constexpr uint32 SHOWPATH_DESPAWN_MS = 60000;
    static constexpr float SHOWPATH_PATH_STEP = 10.0f;

    static bool HandleDebugZoneCommand(ChatHandler* handler, char const* args)
    {
        Player* player = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        if (!player)
        {
            handler->PSendSysMessage("Command requires an in-game player.");
            return false;
        }

        if (!args || !*args)
        {
            handler->PSendSysMessage("usage: .playerbots debug zone showpath=all|node|link");
            return false;
        }

        char* cmd = strtok(const_cast<char*>(args), " ");
        // showpath=all  → nodes and links
        // showpath=node → only the nodes
        // showpath=link → only the links
        bool showNodes = false;
        bool showLinks = false;
        if (cmd && strcmp(cmd, "showpath=all") == 0)
        {
            showNodes = true;
            showLinks = true;
        }
        else if (cmd && strcmp(cmd, "showpath=node") == 0)
        {
            showNodes = true;
            showLinks = false;
        }
        else if (cmd && strcmp(cmd, "showpath=link") == 0)
        {
            showNodes = false;
            showLinks = true;
        }
        else
        {
            handler->PSendSysMessage("usage: .playerbots debug zone showpath=all|node|link");
            return false;
        }

        uint32 zoneId = player->GetZoneId();
        std::shared_lock<std::shared_timed_mutex> lock(sTravelNodeMap.m_nMapMtx);
        std::vector<TravelNode*> const& nodes = sTravelNodeMap.GetNodesInZone(zoneId);
        if (nodes.empty())
        {
            handler->PSendSysMessage("No travel nodes registered in zone {} (is the travel node system loaded?)", zoneId);
            return true;
        }

        // node markers — full-scale anchor at each travel-node position.
        uint32 nodesPlaced = 0;
        if (showNodes)
        {
            for (TravelNode* node : nodes)
            {
                if (!node)
                    continue;
                WorldPosition* pos = node->getPosition();
                if (!pos || pos->GetMapId() != player->GetMapId())
                    continue;
                Creature* wp = player->SummonCreature(SHOWPATH_NODE_CREATURE,
                                                      pos->GetPositionX(), pos->GetPositionY(),
                                                      pos->GetPositionZ(), 0,
                                                      TEMPSUMMON_TIMED_DESPAWN, SHOWPATH_DESPAWN_MS);
                if (wp)
                {
                    wp->SetOwnerGUID(player->GetGUID());
                    ++nodesPlaced;
                }
            }
        }

        if (!showLinks)
        {
            handler->PSendSysMessage("Showing {} travel nodes in zone {} (60s)", nodesPlaced, zoneId);
            return true;
        }

        // path markers — a smaller creature every SHOWPATH_PATH_STEP yards
        // of a walk link, so they read as a trail between the nodes. Links
        // from any in-zone node count; the same-map filter keeps the trail
        // from running into other continents. Sparse zones (e.g. Teldrassil)
        // would draw nothing if we required dst-in-zone too, since their
        // only links go to nodes in neighbouring zones. The number of
        // markers is limited: the links nearest to the player come first,
        // and a link that is stored in both directions counts once.
        constexpr uint32 MAX_PATH_MARKERS = 500;
        std::set<std::pair<TravelNode*, TravelNode*>> seen;
        std::vector<std::pair<float, std::vector<WorldPosition>>> trails;
        WorldPosition const playerPosition(player);
        for (TravelNode* node : nodes)
        {
            if (!node)
                continue;

            for (auto const& [dst, path] : *node->getLinks())
            {
                if (!dst || !path || path->getPathType() != TravelNodePathType::walk ||
                    !seen.insert(std::minmax(node, dst)).second)
                    continue;

                std::vector<WorldPosition> points = path->GetPath();
                std::erase_if(points, [player](WorldPosition const& point)
                              { return point.GetMapId() != player->GetMapId(); });
                if (points.empty())
                    continue;

                float nearest = FLT_MAX;
                for (WorldPosition const& point : points)
                    nearest = std::min(nearest, point.GetExactDist(&playerPosition));

                trails.emplace_back(nearest, std::move(points));
            }
        }

        std::sort(trails.begin(), trails.end(),
                  [](auto const& left, auto const& right) { return left.first < right.first; });

        uint32 pathPlaced = 0;
        uint32 linksDrawn = 0;
        for (auto const& [distance, points] : trails)
        {
            if (pathPlaced >= MAX_PATH_MARKERS)
                break;

            ++linksDrawn;
            float sinceMarker = 0.0f;
            for (size_t i = 1; i < points.size() && pathPlaced < MAX_PATH_MARKERS; ++i)
            {
                WorldPosition const& from = points[i - 1];
                WorldPosition const& to = points[i];
                float const length = from.GetExactDist(&to);
                for (float at = SHOWPATH_PATH_STEP - sinceMarker; at <= length && pathPlaced < MAX_PATH_MARKERS;
                     at += SHOWPATH_PATH_STEP)
                {
                    float const part = at / length;
                    Creature* marker = player->SummonCreature(
                        SHOWPATH_PATH_CREATURE, from.GetPositionX() + (to.GetPositionX() - from.GetPositionX()) * part,
                        from.GetPositionY() + (to.GetPositionY() - from.GetPositionY()) * part,
                        from.GetPositionZ() + (to.GetPositionZ() - from.GetPositionZ()) * part, 0,
                        TEMPSUMMON_TIMED_DESPAWN, SHOWPATH_DESPAWN_MS);
                    if (!marker)
                        continue;

                    marker->SetOwnerGUID(player->GetGUID());
                    if (Aura* effect = marker->AddAura(SHOWPATH_PATH_EFFECT, marker))
                        effect->SetDuration(SHOWPATH_DESPAWN_MS);
                    ++pathPlaced;
                }

                sinceMarker = std::fmod(sinceMarker + length, SHOWPATH_PATH_STEP);
            }
        }

        handler->PSendSysMessage("Showing {} nodes and {} link markers on the {} nearest of {} walking links in zone "
                                 "{} (60s)", nodesPlaced, pathPlaced, linksDrawn, trails.size(), zoneId);
        return true;
    }

    static bool HandleSetSecurityKeyCommand(ChatHandler* handler, char const* args)
    {
        if (!args || !*args)
        {
            handler->PSendSysMessage("Usage: .playerbots account setKey <securityKey>");
            return false;
        }

        Player* player = handler->GetSession()->GetPlayer();
        std::string key = args;

        PlayerbotMgr* mgr = PlayerbotsMgr::instance().GetPlayerbotMgr(player);
        if (mgr)
        {
            mgr->HandleSetSecurityKeyCommand(player, key);
            return true;
        }
        else
        {
            handler->PSendSysMessage("PlayerbotMgr instance not found.");
            return false;
        }
    }

    static bool HandleLinkAccountCommand(ChatHandler* handler, char const* args)
    {
        if (!args || !*args)
            return false;

        char* accountName = strtok((char*)args, " ");
        char* key = strtok(nullptr, " ");

        if (!accountName || !key)
        {
            handler->PSendSysMessage("Usage: .playerbots account link <accountName> <securityKey>");
            return false;
        }

        Player* player = handler->GetSession()->GetPlayer();

        PlayerbotMgr* mgr = PlayerbotsMgr::instance().GetPlayerbotMgr(player);
        if (mgr)
        {
            mgr->HandleLinkAccountCommand(player, accountName, key);
            return true;
        }
        else
        {
            handler->PSendSysMessage("PlayerbotMgr instance not found.");
            return false;
        }
    }

    static bool HandleViewLinkedAccountsCommand(ChatHandler* handler, char const* /*args*/)
    {
        Player* player = handler->GetSession()->GetPlayer();

        PlayerbotMgr* mgr = PlayerbotsMgr::instance().GetPlayerbotMgr(player);
        if (mgr)
        {
            mgr->HandleViewLinkedAccountsCommand(player);
            return true;
        }
        else
        {
            handler->PSendSysMessage("PlayerbotMgr instance not found.");
            return false;
        }
    }

    static bool HandleUnlinkAccountCommand(ChatHandler* handler, char const* args)
    {
        if (!args || !*args)
            return false;

        char* accountName = strtok((char*)args, " ");
        if (!accountName)
        {
            handler->PSendSysMessage("Usage: .playerbots account unlink <accountName>");
            return false;
        }

        Player* player = handler->GetSession()->GetPlayer();

        PlayerbotMgr* mgr = PlayerbotsMgr::instance().GetPlayerbotMgr(player);
        if (mgr)
        {
            mgr->HandleUnlinkAccountCommand(player, accountName);
            return true;
        }
        else
        {
            handler->PSendSysMessage("PlayerbotMgr instance not found.");
            return false;
        }
    }
};

void AddPlayerbotsCommandscripts() { new playerbots_commandscript(); }
