/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "TravelNodeTerrain.h"
#include "DetourCommon.h"
#include "PlayerbotAIConfig.h"
#include "RoadMap.h"
#include <algorithm>
#include <cmath>
#include <memory>

namespace
{
// What a yard costs. It works as the route planner of a car: a road is half the price of open ground, so a way follows
// a road as long as it is not twice as long. Only the relation counts, and no price may be below 1 (Detour). The other
// prices are settings (TravelNodePrices).
constexpr float ROAD_PRICE = 1.0f;
constexpr float STEEP_PRICE = 40.0f;

// A creature of the same level notices a player this near, in yards.
constexpr float ENEMY_RANGE = 20.0f;
// A player slides down from steeper ground: the cosine of 50 degrees.
constexpr float STEEPEST = 0.6428f;
// A poly is steep when this part of it is.
constexpr float STEEP_PART = 0.4f;

/// How much of a poly is too steep, from 0 to 1. Its exact shape is in the detail triangles.
float GetSteepPart(dtMeshTile const& tile, int number)
{
    dtPoly const& poly = tile.polys[number];
    dtPolyDetail const& detail = tile.detailMeshes[number];
    float total = 0.0f;
    float steep = 0.0f;
    for (unsigned int i = 0; i < detail.triCount; ++i)
    {
        unsigned char const* triangle = &tile.detailTris[(detail.triBase + i) * 4];
        std::array<float const*, 3> corners{};
        for (std::size_t j = 0; j < corners.size(); ++j)
        {
            corners[j] = triangle[j] < poly.vertCount
                             ? &tile.verts[poly.verts[triangle[j]] * 3]
                             : &tile.detailVerts[(detail.vertBase + triangle[j] - poly.vertCount) * 3];
        }

        NavPoint first{};
        NavPoint second{};
        NavPoint up{};
        dtVsub(first.data(), corners[1], corners[0]);
        dtVsub(second.data(), corners[2], corners[0]);
        dtVcross(up.data(), first.data(), second.data());
        // Its size seen from above, and the real one.
        float const flat = std::fabs(up[1]);
        total += flat;
        steep += flat < STEEPEST * dtVlen(up.data()) ? flat : 0.0f;
    }

    return total > 0.0f ? steep / total : 0.0f;
}
}  // namespace

TravelNodeTerrain::TravelNodeTerrain(dtNavMesh& navMesh, RoadMap const& roads, std::vector<NavPoint> const& enemies)
    : _navMesh(navMesh)
{
    // In this order: a road on steep ground is a road, and enemies can stand next to a road.
    MarkSteepGround();
    MarkRoads(roads);
    MarkEnemies(enemies);
}

TravelNodeTerrain::~TravelNodeTerrain()
{
    // A poly can have more than one mark. The first one has the old area.
    for (auto change = _oldAreas.rbegin(); change != _oldAreas.rend(); ++change)
    {
        _navMesh.setPolyArea(change->first, change->second);
    }
}

dtQueryFilter TravelNodeTerrain::MakeFilter()
{
    dtQueryFilter filter;
    filter.setIncludeFlags(NAV_GROUND | NAV_WATER);
    filter.setExcludeFlags(NAV_MAGMA | NAV_SLIME | BOT_NAV_GROUND_STEEP);
    TravelNodePrices const& prices = sPlayerbotAIConfig.PathSearchTravelNodePrices;
    filter.setAreaCost(NAV_GROUND, prices.Ground);
    filter.setAreaCost(NAV_WATER, prices.Water);
    filter.setAreaCost(NAV_AREA_ROAD, ROAD_PRICE);
    filter.setAreaCost(NAV_AREA_ROAD_MOB_AGGRO, prices.RoadWithEnemies);
    filter.setAreaCost(NAV_AREA_MOB_AGGRO, prices.Enemies);
    filter.setAreaCost(NAV_AREA_STEEP, STEEP_PRICE);
    return filter;
}

uint8 TravelNodeTerrain::GetArea(dtPolyRef poly) const
{
    uint8 area = 0;
    return dtStatusSucceed(_navMesh.getPolyArea(poly, &area)) ? area : 0;
}

void TravelNodeTerrain::SetArea(dtPolyRef poly, uint8 area)
{
    uint8 const oldArea = GetArea(poly);
    if (oldArea != area)
    {
        _oldAreas.emplace_back(poly, oldArea);
        _navMesh.setPolyArea(poly, area);
    }
}

template <typename Visit>
void TravelNodeTerrain::VisitGround(Visit const& visit)
{
    dtQueryFilter const filter = MakeFilter();
    dtNavMesh const& navMesh = _navMesh;
    for (int i = 0; i < navMesh.getMaxTiles(); ++i)
    {
        dtMeshTile const* tile = navMesh.getTile(i);
        if (!tile || !tile->header)
        {
            continue;
        }

        dtPolyRef const base = navMesh.getPolyRefBase(tile);
        for (int j = 0; j < tile->header->polyCount; ++j)
        {
            if (tile->polys[j].getType() == DT_POLYTYPE_GROUND && filter.passFilter(base | j, tile, &tile->polys[j]))
            {
                visit(*tile, j, base | j);
            }
        }
    }
}

void TravelNodeTerrain::MarkSteepGround()
{
    VisitGround(
        [this](dtMeshTile const& tile, int number, dtPolyRef poly)
        {
            if (tile.polys[number].getArea() == NAV_GROUND && GetSteepPart(tile, number) >= STEEP_PART)
            {
                SetArea(poly, NAV_AREA_STEEP);
            }
        });
}

void TravelNodeTerrain::MarkRoads(RoadMap const& roads)
{
    // Two points this near are neighbours on the same road.
    constexpr float NEIGHBOUR_RANGE = 4.5f;
    constexpr int NODES = 512;
    std::unique_ptr<dtNavMeshQuery, decltype(&dtFreeNavMeshQuery)> query(dtAllocNavMeshQuery(), &dtFreeNavMeshQuery);
    query->init(&_navMesh, NODES);
    dtQueryFilter const filter = MakeFilter();
    auto const mark = [&](NavPoint const& point)
    {
        NavPoint const range = {0.6f, 5.0f, 0.6f};
        dtPolyRef poly = 0;
        NavPoint ground{};
        query->findNearestPoly(point.data(), range.data(), &filter, &poly, ground.data());
        uint8 const area = poly ? GetArea(poly) : 0;
        if (area == NAV_GROUND || area == NAV_AREA_STEEP)
        {
            SetArea(poly, NAV_AREA_ROAD);
        }
    };

    std::vector<RoadMap::Place> const& places = roads.GetPlaces();
    for (std::size_t i = 0; i < places.size(); ++i)
    {
        mark(places[i].point);
        for (uint32 const other : roads.FindAround(places[i].point, NEIGHBOUR_RANGE))
        {
            for (float part = 0.25f; other > i && part < 1.0f; part += 0.25f)
            {
                NavPoint between{};
                dtVlerp(between.data(), places[i].point.data(), places[other].point.data(), part);
                mark(between);
            }
        }
    }
}

void TravelNodeTerrain::MarkEnemies(std::vector<NavPoint> const& enemies)
{
    constexpr int MAX_POLYS = 2560;
    constexpr int NODES = 1024;
    std::unique_ptr<dtNavMeshQuery, decltype(&dtFreeNavMeshQuery)> query(dtAllocNavMeshQuery(), &dtFreeNavMeshQuery);
    query->init(&_navMesh, NODES);
    dtQueryFilter const filter = MakeFilter();
    std::vector<dtPolyRef> polys(MAX_POLYS);
    for (NavPoint const& enemy : enemies)
    {
        NavPoint const range = {5.0f, 5.0f, 5.0f};
        dtPolyRef start = 0;
        NavPoint ground{};
        query->findNearestPoly(enemy.data(), range.data(), &filter, &start, ground.data());
        int count = 0;
        if (!start || dtStatusFailed(query->findPolysAroundCircle(start, ground.data(), ENEMY_RANGE, &filter,
                                                                  polys.data(), nullptr, nullptr, &count, MAX_POLYS)))
        {
            continue;
        }

        for (int i = 0; i < count; ++i)
        {
            uint8 const area = GetArea(polys[i]);
            if (area == NAV_AREA_ROAD)
            {
                SetArea(polys[i], NAV_AREA_ROAD_MOB_AGGRO);
            }
            else if (area == NAV_GROUND)
            {
                SetArea(polys[i], NAV_AREA_MOB_AGGRO);
            }
        }
    }
}
