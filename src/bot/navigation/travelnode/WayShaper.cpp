/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "WayShaper.h"
#include "DetourCommon.h"
#include "TravelNodeTerrain.h"
#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <utility>

namespace
{
// How often all points move.
constexpr int ROUNDS = 30;
// The walls and the road are looked up again after so many rounds.
constexpr int ROUNDS_PER_LOOK = 4;
// Yards between two points.
constexpr float STEP_LENGTH = 4.0f;
// How much of the distance a point goes in one round: between its neighbours, to the road, and away from a wall.
constexpr float SMOOTHING = 0.5f;
constexpr float ROAD_PULL = 0.3f;
constexpr float WALL_PUSH = 0.5f;
// A point moves no further in one round.
constexpr float MAX_MOVE = 3.0f;
// Less than this is no move.
constexpr float MIN_MOVE = 0.03f;

// The middle of a bot stays this far from a wall when there is room.
constexpr float WANTED_ROOM = 2.0f;
constexpr float LOOK_RANGE = WANTED_ROOM + 0.5f;

// From this near a road pulls a point. Polys are up to 21 yards wide: on one with a road, from further.
constexpr float ROAD_RANGE = 6.0f;
constexpr float ROAD_POLY_RANGE = 16.0f;
// The direction of the way comes from so many points before and after.
constexpr std::size_t DIRECTION_STEPS = 5;
// On a road: not further than this from its middle.
constexpr float ON_ROAD = 1.5f;

// The height of the points above the ground.
constexpr float POINT_HEIGHT = 0.5f;
constexpr int MAX_RAY_POLYS = 96;
constexpr int QUERY_NODES = 2048;

/// The distance over the ground.
float GetDistance(WayPoint const& from, WayPoint const& to)
{
    return dtVdist2D(from.point.data(), to.point.data());
}

/// Is the point near the straight line between these two, to the side and in height?
bool IsOnLine(NavPoint const& from, NavPoint const& to, NavPoint const& point)
{
    constexpr float MAX_SIDE = 0.25f;
    constexpr float MAX_HEIGHT = 0.5f;
    float part = 0.0f;
    dtDistancePtSegSqr2D(point.data(), from.data(), to.data(), part);
    NavPoint onLine{};
    dtVlerp(onLine.data(), from.data(), to.data(), part);
    return dtVdist2D(point.data(), onLine.data()) <= MAX_SIDE && std::fabs(point[1] - onLine[1]) <= MAX_HEIGHT;
}

/// Takes the points out that lie on a straight line: each one costs memory on the server, and a bot walks the same way
/// without them.
std::vector<NavPoint> DropStraightPoints(std::vector<NavPoint> const& points)
{
    std::vector<NavPoint> kept = {points.front()};
    std::size_t last = 0;
    for (std::size_t i = 1; i + 1 < points.size(); ++i)
    {
        NavPoint const& from = points[last];
        NavPoint const& to = points[i + 1];
        bool const isStraight = dtVdist(from.data(), to.data()) <= WayShaper::MAX_POINT_DISTANCE &&
                                std::all_of(points.begin() + last + 1, points.begin() + i + 1,
                                            [&](NavPoint const& point) { return IsOnLine(from, to, point); });
        // A way of only two points counts as one through a wall (IsPathCheating).
        bool const isOnlyOne = kept.size() == 1 && i + 2 == points.size();
        if (!isStraight || isOnlyOne)
        {
            kept.push_back(points[i]);
            last = i;
        }
    }

    kept.push_back(points.back());
    return kept;
}

/// Is this a poly with a road?
bool IsRoad(uint8 area)
{
    return area == NAV_AREA_ROAD || area == NAV_AREA_ROAD_MOB_AGGRO;
}
}  // namespace

WayShaper::WayShaper(TravelNodeTerrain const& terrain, RoadMap const& roads)
    : _terrain(terrain),
      _roads(roads),
      _query(dtAllocNavMeshQuery(), &dtFreeNavMeshQuery),
      _filter(TravelNodeTerrain::MakeFilter())
{
    _query->init(&terrain.GetNavMesh(), QUERY_NODES);
}

std::vector<NavPoint> WayShaper::Shape(std::vector<WayPoint> const& way)
{
    SetSteps(FindCorners(way));
    for (int round = 0; round < ROUNDS; ++round)
    {
        // When the points are near their place, and again near the end.
        if (round == ROUNDS / 2 || round == ROUNDS * 3 / 4)
        {
            TakeMiddleOfRoad();
        }

        if (round % ROUNDS_PER_LOOK == 0)
        {
            for (std::size_t i = 1; i + 1 < _steps.size(); ++i)
            {
                LookAround(_steps[i]);
            }
        }

        Smooth();
    }

    std::vector<NavPoint> points;
    for (Step& step : _steps)
    {
        SetHeight(step.place);
        NavPoint const& point = step.place.point;
        points.push_back({point[0], point[1] + POINT_HEIGHT, point[2]});
    }

    return DropStraightPoints(points);
}

std::vector<WayPoint> WayShaper::FindCorners(std::vector<WayPoint> const& way) const
{
    // No line is longer than this, in yards.
    constexpr float MAX_LINE = 60.0f;
    // The same price: the sums are not exact.
    constexpr float SAME_COST = 1.02f;
    // A free line can follow after some that are not.
    constexpr std::size_t MAX_BLOCKED = 12;
    std::vector<WayPoint> corners = {way.front()};
    for (std::size_t from = 0; from + 1 < way.size();)
    {
        std::size_t next = from + 1;
        float cost = 0.0f;
        float length = 0.0f;
        for (std::size_t to = from + 1; to < way.size() && to <= next + MAX_BLOCKED; ++to)
        {
            float const distance = dtVdist(way[to - 1].point.data(), way[to].point.data());
            length += distance;
            cost += distance * _filter.getAreaCost(_terrain.GetArea(way[to - 1].poly));
            if (length > MAX_LINE)
            {
                break;
            }

            if (to > from + 1 && GetCost(way[from], way[to]) <= cost * SAME_COST + SMOOTHING)
            {
                next = to;
            }
        }

        from = next;
        corners.push_back(way[from]);
    }

    return corners;
}

void WayShaper::SetSteps(std::vector<WayPoint> const& corners)
{
    _steps.clear();
    _steps.push_back({corners.front()});
    for (std::size_t i = 1; i < corners.size(); ++i)
    {
        WayPoint const& from = corners[i - 1];
        WayPoint const& to = corners[i];
        int const count = std::max(1, static_cast<int>(std::ceil(GetDistance(from, to) / STEP_LENGTH)));
        WayPoint place = from;
        for (int j = 1; j < count; ++j)
        {
            float const part = static_cast<float>(j) / static_cast<float>(count);
            float const y = from.point[0] + (to.point[0] - from.point[0]) * part;
            float const x = from.point[2] + (to.point[2] - from.point[2]) * part;
            if (!Walk(place, y - place.point[0], x - place.point[2]))
            {
                break;
            }

            _steps.push_back({place});
        }

        _steps.push_back({to});
    }

    for (std::size_t i = 0; i < _steps.size(); ++i)
    {
        NavPoint away{};
        _steps[i].room = GetRoom(_steps[i].place, away);
        _steps[i].isFree = i == 0 || IsFree(_steps[i - 1].place, _steps[i].place);
    }
}

void WayShaper::LookAround(Step& step) const
{
    SetHeight(step.place);
    step.road =
        _roads.FindNearest(step.place.point, IsRoad(_terrain.GetArea(step.place.poly)) ? ROAD_POLY_RANGE : ROAD_RANGE);
    NavPoint away{};
    step.room = GetRoom(step.place, away);
    float const push = std::max(0.0f, WANTED_ROOM - step.room) * WALL_PUSH;
    step.pushY = away[0] * push;
    step.pushX = away[2] * push;
}

void WayShaper::Smooth()
{
    for (std::size_t i = 1; i + 1 < _steps.size(); ++i)
    {
        NavPoint pull = GetPull(i);
        float const length = std::hypot(pull[0], pull[2]);
        if (length < MIN_MOVE)
        {
            continue;
        }

        float const part = std::min(1.0f, MAX_MOVE / length);
        if (!MoveStep(i, pull[0] * part, pull[2] * part))
        {
            MoveStep(i, pull[0] * part / 2.0f, pull[2] * part / 2.0f);
        }
    }
}

NavPoint WayShaper::GetPull(std::size_t number) const
{
    Step const& step = _steps[number];
    NavPoint const& point = step.place.point;
    NavPoint const& last = _steps[number - 1].place.point;
    NavPoint const& next = _steps[number + 1].place.point;
    float y = ((last[0] + next[0]) / 2.0f - point[0]) * SMOOTHING + step.pushY;
    float x = ((last[2] + next[2]) / 2.0f - point[2]) * SMOOTHING + step.pushX;
    if (!step.road)
    {
        return {y, 0.0f, x};
    }

    // Only to the side of the road, and only as much as the way goes along it: a way can also cross a road.
    RoadMap::Place const& road = *step.road;
    NavPoint const& before = _steps[number > DIRECTION_STEPS ? number - DIRECTION_STEPS : 0].place.point;
    NavPoint const& after = _steps[std::min(number + DIRECTION_STEPS, _steps.size() - 1)].place.point;
    float const wayY = after[0] - before[0];
    float const wayX = after[2] - before[2];
    float const length = wayY * wayY + wayX * wayX;
    float const along = wayY * road.directionY + wayX * road.directionX;
    float const pull = length > 0.0f ? ROAD_PULL * along * along / length : 0.0f;
    float const toRoadY = road.point[0] - point[0];
    float const toRoadX = road.point[2] - point[2];
    float const aside = toRoadY * road.directionX - toRoadX * road.directionY;
    y += aside * road.directionX * pull;
    x -= aside * road.directionY * pull;
    return {y, 0.0f, x};
}

bool WayShaper::MoveStep(std::size_t number, float y, float x)
{
    Step& step = _steps[number];
    WayPoint const old = step.place;
    if (IsInside(old.poly, old.point[0] + y, old.point[2] + x))
    {
        // Most moves stay on the poly. Its height follows later.
        step.place.point[0] += y;
        step.place.point[2] += x;
    }
    else if (!Walk(step.place, y, x))
    {
        return false;
    }

    // With so much room around both ends nothing can be between them.
    constexpr float MARGIN = 0.2f;
    float const moved = std::hypot(y, x);
    auto const isLineFree = [&](std::size_t other)
    {
        WayPoint& neighbour = _steps[other].place;
        if (step.room - moved + _steps[other].room > GetDistance(step.place, neighbour) + MARGIN)
        {
            return true;
        }

        SetHeight(step.place);
        SetHeight(neighbour);
        return IsFree(_steps[std::min(number, other)].place, _steps[std::max(number, other)].place);
    };
    bool const isFree = isLineFree(number - 1);
    bool const isNextFree = isLineFree(number + 1);
    Step& next = _steps[number + 1];
    if ((step.isFree && !isFree) || (next.isFree && !isNextFree))
    {
        step.place = old;
        return false;
    }

    step.isFree = isFree;
    next.isFree = isNextFree;
    step.room = std::max(0.0f, step.room - moved);
    return true;
}

void WayShaper::TakeMiddleOfRoad()
{
    // No longer part than this, in yards, and no smaller bend.
    constexpr float MAX_LENGTH = 70.0f;
    constexpr float MIN_BEND = 2.0f;
    std::vector<WayPoint> middles(_steps.size());
    std::vector<float> distances(_steps.size());
    for (std::size_t i = 0; i < _steps.size(); ++i)
    {
        middles[i] = FindMiddleOfRoad(_steps[i].place, distances[i]);
    }

    for (std::size_t first = 1; first + 1 < _steps.size(); ++first)
    {
        if (distances[first - 1] > ON_ROAD || distances[first] <= ON_ROAD)
        {
            continue;
        }

        // Where is the way back on the road?
        std::size_t last = first;
        float length = 0.0f;
        float bend = 0.0f;
        while (last < _steps.size() && distances[last] > ON_ROAD && distances[last] <= ROAD_POLY_RANGE &&
               length < MAX_LENGTH)
        {
            length += GetDistance(_steps[last - 1].place, _steps[last].place);
            bend = std::max(bend, distances[last]);
            ++last;
        }

        if (last == _steps.size() || distances[last] > ON_ROAD || bend < MIN_BEND)
        {
            continue;
        }

        bool isFree = true;
        for (std::size_t i = first; isFree && i <= last; ++i)
        {
            WayPoint const& from = i == first ? _steps[i - 1].place : middles[i - 1];
            WayPoint const& to = i == last ? _steps[i].place : middles[i];
            isFree = from.poly && to.poly && IsFree(from, to);
        }

        for (std::size_t i = first; isFree && i < last; ++i)
        {
            _steps[i] = {middles[i]};
            LookAround(_steps[i]);
        }

        first = last;
    }
}

WayPoint WayShaper::FindMiddleOfRoad(WayPoint const& place, float& distance) const
{
    distance = FLT_MAX;
    RoadMap::Place const* road = _roads.FindNearest(place.point, ROAD_POLY_RANGE);
    if (!road)
    {
        return {};
    }

    float const aside =
        (road->point[0] - place.point[0]) * road->directionX - (road->point[2] - place.point[2]) * road->directionY;
    distance = std::fabs(aside);
    NavPoint const middle = {place.point[0] + aside * road->directionX, road->point[1],
                             place.point[2] - aside * road->directionY};
    NavPoint const range = {0.3f, 4.0f, 0.3f};
    WayPoint ground;
    _query->findNearestPoly(middle.data(), range.data(), &_filter, &ground.poly, ground.point.data());
    return ground;
}

float WayShaper::GetRoom(WayPoint const& place, NavPoint& away) const
{
    constexpr float ON_THE_EDGE = 0.02f;
    away = {};
    float room = LOOK_RANGE;
    NavPoint wall{};
    if (dtStatusFailed(_query->findDistanceToWall(place.poly, place.point.data(), LOOK_RANGE, &_filter, &room,
                                                  wall.data(), away.data())))
    {
        return LOOK_RANGE;
    }

    if (room >= ON_THE_EDGE && std::isfinite(away[0]) && std::isfinite(away[2]))
    {
        return room;
    }

    // On the edge itself Detour has no direction. The middle of the poly is always away from it.
    dtMeshTile const* tile = nullptr;
    dtPoly const* poly = nullptr;
    _terrain.GetNavMesh().getTileAndPolyByRefUnsafe(place.poly, &tile, &poly);
    NavPoint center{};
    dtCalcPolyCenter(center.data(), poly->verts, poly->vertCount, tile->verts);
    away = {center[0] - place.point[0], 0.0f, center[2] - place.point[2]};
    float const length = std::hypot(away[0], away[2]);
    if (length < ON_THE_EDGE)
    {
        away = {};
        return LOOK_RANGE;
    }

    away[0] /= length;
    away[2] /= length;
    return room;
}

bool WayShaper::Walk(WayPoint& place, float y, float x) const
{
    constexpr int MAX_POLYS = 16;
    SetHeight(place);
    NavPoint const target = {place.point[0] + y, place.point[1], place.point[2] + x};
    std::array<dtPolyRef, MAX_POLYS> polys{};
    int count = 0;
    WayPoint end;
    if (dtStatusFailed(_query->moveAlongSurface(place.poly, place.point.data(), target.data(), &_filter,
                                                end.point.data(), polys.data(), &count, MAX_POLYS)) ||
        !count)
    {
        return false;
    }

    end.poly = polys[count - 1];
    SetHeight(end);
    place = end;
    return true;
}

bool WayShaper::IsInside(dtPolyRef poly, float y, float x) const
{
    dtMeshTile const* tile = nullptr;
    dtPoly const* shape = nullptr;
    _terrain.GetNavMesh().getTileAndPolyByRefUnsafe(poly, &tile, &shape);
    for (int i = 0; i < shape->vertCount; ++i)
    {
        float const* from = &tile->verts[shape->verts[i] * 3];
        float const* to = &tile->verts[shape->verts[(i + 1) % shape->vertCount] * 3];
        // The corners go around in one direction, so the ground is always on the same side.
        if ((to[0] - from[0]) * (x - from[2]) - (to[2] - from[2]) * (y - from[0]) < 0.0f)
        {
            return false;
        }
    }

    return true;
}

void WayShaper::SetHeight(WayPoint& place) const
{
    NavPoint ground{};
    if (dtStatusFailed(_query->getPolyHeight(place.poly, place.point.data(), &place.point[1])) &&
        dtStatusSucceed(_query->closestPointOnPoly(place.poly, place.point.data(), ground.data(), nullptr)))
    {
        // Exactly on the border of the poly.
        place.point[1] = ground[1];
    }
}

bool WayShaper::EndsAt(dtPolyRef lastPoly, WayPoint const& place) const
{
    constexpr float MAX_HEIGHT = 1.5f;
    float height = 0.0f;
    return lastPoly == place.poly || (dtStatusSucceed(_query->getPolyHeight(lastPoly, place.point.data(), &height)) &&
                                      std::fabs(height - place.point[1]) < MAX_HEIGHT);
}

bool WayShaper::IsFree(WayPoint const& from, WayPoint const& to) const
{
    std::array<dtPolyRef, MAX_RAY_POLYS> polys{};
    NavPoint wall{};
    float part = 0.0f;
    int count = 0;
    return dtStatusSucceed(_query->raycast(from.poly, from.point.data(), to.point.data(), &_filter, &part, wall.data(),
                                           polys.data(), &count, MAX_RAY_POLYS)) &&
           part >= 1.0f && count && EndsAt(polys[count - 1], to);
}

float WayShaper::GetCost(WayPoint const& from, WayPoint const& to) const
{
    std::array<dtPolyRef, MAX_RAY_POLYS> polys{};
    dtRaycastHit hit{};
    hit.path = polys.data();
    hit.maxPath = MAX_RAY_POLYS;
    bool const isFree = dtStatusSucceed(_query->raycast(from.poly, from.point.data(), to.point.data(), &_filter,
                                                        DT_RAYCAST_USE_COSTS, &hit)) &&
                        hit.t >= 1.0f && hit.pathCount && EndsAt(polys[hit.pathCount - 1], to);
    return isFree ? hit.pathCost : FLT_MAX;
}
