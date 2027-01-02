/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "MoveShaper.h"
#include "DetourCommon.h"
#include <algorithm>
#include <cmath>

namespace
{
// Each bend goes this far from its wall when there is room, in yards. CalmDown brings it back a little: at the end it
// is about 3 yards away.
constexpr float WANTED_ROOM = 4.0f;
// A curve begins this far before a bend at most, in yards.
constexpr float CURVE_LENGTH = 7.0f;
// A smaller turn needs no curve: the cosine of 20 degrees.
constexpr float STRAIGHT_ENOUGH = 0.94f;
// Points of the way lie this much above the ground.
constexpr float POINT_HEIGHT = 0.5f;
// A larger difference in height is another floor.
constexpr float MAX_FLOOR_DIFFERENCE = 2.5f;
// Two points nearer than this are one.
constexpr float SAME_PLACE = 0.3f;
// Prices are not exact.
constexpr float SAME_PRICE = 1.01f;

/// The distance over the ground.
float GetDistance(NavPoint const& from, NavPoint const& to)
{
    return dtVdist2D(from.data(), to.data());
}

/// A point on the line between two others: 0 is the first one, 1 the second one.
NavPoint Mix(NavPoint const& from, NavPoint const& to, float part)
{
    NavPoint point{};
    dtVlerp(point.data(), from.data(), to.data(), part);
    return point;
}

/// On which side of the line from `from` to `to` is the point? Positive on the one, negative on the other.
float GetSide(NavPoint const& from, NavPoint const& to, NavPoint const& point)
{
    return (to[0] - from[0]) * (point[2] - from[2]) - (to[2] - from[2]) * (point[0] - from[0]);
}

/// The direction away from the wall at a bend, one yard long. A tight line around a corner has the wall on its inside.
/// Nothing when the way goes straight on.
NavPoint GetAwayFromWall(NavPoint const& last, NavPoint const& bend, NavPoint const& next)
{
    float const toLast = GetDistance(bend, last);
    float const toNext = GetDistance(bend, next);
    if (toLast < SAME_PLACE || toNext < SAME_PLACE)
    {
        return {};
    }

    NavPoint away = {(bend[0] - last[0]) / toLast + (bend[0] - next[0]) / toNext, 0.0f,
                     (bend[2] - last[2]) / toLast + (bend[2] - next[2]) / toNext};
    float const length = std::hypot(away[0], away[2]);
    if (length < 0.01f)
    {
        return {};
    }

    return {away[0] / length, 0.0f, away[2] / length};
}
}  // namespace

MoveShaper::MoveShaper(dtNavMesh const& navMesh, dtNavMeshQuery const& query, dtQueryFilter const& filter)
    : _navMesh(navMesh), _query(query), _filter(filter)
{
}

std::vector<NavPoint> MoveShaper::Shape(float const* start, float const* end, std::vector<dtPolyRef> const& polys) const
{
    std::vector<Place> bends = FindBends(start, end, polys);
    if (bends.size() < 2)
    {
        return {};
    }

    bends = MoveOffWalls(bends);
    CalmDown(bends);
    std::vector<NavPoint> points;
    Place last = bends.front();
    points.push_back(last.point);
    for (std::size_t i = 1; i < bends.size(); ++i)
    {
        bool const isLast = i + 1 == bends.size();
        if (isLast || !AddCurve(last, bends[i], bends[i + 1], points))
        {
            AddLine(last, bends[i], points);
            last = bends[i];
        }
    }

    // The ends stay where they are.
    for (std::size_t i = 1; i + 1 < points.size(); ++i)
    {
        points[i][1] += POINT_HEIGHT;
    }

    return points;
}

std::vector<MoveShaper::Place> MoveShaper::FindBends(float const* start, float const* end,
                                                     std::vector<dtPolyRef> const& polys) const
{
    int const maxPoints = static_cast<int>(polys.size()) + 2;
    std::vector<NavPoint> points(maxPoints);
    std::vector<unsigned char> flags(maxPoints);
    std::vector<dtPolyRef> pointPolys(maxPoints);
    int count = 0;
    _query.findStraightPath(start, end, polys.data(), static_cast<int>(polys.size()), points.front().data(),
                            flags.data(), pointPolys.data(), &count, maxPoints);
    std::vector<Place> bends;
    for (int i = 0; i < count; ++i)
    {
        if (flags[i] & DT_STRAIGHTPATH_OFFMESH_CONNECTION)
        {
            return {};
        }

        // The last point has no poly in the answer of Detour.
        bool const isLast = i + 1 == count;
        Place bend = {points[i], isLast ? polys.back() : pointPolys[i]};
        if (!isLast && i > 0)
        {
            // A line that begins exactly at a corner of the map touches the wall at once: go a little into the poly.
            constexpr float INSIDE = 0.1f;
            dtMeshTile const* tile = nullptr;
            dtPoly const* poly = nullptr;
            _navMesh.getTileAndPolyByRefUnsafe(bend.poly, &tile, &poly);
            NavPoint center{};
            dtCalcPolyCenter(center.data(), poly->verts, poly->vertCount, tile->verts);
            float const distance = GetDistance(bend.point, center);
            bend.point = Mix(bend.point, center, distance > 2.0f * INSIDE ? INSIDE / distance : 0.5f);
        }

        SetHeight(bend);
        bends.push_back(bend);
    }

    return bends;
}

std::vector<MoveShaper::Place> MoveShaper::MoveOffWalls(std::vector<Place> const& bends) const
{
    std::vector<Place> moved = {bends.front()};
    for (std::size_t i = 1; i + 1 < bends.size(); ++i)
    {
        Place const& last = moved.back();
        Place const& bend = bends[i];
        Place next = bends[i + 1];
        // Never into water or nearer to enemies, only to have more room.
        float const maxPrice =
            std::max(GetPrice(bend.poly), std::min(GetPrice(last.poly), GetPrice(next.poly))) * SAME_PRICE;
        NavPoint const away = GetAwayFromWall(bends[i - 1].point, bend.point, next.point);
        float const room = GetWantedRoom(bends, i);
        Place place = FindRoom(bend, away, room, maxPrice);
        if (place.poly && (!IsFree(last, place, maxPrice) || !IsFree(place, next, maxPrice)))
        {
            // Something else stands there.
            place = FindRoom(bend, away, room / 2.0f, maxPrice);
            if (place.poly && (!IsFree(last, place, maxPrice) || !IsFree(place, next, maxPrice)))
            {
                place.poly = 0;
            }
        }

        moved.push_back(place.poly ? place : bend);
    }

    moved.push_back(bends.back());
    return moved;
}

float MoveShaper::GetWantedRoom(std::vector<Place> const& bends, std::size_t i)
{
    // Between two walls on both sides of the way: only a part of the distance, or the bot would walk in a zigzag.
    constexpr float PART_OF_DISTANCE = 0.2f;
    auto const turn = [&](std::size_t number)
    { return GetSide(bends[number - 1].point, bends[number].point, bends[number + 1].point); };
    float room = WANTED_ROOM;
    if (i > 1 && turn(i) * turn(i - 1) < 0.0f)
    {
        room = std::min(room, GetDistance(bends[i - 1].point, bends[i].point) * PART_OF_DISTANCE);
    }

    if (i + 2 < bends.size() && turn(i) * turn(i + 1) < 0.0f)
    {
        room = std::min(room, GetDistance(bends[i].point, bends[i + 1].point) * PART_OF_DISTANCE);
    }

    return room;
}

MoveShaper::Place MoveShaper::FindRoom(Place const& bend, NavPoint const& away, float room, float maxPrice) const
{
    // Twice as far: between two walls the middle is the best place.
    constexpr float MIN_ROOM = 0.2f;
    NavPoint const target = {bend.point[0] + away[0] * room * 2.0f, bend.point[1],
                             bend.point[2] + away[2] * room * 2.0f};
    Line line;
    float part = 0.0f;
    NavPoint wall{};
    if (dtStatusFailed(_query.raycast(bend.poly, bend.point.data(), target.data(), &_filter, &part, wall.data(),
                                      line.polys.data(), &line.count, Line::MAX_POLYS)))
    {
        return {};
    }

    float const distance = std::min(room, std::min(part, 1.0f) * room);
    Place place;
    place.point = {bend.point[0] + away[0] * distance, bend.point[1], bend.point[2] + away[2] * distance};
    for (int i = 0; i < line.count && distance > MIN_ROOM; ++i)
    {
        if (GetPrice(line.polys[i]) > maxPrice)
        {
            return {};
        }

        if (dtStatusSucceed(_query.getPolyHeight(line.polys[i], place.point.data(), &place.point[1])))
        {
            place.poly = line.polys[i];
            return place;
        }
    }

    return {};
}

void MoveShaper::CalmDown(std::vector<Place>& bends) const
{
    // A bend this near to the line between its neighbours is not needed.
    constexpr float MAX_BESIDE_LINE = 0.7f;
    for (std::size_t i = 1; i + 1 < bends.size();)
    {
        Place next = bends[i + 1];
        float const length = GetDistance(bends[i - 1].point, next.point);
        float const beside =
            std::fabs(GetSide(bends[i - 1].point, next.point, bends[i].point)) / std::max(length, SAME_PLACE);
        float const maxPrice = std::max(GetPrice(bends[i - 1].poly), GetPrice(bends[i].poly)) * SAME_PRICE;
        if (beside < MAX_BESIDE_LINE && IsFree(bends[i - 1], next, maxPrice))
        {
            bends.erase(bends.begin() + i);
        }
        else
        {
            ++i;
        }
    }

    // How much of the distance to that line the others go, in yards at most one.
    constexpr float PART = 0.4f;
    constexpr float MAX_MOVE = 1.0f;
    for (std::size_t i = 1; i + 1 < bends.size(); ++i)
    {
        Place const& last = bends[i - 1];
        Place next = bends[i + 1];
        float const toLast = GetDistance(last.point, bends[i].point);
        float const toNext = GetDistance(bends[i].point, next.point);
        NavPoint const middle = Mix(last.point, next.point, toLast / std::max(toLast + toNext, SAME_PLACE));
        float const distance = GetDistance(bends[i].point, middle);
        if (distance < SAME_PLACE)
        {
            continue;
        }

        Place place = {Mix(bends[i].point, middle, std::min(PART, MAX_MOVE / distance)), 0};
        float const price = GetPrice(bends[i].poly);
        if (IsFree(bends[i], place, price * SAME_PRICE) &&
            IsFree(last, place, std::max(price, GetPrice(last.poly)) * SAME_PRICE) &&
            IsFree(place, next, std::max(price, GetPrice(next.poly)) * SAME_PRICE))
        {
            bends[i] = place;
        }
    }
}

bool MoveShaper::AddCurve(Place& last, Place const& bend, Place const& next, std::vector<NavPoint>& points) const
{
    float const toLast = GetDistance(bend.point, last.point);
    float const toNext = GetDistance(bend.point, next.point);
    if (toLast < 2.0f * SAME_PLACE || toNext < 2.0f * SAME_PLACE)
    {
        return false;
    }

    float const straight = ((bend.point[0] - last.point[0]) * (next.point[0] - bend.point[0]) +
                            (bend.point[2] - last.point[2]) * (next.point[2] - bend.point[2])) /
                           (toLast * toNext);
    if (straight > STRAIGHT_ENOUGH)
    {
        return false;
    }

    // More points for a sharp turn.
    constexpr float SHARP = 0.5f;
    int const steps = straight < SHARP ? 4 : 2;
    for (float length = CURVE_LENGTH; length > 1.0f; length /= 2.0f)
    {
        NavPoint const from = Mix(bend.point, last.point, std::min(length / toLast, 0.6f));
        NavPoint const to = Mix(bend.point, next.point, std::min(length / toNext, 0.45f));
        Place first = {from, 0};
        Line line;
        if (!IsFree(last, first, line))
        {
            continue;
        }

        std::vector<NavPoint> curve;
        Place place = first;
        bool isFree = true;
        for (int i = 1; isFree && i <= steps; ++i)
        {
            // A curve that touches both lines at its ends (Bezier).
            float const part = static_cast<float>(i) / static_cast<float>(steps);
            Place step = {Mix(Mix(from, bend.point, part), Mix(bend.point, to, part), part), 0};
            Line stepLine;
            isFree = IsFree(place, step, stepLine);
            curve.push_back(step.point);
            place = step;
        }

        if (isFree)
        {
            AddHeights(last, first, line, points);
            points.push_back(first.point);
            points.insert(points.end(), curve.begin(), curve.end());
            last = place;
            return true;
        }
    }

    return false;
}

void MoveShaper::AddLine(Place const& from, Place const& to, std::vector<NavPoint>& points) const
{
    constexpr int MAX_STEPS = 64;
    constexpr int MAX_VISITED = 16;
    constexpr float STEP = 4.0f;
    Place place = from;
    for (int i = 0; i < MAX_STEPS; ++i)
    {
        Line line;
        Place end = to;
        if (IsFree(place, end, line))
        {
            AddHeights(place, to, line, points);
            break;
        }

        float const distance = GetDistance(place.point, to.point);
        if (distance < STEP)
        {
            break;
        }

        NavPoint const target = Mix(place.point, to.point, STEP / distance);
        std::array<dtPolyRef, MAX_VISITED> visited{};
        int count = 0;
        Place next;
        if (dtStatusFailed(_query.moveAlongSurface(place.poly, place.point.data(), target.data(), &_filter,
                                                   next.point.data(), visited.data(), &count, MAX_VISITED)) ||
            !count || GetDistance(place.point, next.point) < SAME_PLACE)
        {
            break;
        }

        next.poly = visited[count - 1];
        SetHeight(next);
        points.push_back(next.point);
        place = next;
    }

    points.push_back(to.point);
}

void MoveShaper::AddHeights(Place const& from, Place const& to, Line const& line, std::vector<NavPoint>& points) const
{
    // Look at the ground this often, in yards.
    constexpr float STEP = 4.0f;
    // A line may be this far above or below the ground.
    constexpr float MAX_OFF_GROUND = 0.4f;
    // Above 11.2 yards the way counts as broken (TravelPath::MAX_HOP_SQ).
    constexpr float MAX_POINT_DISTANCE = 10.0f;
    float const length = GetDistance(from.point, to.point);
    int const steps = static_cast<int>(length / STEP);
    NavPoint kept = from.point;
    NavPoint last = from.point;
    int poly = 0;
    for (int i = 1; i <= steps + 1; ++i)
    {
        bool const isEnd = i > steps;
        NavPoint point = isEnd ? to.point : Mix(from.point, to.point, static_cast<float>(i) * STEP / length);
        for (int j = poly; !isEnd && j < line.count; ++j)
        {
            if (dtStatusSucceed(_query.getPolyHeight(line.polys[j], point.data(), &point[1])))
            {
                poly = j;
                break;
            }
        }

        // The last point stays when a line past it would leave the ground.
        float const toPoint = GetDistance(kept, point);
        float const toLast = GetDistance(kept, last);
        float const height = kept[1] + (point[1] - kept[1]) * toLast / std::max(toPoint, SAME_PLACE);
        if (toLast > SAME_PLACE &&
            (dtVdist(kept.data(), point.data()) > MAX_POINT_DISTANCE || std::fabs(height - last[1]) > MAX_OFF_GROUND))
        {
            points.push_back(last);
            kept = last;
        }

        last = point;
    }
}

bool MoveShaper::IsFree(Place const& from, Place& to, Line& line) const
{
    float part = 0.0f;
    NavPoint wall{};
    if (!from.poly ||
        dtStatusFailed(_query.raycast(from.poly, from.point.data(), to.point.data(), &_filter, &part, wall.data(),
                                      line.polys.data(), &line.count, Line::MAX_POLYS)) ||
        part < 1.0f || !line.count)
    {
        return false;
    }

    float height = 0.0f;
    dtPolyRef const poly = line.polys[line.count - 1];
    if (dtStatusFailed(_query.getPolyHeight(poly, to.point.data(), &height)) ||
        std::fabs(height - to.point[1]) > MAX_FLOOR_DIFFERENCE)
    {
        return false;
    }

    to = {{to.point[0], height, to.point[2]}, poly};
    return true;
}

bool MoveShaper::IsFree(Place const& from, Place& to, float maxPrice) const
{
    Line line;
    return IsFree(from, to, line) && std::all_of(line.polys.begin(), line.polys.begin() + line.count,
                                                 [&](dtPolyRef poly) { return GetPrice(poly) <= maxPrice; });
}

float MoveShaper::GetPrice(dtPolyRef poly) const
{
    unsigned char area = 0;
    _navMesh.getPolyArea(poly, &area);
    return _filter.getAreaCost(area);
}

void MoveShaper::SetHeight(Place& place) const
{
    NavPoint ground{};
    if (dtStatusFailed(_query.getPolyHeight(place.poly, place.point.data(), &place.point[1])) &&
        dtStatusSucceed(_query.closestPointOnPoly(place.poly, place.point.data(), ground.data(), nullptr)))
    {
        // Exactly on the border of the poly.
        place.point[1] = ground[1];
    }
}
