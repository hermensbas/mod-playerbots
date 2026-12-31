/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "BattleGroundTactics.h"
#include "Chat.h"
#include "Creature.h"
#include "Player.h"
#include "PlayerbotCommandHelp.h"
#include "PlayerbotCommands.h"
#include "TemporarySummon.h"
#include "TravelNode.h"
#include <algorithm>
#include <cfloat>
#include <set>
#include <shared_mutex>

using namespace Acore::ChatCommands;

namespace
{
// Visual constants for showpath markers.
//   nodes → 15631, a thin cone of light (15897 is the same, but thick)
//   links → 14443, an invisible creature with the ground effect of a
//           spell (Slow), as the debug commands of cmangos show them.
//           Not 2334 as there: a game master sees that one as a man
constexpr uint32 SHOWPATH_NODE_CREATURE = 15631;
constexpr uint32 SHOWPATH_PATH_CREATURE = 14443;
constexpr uint32 SHOWPATH_PATH_EFFECT = 246;
constexpr uint32 SHOWPATH_DESPAWN_MS = 60000;
constexpr float SHOWPATH_PATH_STEP = 10.0f;

/// Collects the lights that a player has on a map.
struct LightCollector
{
    ObjectGuid const owner;
    std::vector<Creature*> lights;

    /// Looks at all creatures of the map.
    void Visit(std::unordered_map<ObjectGuid, Creature*>& creatures)
    {
        for (auto const& [guid, creature] : creatures)
        {
            bool const isLight =
                creature->GetEntry() == SHOWPATH_NODE_CREATURE || creature->GetEntry() == SHOWPATH_PATH_CREATURE;
            if (isLight && creature->IsSummon() && creature->GetOwnerGUID() == owner)
            {
                lights.push_back(creature);
            }
        }
    }

    /// Everything else on the map.
    template <class T>
    void Visit(std::unordered_map<ObjectGuid, T*>& /*others*/)
    {
    }
};

/// A second command would put its lights on top of the ones that are still there.
void RemoveLights(ChatHandler* handler)
{
    Player* player = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
    if (!player || !player->IsInWorld())
    {
        return;
    }

    LightCollector collector{player->GetGUID(), {}};
    TypeContainerVisitor<LightCollector, MapStoredObjectTypesContainer> visitor(collector);
    visitor.Visit(player->GetMap()->GetObjectsStore());
    for (Creature* light : collector.lights)
    {
        light->ToTempSummon()->UnSummon();
    }
}

/// Shows the help of `.playerbots debug`.
bool HandleDebugHelpCommand(ChatHandler* handler, char const* /*args*/)
{
    PlayerbotCommandHelp::Send(handler, "debug", "see how bots go", PlayerbotCommandHelp::DEBUG);
    return true;
}

/// `.playerbots debug bg`: shows the ways in a battleground.
bool HandleDebugBGCommand(ChatHandler* handler, char const* args)
{
    RemoveLights(handler);
    return BGTactics::HandleConsoleCommand(handler, args);
}

/// `.playerbots debug zone showpath=all|node|link`: shows the travel nodes and their links around the player for 60
/// seconds.
bool HandleDebugZoneCommand(ChatHandler* handler, char const* args)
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
    }
    else if (cmd && strcmp(cmd, "showpath=link") == 0)
    {
        showLinks = true;
    }
    else
    {
        handler->PSendSysMessage("usage: .playerbots debug zone showpath=all|node|link");
        return false;
    }

    RemoveLights(handler);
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
            {
                continue;
            }
            WorldPosition* pos = node->getPosition();
            if (!pos || pos->GetMapId() != player->GetMapId())
            {
                continue;
            }
            Creature* wp =
                player->SummonCreature(SHOWPATH_NODE_CREATURE, pos->GetPositionX(), pos->GetPositionY(),
                                       pos->GetPositionZ(), 0, TEMPSUMMON_TIMED_DESPAWN, SHOWPATH_DESPAWN_MS);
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
        {
            continue;
        }

        for (auto const& [dst, path] : *node->getLinks())
        {
            if (!dst || !path || path->getPathType() != TravelNodePathType::walk ||
                !seen.insert(std::minmax(node, dst)).second)
            {
                continue;
            }

            std::vector<WorldPosition> points = path->GetPath();
            std::erase_if(points,
                          [player](WorldPosition const& point) { return point.GetMapId() != player->GetMapId(); });
            if (points.empty())
            {
                continue;
            }

            float nearest = FLT_MAX;
            for (WorldPosition const& point : points)
            {
                nearest = std::min(nearest, point.GetExactDist(&playerPosition));
            }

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
        {
            break;
        }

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
                    from.GetPositionZ() + (to.GetPositionZ() - from.GetPositionZ()) * part, 0, TEMPSUMMON_TIMED_DESPAWN,
                    SHOWPATH_DESPAWN_MS);
                if (!marker)
                {
                    continue;
                }

                marker->SetOwnerGUID(player->GetGUID());
                if (Aura* effect = marker->AddAura(SHOWPATH_PATH_EFFECT, marker))
                {
                    effect->SetDuration(SHOWPATH_DESPAWN_MS);
                }
                ++pathPlaced;
            }

            sinceMarker = std::fmod(sinceMarker + length, SHOWPATH_PATH_STEP);
        }
    }

    handler->PSendSysMessage(
        "Showing {} nodes and {} link markers on the {} nearest of {} walking links in zone "
        "{} (60s)",
        nodesPlaced, pathPlaced, linksDrawn, trails.size(), zoneId);
    return true;
}
}  // namespace

bool PlayerbotCommands::HandleShowTravelNodes(ChatHandler* handler, char const* args)
{
    std::string_view const what = args ? args : "";
    // Not constant: the commands below cut the text into words.
    std::string showpath = "showpath=all";
    if (what.starts_with("node"))
    {
        showpath = "showpath=node";
    }
    else if (what.starts_with("link"))
    {
        showpath = "showpath=link";
    }
    else if (!what.empty() && what != "all")
    {
        handler->SendSysMessage("usage: .playerbots travel show [node|link]");
        return true;
    }

    // A battleground has ways, and no nodes.
    if (handler->GetSession()->GetPlayer()->InBattleground())
    {
        showpath = "showpath=all";
        return HandleDebugBGCommand(handler, showpath.c_str());
    }

    return HandleDebugZoneCommand(handler, showpath.c_str());
}

ChatCommandTable const& PlayerbotCommands::GetDebugTable()
{
    static ChatCommandTable const table = {
        {"", HandleDebugHelpCommand, SEC_GAMEMASTER, Console::Yes},
        {"bg", HandleDebugBGCommand, SEC_GAMEMASTER, Console::Yes},
        {"zone", HandleDebugZoneCommand, SEC_GAMEMASTER, Console::No},
    };

    return table;
}
