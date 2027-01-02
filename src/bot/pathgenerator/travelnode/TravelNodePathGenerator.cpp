/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "TravelNodePathGenerator.h"
#include "DetourCommon.h"
#include "TravelNodeTerrain.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
// Only to look up the ground at a place: the search itself is in GroundSearch.
constexpr int QUERY_NODES = 64;
// A step over a stone is no mountain.
constexpr float MAX_STEEP_LENGTH = 6.0f;
}  // namespace

TravelNodePathGenerator::TravelNodePathGenerator(TravelNodeTerrain const& terrain, GroundNet const& net)
    : _terrain(terrain),
      _net(net),
      _search(net),
      _query(dtAllocNavMeshQuery(), &dtFreeNavMeshQuery),
      _filter(TravelNodeTerrain::MakeFilter())
{
    _query->init(&terrain.GetNavMesh(), QUERY_NODES);
}

std::vector<std::vector<WayPoint>> TravelNodePathGenerator::FindWays(NavPoint const& start,
                                                                     std::vector<NavPoint> const& goals)
{
    std::vector<std::vector<WayPoint>> ways(goals.size());
    WayPoint const from = FindGround(start);
    if (!from.poly)
    {
        return ways;
    }

    std::vector<WayPoint> places;
    for (NavPoint const& goal : goals)
    {
        places.push_back(FindGround(goal));
    }

    // First the cheapest way. When that one climbs a mountain: the cheapest way around the mountain.
    for (float const maxSteep : {std::numeric_limits<float>::max(), MAX_STEEP_LENGTH})
    {
        std::vector<GroundSearch::Polys> const polys = _search.FindWays(from, places, maxSteep);
        for (std::size_t i = 0; i < goals.size(); ++i)
        {
            if (polys[i].empty())
            {
                continue;
            }

            std::vector<WayPoint> way = MakeWay(from, places[i], polys[i]);
            if (GetSteepLength(way) <= MAX_STEEP_LENGTH)
            {
                ways[i] = std::move(way);
                // The second search needs not look for it.
                places[i].poly = 0;
            }
        }
    }

    return ways;
}

bool TravelNodePathGenerator::CanHaveOtherWay(NavPoint const& start, NavPoint const& goal) const
{
    WayPoint const from = FindGround(start);
    WayPoint const to = FindGround(goal);
    if (!from.poly || !to.poly)
    {
        return true;
    }

    if (_net.IsConnected(from.poly, to.poly))
    {
        return false;
    }

    std::vector<uint32> const islands = FindIslandsAround(start);
    return std::ranges::any_of(FindIslandsAround(goal),
                               [&](uint32 island) { return std::ranges::binary_search(islands, island); });
}

WayPoint TravelNodePathGenerator::FindGround(NavPoint const& node) const
{
    constexpr float MAX_SIDE = 2.0f;
    constexpr float MAX_HEIGHT = 3.0f;
    NavPoint const range = {3.0f, 5.0f, 3.0f};
    WayPoint ground;
    if (dtStatusFailed(
            _query->findNearestPoly(node.data(), range.data(), &_filter, &ground.poly, ground.point.data())) ||
        dtVdist2D(node.data(), ground.point.data()) > MAX_SIDE || std::fabs(node[1] - ground.point[1]) > MAX_HEIGHT)
    {
        return {};
    }

    return ground;
}

std::vector<uint32> TravelNodePathGenerator::FindIslandsAround(NavPoint const& node) const
{
    // The search of the bots can go on over a gap of a few yards, and swim or dive up to 50 yards to a goal.
    constexpr int MAX_POLYS = 8192;
    NavPoint const range = {50.0f, 50.0f, 50.0f};
    std::vector<dtPolyRef> polys(MAX_POLYS);
    int count = 0;
    _query->queryPolygons(node.data(), range.data(), &_filter, polys.data(), &count, MAX_POLYS);
    std::vector<uint32> islands;
    for (int i = 0; i < count; ++i)
    {
        islands.push_back(_net.GetIsland(_net.GetNumber(polys[i])));
    }

    std::ranges::sort(islands);
    auto const doubles = std::ranges::unique(islands);
    islands.erase(doubles.begin(), doubles.end());
    return islands;
}

std::vector<WayPoint> TravelNodePathGenerator::MakeWay(WayPoint const& start, WayPoint const& goal,
                                                       GroundSearch::Polys const& polys) const
{
    // The corners, and each place where the way comes to the next poly: so the poly of each piece is known.
    int const maxPoints = 2 * static_cast<int>(polys.size()) + 2;
    std::vector<NavPoint> points(maxPoints);
    std::vector<dtPolyRef> pointPolys(maxPoints);
    int count = 0;
    _query->findStraightPath(start.point.data(), goal.point.data(), polys.data(), static_cast<int>(polys.size()),
                             points.front().data(), nullptr, pointPolys.data(), &count, maxPoints,
                             DT_STRAIGHTPATH_ALL_CROSSINGS);
    std::vector<WayPoint> way = {start};
    for (int i = 1; i + 1 < count; ++i)
    {
        way.push_back({points[i], pointPolys[i]});
    }

    if (way.size() == 1)
    {
        // Both nodes are on the same poly. A line of only two points counts as one through a wall (IsPathCheating).
        WayPoint middle = start;
        dtVlerp(middle.point.data(), start.point.data(), goal.point.data(), 0.5f);
        way.push_back(middle);
    }

    way.push_back(goal);
    return way;
}

float TravelNodePathGenerator::GetSteepLength(std::vector<WayPoint> const& way) const
{
    float length = 0.0f;
    for (std::size_t i = 1; i < way.size(); ++i)
    {
        if (_terrain.GetArea(way[i - 1].poly) == NAV_AREA_STEEP)
        {
            length += dtVdist(way[i - 1].point.data(), way[i].point.data());
        }
    }

    return length;
}

template <typename Visit>
void TravelNodePathGenerator::VisitPieces(std::vector<NavPoint> const& points, Visit const& visit) const
{
    // The points are up to 21 yards apart: look at the ground in between as well.
    constexpr float STEP = 2.0f;
    NavPoint const range = {0.6f, 2.5f, 0.6f};
    for (std::size_t i = 1; i < points.size(); ++i)
    {
        float const distance = dtVdist(points[i - 1].data(), points[i].data());
        for (float done = 0.0f; done < distance; done += STEP)
        {
            NavPoint point{};
            NavPoint ground{};
            dtPolyRef poly = 0;
            dtVlerp(point.data(), points[i - 1].data(), points[i].data(), done / distance);
            _query->findNearestPoly(point.data(), range.data(), &_filter, &poly, ground.data());
            // In the open sea there is no poly.
            visit(poly ? _terrain.GetArea(poly) : static_cast<uint8>(NAV_WATER), std::min(STEP, distance - done));
        }
    }
}

bool TravelNodePathGenerator::IsTooSteep(std::vector<NavPoint> const& points) const
{
    float length = 0.0f;
    VisitPieces(points, [&](uint8 area, float piece) { length += area == NAV_AREA_STEEP ? piece : 0.0f; });
    return length > MAX_STEEP_LENGTH;
}

float TravelNodePathGenerator::GetPrice(std::vector<WayPoint> const& way) const
{
    float price = 0.0f;
    for (std::size_t i = 1; i < way.size(); ++i)
    {
        price += dtVdist(way[i - 1].point.data(), way[i].point.data()) *
                 _filter.getAreaCost(_terrain.GetArea(way[i - 1].poly));
    }

    return price;
}

float TravelNodePathGenerator::GetPrice(std::vector<NavPoint> const& points) const
{
    float price = 0.0f;
    VisitPieces(points, [&](uint8 area, float piece) { price += piece * _filter.getAreaCost(area); });
    return price;
}
