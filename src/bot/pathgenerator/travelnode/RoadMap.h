/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ROADMAP_H
#define PLAYERBOTS_ROADMAP_H

#include "NavMarks.h"
#include <unordered_map>
#include <vector>

/// The roads of one map, as points in the middle of them, 2 to 3 yards apart. The walking map knows no roads, so the
/// points come from the ground of the game client.
class RoadMap
{
public:
    /// A point, and where the road goes there: a direction over the ground, one yard long.
    struct Place
    {
        NavPoint point{};
        float directionY = 0.0f;
        float directionX = 0.0f;
    };

    // No search goes further than this, in yards.
    static constexpr float MAX_RANGE = 20.0f;

    /// Works out the directions.
    explicit RoadMap(std::vector<NavPoint> const& points);

    /// All points of the roads.
    [[nodiscard]] std::vector<Place> const& GetPlaces() const { return _places; }
    /// The nearest point within `range` yards to the side, or null without a road.
    [[nodiscard]] Place const* FindNearest(NavPoint const& position, float range) const;
    /// The numbers of all points within `range` yards, in a straight line.
    [[nodiscard]] std::vector<uint32> FindAround(NavPoint const& position, float range) const;

private:
    /// Calls `visit` with the number of each point in the fields around a place.
    template <typename Visit>
    void VisitFields(NavPoint const& position, Visit const& visit) const;
    /// The field of a place.
    static uint64 GetField(float y, float x);
    /// The main direction of the points near this one.
    void FindDirection(Place& place) const;

    std::vector<Place> _places;
    std::unordered_map<uint64, std::vector<uint32>> _fields;
};

#endif
