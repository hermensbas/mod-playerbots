/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WAYSHAPER_H
#define PLAYERBOTS_WAYSHAPER_H

#include "RoadMap.h"
#include "TravelNodePathGenerator.h"
#include <memory>
#include <vector>

/// Turns a way from a search into one that a human would walk. A search goes in straight lines from corner to corner,
/// and cuts each of them on the edge. This one stays in the middle of a road, turns in curves, and keeps off the walls.
/// One object for each thread.
class WayShaper
{
public:
    // Yards between two points of a finished way. Farther apart they count as a gap in the way
    // (TravelPath::MAX_HOP_SQ), and a bot ends its step there. The ends of a way still move to their nodes, so there is
    // some room left.
    static constexpr float MAX_POINT_DISTANCE = 10.0f;

    /// For the ways on this ground.
    WayShaper(TravelNodeTerrain const& terrain, RoadMap const& roads);

    /// The points of the way, half a yard above the ground, as the other searches give them.
    [[nodiscard]] std::vector<NavPoint> Shape(std::vector<WayPoint> const& way);

private:
    /// A point of the way while it moves.
    struct Step
    {
        WayPoint place;
        // How far the next wall is, in yards, and how much it pushes the point away.
        float room = 0.0f;
        float pushY = 0.0f;
        float pushX = 0.0f;
        RoadMap::Place const* road = nullptr;
    };

    /// The points of the finished way. Those on a straight line stay out: each one costs memory on the server, and a
    /// bot walks the same way without them.
    [[nodiscard]] std::vector<NavPoint> GetPoints();
    /// Do all points between these two lie on a straight line, and is that line free?
    [[nodiscard]] bool IsStraight(std::size_t first, std::size_t last) const;
    /// Only the corners that the way needs: a straight line must be free, and not more expensive.
    [[nodiscard]] std::vector<WayPoint> FindCorners(std::vector<WayPoint> const& way) const;
    /// Puts points on the lines between the corners.
    void SetSteps(std::vector<WayPoint> const& corners);
    /// Looks for the walls and the road around a point.
    void LookAround(Step& step) const;
    /// Moves each point between its neighbours, to the road and away from the walls.
    void Smooth();
    /// Where a point wants to go: a distance over the ground.
    [[nodiscard]] NavPoint GetPull(std::size_t number) const;
    /// Moves a point. Not when something would be between it and a neighbour.
    /// @return false when it stays where it is
    bool MoveStep(std::size_t number, float y, float x);
    /// The search went past a lamp post on the wrong side: takes the middle of the road there when that is free.
    void TakeMiddleOfRoad();
    /// The place in the middle of the road next to a point, and how far that is. Without a road the distance is huge.
    [[nodiscard]] WayPoint FindMiddleOfRoad(WayPoint const& place, float& distance) const;

    /// The distance to the next wall, `LOOK_RANGE` at most. `away`: the direction that leads from it.
    [[nodiscard]] float GetRoom(WayPoint const& place, NavPoint& away) const;
    /// Goes over the ground, along the walls.
    /// @return false when there is no ground
    bool Walk(WayPoint& place, float y, float x) const;
    /// Is this place on that poly, seen from above?
    [[nodiscard]] bool IsInside(dtPolyRef poly, float y, float x) const;
    /// Puts a point on the ground again.
    void SetHeight(WayPoint& place) const;
    /// Can one walk straight on between these?
    [[nodiscard]] bool IsFree(WayPoint const& from, WayPoint const& to) const;
    /// What the straight line costs, or a huge number when it is not free.
    [[nodiscard]] float GetCost(WayPoint const& from, WayPoint const& to) const;
    /// Does this line end at the place, and not on another floor?
    [[nodiscard]] bool EndsAt(dtPolyRef lastPoly, WayPoint const& place) const;

    TravelNodeTerrain const& _terrain;
    RoadMap const& _roads;
    std::unique_ptr<dtNavMeshQuery, decltype(&dtFreeNavMeshQuery)> _query;
    dtQueryFilter _filter;
    std::vector<Step> _steps;
};

#endif
