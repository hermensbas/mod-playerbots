/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "EdgeDistance.h"
#include "DetourCommon.h"
#include <cmath>

namespace
{
// The middle of a bot stays this far from a wall or a cliff, in yards.
constexpr float WANTED_DISTANCE = 1.75f;
// Not further than this from the place that the search has found.
constexpr float MAX_MOVE = 2.0f * WANTED_DISTANCE;
// The search puts its points this far above the ground.
constexpr float POINT_HEIGHT = 0.5f;
// Below this, in degrees, the slope of a moved piece does not matter.
constexpr float EASY_SLOPE = 40.0f;

/// How steep is the line between two places, in degrees?
float GetSlope(float const* from, float const* to)
{
    return std::atan2(std::fabs(from[1] - to[1]), std::max(0.01f, dtVdist2D(from, to))) * 180.0f / float(M_PI);
}
}  // namespace

// With a search object of its own: the one of the map is for the thread of that map.
EdgeDistance::EdgeDistance(dtNavMesh const* navMesh) : _query(dtAllocNavMeshQuery(), &dtFreeNavMeshQuery)
{
    constexpr int NODES = 512;
    if (!_query || dtStatusFailed(_query->init(navMesh, NODES)))
    {
        _query.reset();
    }

    _filter.setIncludeFlags(NAV_GROUND | NAV_WATER);
    _filter.setExcludeFlags(NAV_MAGMA | NAV_SLIME | BOT_NAV_GROUND_STEEP);
}

EdgeDistance::Spot EdgeDistance::FindSpot(WorldPosition const& position) const
{
    constexpr float MAX_SIDE = 0.5f;
    constexpr float MAX_RISE = 2.0f;
    float const point[VERTEX_SIZE] = {position.GetPositionY(), position.GetPositionZ(), position.GetPositionX()};
    float const extents[VERTEX_SIZE] = {MAX_SIDE, MAX_RISE, MAX_SIDE};
    Spot spot;
    if (dtStatusFailed(_query->findNearestPoly(point, extents, &_filter, &spot.poly, spot.point.data())) ||
        !spot.poly || dtVdist2D(point, spot.point.data()) > MAX_SIDE || std::fabs(point[1] - spot.point[1]) > MAX_RISE)
    {
        return {};
    }

    return spot;
}

float EdgeDistance::GetDistance(Spot const& spot, std::array<float, VERTEX_SIZE>& away) const
{
    constexpr float RANGE = WANTED_DISTANCE + 0.5f;
    constexpr float ON_THE_EDGE = 0.02f;
    float distance = RANGE;
    float edge[VERTEX_SIZE];
    if (dtStatusFailed(
            _query->findDistanceToWall(spot.poly, spot.point.data(), RANGE, &_filter, &distance, edge, away.data())))
    {
        return RANGE;
    }

    if (distance >= ON_THE_EDGE && std::isfinite(away[0]) && std::isfinite(away[2]))
    {
        return distance;
    }

    // On the edge itself Detour has no direction. The middle of this piece of ground is always away from it.
    dtMeshTile const* tile = nullptr;
    dtPoly const* poly = nullptr;
    if (dtStatusFailed(_query->getAttachedNavMesh()->getTileAndPolyByRef(spot.poly, &tile, &poly)))
    {
        return RANGE;
    }

    float center[VERTEX_SIZE];
    dtCalcPolyCenter(center, poly->verts, poly->vertCount, tile->verts);
    away = {center[0] - spot.point[0], 0.0f, center[2] - spot.point[2]};
    float const length = std::hypot(away[0], away[2]);
    if (length < ON_THE_EDGE)
    {
        return RANGE;
    }

    away[0] /= length;
    away[2] /= length;
    return distance;
}

bool EdgeDistance::Walk(Spot const& from, std::array<float, VERTEX_SIZE> const& direction, float length, Spot& to) const
{
    constexpr int MAX_POLYS = 16;
    float target[VERTEX_SIZE];
    dtVmad(target, from.point.data(), direction.data(), length);
    std::array<dtPolyRef, MAX_POLYS> visited{};
    int count = 0;
    if (dtStatusFailed(_query->moveAlongSurface(from.poly, from.point.data(), target, &_filter, to.point.data(),
                                                visited.data(), &count, MAX_POLYS)) ||
        !count)
    {
        return false;
    }

    to.poly = visited[count - 1];
    return dtStatusSucceed(_query->getPolyHeight(to.poly, to.point.data(), &to.point[1]));
}

EdgeDistance::Spot EdgeDistance::MoveSpot(Spot const& spot) const
{
    constexpr int MAX_STEPS = 4;
    constexpr float SMALL_STEP = 0.1f;
    // Less than this is no gain.
    constexpr float MIN_GAIN = 0.03f;
    Spot best = spot;
    std::array<float, VERTEX_SIZE> away{};
    float distance = GetDistance(best, away);
    bool isBetter = true;
    for (int step = 0; step < MAX_STEPS && isBetter && distance < WANTED_DISTANCE; ++step)
    {
        isBetter = false;
        // Another wall can be on the other side: then a smaller step.
        for (float const part : {1.0f, 0.5f, 0.25f})
        {
            Spot next;
            std::array<float, VERTEX_SIZE> nextAway{};
            if (!Walk(best, away, std::max(SMALL_STEP, (WANTED_DISTANCE - distance) * part), next) ||
                dtVdist2D(next.point.data(), spot.point.data()) > MAX_MOVE)
            {
                continue;
            }

            float const nextDistance = GetDistance(next, nextAway);
            if (nextDistance > distance + MIN_GAIN)
            {
                best = next;
                away = nextAway;
                distance = nextDistance;
                isBetter = true;
                break;
            }
        }
    }

    return best;
}

void EdgeDistance::Smooth(std::vector<Spot> const& before, std::vector<Spot>& after) const
{
    constexpr int ROUNDS = 3;
    // A point may come this much nearer to the edge for it.
    constexpr float MAX_LOSS = 0.2f;
    constexpr float MIN_STEP = 0.05f;
    // Further from the middle than this is a corner.
    constexpr float MAX_STEP = 3.0f;
    auto const isMoved = [&](std::size_t i) { return after[i].point != before[i].point; };
    for (int round = 0; round < ROUNDS; ++round)
    {
        for (std::size_t i = 1; i + 1 < after.size(); ++i)
        {
            Spot const& last = after[i - 1];
            Spot const& next = after[i + 1];
            if (!last.poly || !after[i].poly || !next.poly || (!isMoved(i - 1) && !isMoved(i) && !isMoved(i + 1)))
            {
                continue;
            }

            std::array<float, VERTEX_SIZE> middle = {(last.point[0] + next.point[0]) / 2.0f - after[i].point[0], 0.0f,
                                                     (last.point[2] + next.point[2]) / 2.0f - after[i].point[2]};
            float const length = std::hypot(middle[0], middle[2]);
            if (length < MIN_STEP || length > MAX_STEP)
            {
                continue;
            }

            middle[0] /= length;
            middle[2] /= length;
            Spot smooth;
            std::array<float, VERTEX_SIZE> away{};
            if (Walk(after[i], middle, length / 2.0f, smooth) &&
                dtVdist2D(smooth.point.data(), before[i].point.data()) <= MAX_MOVE &&
                GetDistance(smooth, away) >= std::min(WANTED_DISTANCE, GetDistance(after[i], away)) - MAX_LOSS)
            {
                after[i] = smooth;
            }
        }
    }
}

bool EdgeDistance::IsFree(Spot const& from, Spot const& to, float maxSlope) const
{
    constexpr int MAX_POLYS = 64;
    std::array<dtPolyRef, MAX_POLYS> polys{};
    float normal[VERTEX_SIZE];
    // How much of the line is free: all of it is more than 1.
    float part = 0.0f;
    int count = 0;
    return from.poly && to.poly && GetSlope(from.point.data(), to.point.data()) <= maxSlope &&
           dtStatusSucceed(_query->raycast(from.poly, from.point.data(), to.point.data(), &_filter, &part, normal,
                                           polys.data(), &count, MAX_POLYS)) &&
           part >= 1.0f;
}

void EdgeDistance::MoveAway(std::vector<WorldPosition>& way) const
{
    // The first and the last point are the nodes.
    if (!_query || way.size() < 3)
    {
        return;
    }

    std::vector<Spot> before;
    std::vector<Spot> after;
    for (std::size_t i = 0; i < way.size(); ++i)
    {
        before.push_back(FindSpot(way[i]));
        bool const isNode = i == 0 || i + 1 == way.size();
        after.push_back(isNode || !before[i].poly ? before[i] : MoveSpot(before[i]));
    }

    Smooth(before, after);
    auto const isMoved = [&](std::size_t i) { return after[i].point != before[i].point; };

    // A point that goes back can block the piece before it, so look again until nothing changes.
    for (bool hasChanged = true; hasChanged;)
    {
        hasChanged = false;
        for (std::size_t i = 1; i < way.size(); ++i)
        {
            float const oldSlope = GetSlope(before[i - 1].point.data(), before[i].point.data());
            if ((!isMoved(i - 1) && !isMoved(i)) ||
                IsFree(after[i - 1], after[i], std::max(EASY_SLOPE, oldSlope + 1.0f)))
            {
                continue;
            }

            after[i - 1] = before[i - 1];
            after[i] = before[i];
            hasChanged = true;
        }
    }

    for (std::size_t i = 0; i < way.size(); ++i)
    {
        if (isMoved(i))
        {
            way[i].setX(after[i].point[2]);
            way[i].setY(after[i].point[0]);
            way[i].setZ(after[i].point[1] + POINT_HEIGHT);
        }
    }
}
