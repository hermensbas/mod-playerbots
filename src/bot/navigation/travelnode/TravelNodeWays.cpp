/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "TravelNodeWays.h"
#include "DBCStores.h"
#include "DetourCommon.h"
#include "MMapMgr.h"
#include "MapMgr.h"
#include "MotionMaster.h"
#include "ObjectMgr.h"
#include "PlayerbotsDatabase.h"
#include "TravelNode.h"
#include "Unit.h"
#include "WaypointMgr.h"
#include "WayShaper.h"
#include <algorithm>
#include <atomic>
#include <thread>

namespace
{
static_assert(WayShaper::MAX_POINT_DISTANCE * WayShaper::MAX_POINT_DISTANCE < TravelPath::MAX_HOP_SQ);

/// A place in the order of Detour.
NavPoint ToNav(WorldPosition const& position)
{
    return {position.GetPositionY(), position.GetPositionZ(), position.GetPositionX()};
}

/// The same for a whole way.
std::vector<NavPoint> ToNav(std::vector<WorldPosition> const& way)
{
    std::vector<NavPoint> points;
    points.reserve(way.size());
    for (WorldPosition const& position : way)
    {
        points.push_back(ToNav(position));
    }

    return points;
}

/// The middle points of all roads of a map. Empty without the table: then there are only short cuts.
std::vector<NavPoint> LoadRoads(uint32 mapId)
{
    std::vector<NavPoint> roads;
    QueryResult result =
        PlayerbotsDatabase.Query("SELECT `x`, `y`, `z` FROM `playerbots_travelnode_road` WHERE `map_id` = {}", mapId);
    if (!result)
    {
        LOG_ERROR("playerbots", "Map {} has no roads in playerbots_travelnode_road: no way there follows one.", mapId);
        return roads;
    }

    roads.reserve(result->GetRowCount());
    do
    {
        Field const* fields = result->Fetch();
        roads.push_back({fields[1].Get<float>(), fields[2].Get<float>(), fields[0].Get<float>()});
    } while (result->NextRow());

    return roads;
}

/// The places where a creature can be: where it stands, or a point every few yards on the path of a patrol. Patrols
/// walk on the roads as well, so without this the ways along the roads would meet all of them.
std::vector<NavPoint> GetPlaces(ObjectGuid::LowType spawnId, CreatureData const& creature)
{
    constexpr float STEP = 10.0f;
    std::vector<NavPoint> places = {{creature.posY, creature.posZ, creature.posX}};
    CreatureAddon const* addon =
        creature.movementType == WAYPOINT_MOTION_TYPE ? sObjectMgr->GetCreatureAddon(spawnId) : nullptr;
    WaypointPath const* path = addon ? sWaypointMgr->GetPath(addon->path_id) : nullptr;
    if (!path)
    {
        return places;
    }

    NavPoint last{};
    for (std::size_t i = 0; i < path->Nodes.size(); ++i)
    {
        WaypointNode const& node = path->Nodes[i];
        NavPoint const point = {node.Y, node.Z, node.X};
        int const steps = i ? std::max(1, static_cast<int>(dtVdist(last.data(), point.data()) / STEP)) : 1;
        for (int j = 1; j <= steps; ++j)
        {
            NavPoint& place = places.emplace_back();
            dtVlerp(place.data(), i ? last.data() : point.data(), point.data(),
                    static_cast<float>(j) / static_cast<float>(steps));
        }

        last = point;
    }

    return places;
}

/// Calls `work` with each number below `count`, on `threads` threads. `makeWork`: each thread has its own one.
template <typename MakeWork>
void RunOnThreads(std::size_t count, uint32 threads, MakeWork const& makeWork)
{
    std::atomic<std::size_t> next = 0;
    std::vector<std::jthread> workers;
    for (uint32 i = 0; i < threads; ++i)
    {
        workers.emplace_back(
            [&]
            {
                auto work = makeWork();
                for (std::size_t number = next++; number < count; number = next++)
                {
                    work(number);
                }
            });
    }

    // A jthread waits for its end here.
    workers.clear();
}
}  // namespace

std::unique_ptr<TravelNodeWays> TravelNodeWays::Create(uint32 mapId)
{
    MapEntry const* entry = sMapStore.LookupEntry(mapId);
    Map* map = entry && entry->IsContinent() ? sMapMgr->FindBaseMap(mapId) : nullptr;
    dtNavMesh const* navMesh = map ? map->GetMapCollisionData().GetMMapData().GetNavMesh() : nullptr;
    if (!navMesh)
    {
        return nullptr;
    }

    std::vector<NavPoint> enemies;
    for (auto const& [spawnId, creature] : sObjectMgr->GetAllCreatureData())
    {
        if (creature.mapid == mapId && IsEnemyOfAll(creature))
        {
            std::vector<NavPoint> const places = GetPlaces(spawnId, creature);
            enemies.insert(enemies.end(), places.begin(), places.end());
        }
    }

    std::vector<NavPoint> const roads = LoadRoads(mapId);
    LOG_INFO("playerbots", ">> Map {}: {} points of roads and {} places of enemies for the ways between travel nodes.",
             mapId, roads.size(), enemies.size());
    // No map runs while the links are made, and the marks go away again at the end.
    return std::make_unique<TravelNodeWays>(const_cast<dtNavMesh&>(*navMesh), roads, enemies);
}

bool TravelNodeWays::IsEnemyOfAll(CreatureData const& creature)
{
    constexpr uint32 HUMAN_FACTION = 1;
    constexpr uint32 ORC_FACTION = 2;
    CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(creature.id);
    FactionTemplateEntry const* faction = creatureTemplate && !creatureTemplate->npcflag
                                              ? sFactionTemplateStore.LookupEntry(creatureTemplate->faction)
                                              : nullptr;
    FactionTemplateEntry const* human = sFactionTemplateStore.LookupEntry(HUMAN_FACTION);
    FactionTemplateEntry const* orc = sFactionTemplateStore.LookupEntry(ORC_FACTION);
    return faction && human && orc && Unit::GetFactionReactionTo(human, faction) < REP_NEUTRAL &&
           Unit::GetFactionReactionTo(orc, faction) < REP_NEUTRAL;
}

TravelNodeWays::TravelNodeWays(dtNavMesh& navMesh, std::vector<NavPoint> const& roads,
                               std::vector<NavPoint> const& enemies)
    : _roads(roads),
      _terrain(navMesh, _roads, enemies),
      _net(navMesh, TravelNodeTerrain::MakeFilter()),
      _generator(_terrain, _net)
{
}

TravelNodeWays::NodePair TravelNodeWays::MakePair(TravelNode* from, TravelNode* to)
{
    return {std::min(from, to), std::max(from, to)};
}

std::vector<TravelNodeWays::NodePair> TravelNodeWays::SortPairs(std::vector<NodePair> const& pairs)
{
    std::vector<NodePair> sorted;
    sorted.reserve(pairs.size());
    for (auto const& [first, second] : pairs)
    {
        sorted.push_back(MakePair(first, second));
    }

    std::ranges::sort(sorted);
    auto const doubles = std::ranges::unique(sorted);
    sorted.erase(doubles.begin(), doubles.end());
    return sorted;
}

void TravelNodeWays::SearchAll(std::vector<NodePair> const& pairs, uint32 threads)
{
    std::vector<NodePair> const open = SortPairs(pairs);
    // One search finds the ways from a node to all others.
    std::vector<std::size_t> starts;
    for (std::size_t i = 0; i < open.size(); ++i)
    {
        if (i == 0 || open[i].first != open[i - 1].first)
        {
            starts.push_back(i);
        }
    }

    starts.push_back(open.size());
    std::vector<std::vector<WayPoint>> ways(open.size());
    RunOnThreads(starts.size() - 1, threads,
                 [&]
                 {
                     return [&, generator = TravelNodePathGenerator(_terrain, _net)](std::size_t number) mutable
                     {
                         std::size_t const first = starts[number];
                         std::vector<NavPoint> goals;
                         for (std::size_t i = first; i < starts[number + 1]; ++i)
                         {
                             goals.push_back(ToNav(*open[i].second->getPosition()));
                         }

                         std::ranges::move(generator.FindWays(ToNav(*open[first].first->getPosition()), goals),
                                           ways.begin() + first);
                     };
                 });
    for (std::size_t i = 0; i < open.size(); ++i)
    {
        _ways[open[i]] = std::move(ways[i]);
    }
}

void TravelNodeWays::ShapeAll(std::vector<NodePair> const& pairs, uint32 threads)
{
    std::vector<NodePair> const open = SortPairs(pairs);
    std::vector<std::vector<NavPoint>> ways(open.size());
    RunOnThreads(open.size(), threads,
                 [&]
                 {
                     return [&, shaper = WayShaper(_terrain, _roads)](std::size_t number) mutable
                     {
                         auto const way = _ways.find(open[number]);
                         if (way != _ways.end() && !way->second.empty())
                         {
                             ways[number] = shaper.Shape(way->second);
                         }
                     };
                 });
    for (std::size_t i = 0; i < open.size(); ++i)
    {
        _shapedWays[open[i]] = std::move(ways[i]);
    }
}

std::vector<WayPoint> const& TravelNodeWays::FindWay(NodePair const& pair)
{
    auto const [way, isNew] = _ways.try_emplace(pair);
    if (isNew)
    {
        way->second = std::move(
            _generator.FindWays(ToNav(*pair.first->getPosition()), {ToNav(*pair.second->getPosition())}).front());
    }

    return way->second;
}

std::vector<WorldPosition> TravelNodeWays::ToWorld(std::vector<NavPoint> const& points, NodePair const& pair,
                                                   TravelNode const* from)
{
    if (points.empty())
    {
        return {};
    }

    std::vector<WorldPosition> way;
    way.reserve(points.size());
    uint32 const mapId = pair.first->GetMapId();
    for (NavPoint const& point : points)
    {
        way.emplace_back(mapId, point[2], point[0], point[1]);
    }

    way.front() = *pair.first->getPosition();
    way.back() = *pair.second->getPosition();
    if (from != pair.first)
    {
        std::ranges::reverse(way);
    }

    return way;
}

bool TravelNodeWays::HasWay(TravelNode* from, TravelNode* to)
{
    return !FindWay(MakePair(from, to)).empty();
}

std::vector<WorldPosition> TravelNodeWays::GetWay(TravelNode* from, TravelNode* to)
{
    NodePair const pair = MakePair(from, to);
    std::vector<NavPoint> points;
    for (WayPoint const& place : FindWay(pair))
    {
        points.push_back(place.point);
    }

    return ToWorld(points, pair, from);
}

std::vector<WorldPosition> TravelNodeWays::GetShapedWay(TravelNode* from, TravelNode* to)
{
    NodePair const pair = MakePair(from, to);
    if (!_shapedWays.contains(pair))
    {
        FindWay(pair);
        ShapeAll({pair}, 1);
    }

    return ToWorld(_shapedWays[pair], pair, from);
}

bool TravelNodeWays::CanHaveOtherWay(TravelNode* from, TravelNode* to) const
{
    return _generator.CanHaveOtherWay(ToNav(*from->getPosition()), ToNav(*to->getPosition()));
}

bool TravelNodeWays::IsTooSteep(std::vector<WorldPosition> const& way) const
{
    return _generator.IsTooSteep(ToNav(way));
}

float TravelNodeWays::GetPrice(TravelNode* from, TravelNode* to, std::vector<WorldPosition> const& way) const
{
    auto const own = _ways.find(MakePair(from, to));
    bool const isOwn = own != _ways.end() && !own->second.empty();
    return isOwn ? _generator.GetPrice(own->second) : _generator.GetPrice(ToNav(way));
}
