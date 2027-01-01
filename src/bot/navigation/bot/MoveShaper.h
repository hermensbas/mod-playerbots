/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_MOVESHAPER_H
#define PLAYERBOTS_MOVESHAPER_H

#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include "NavMarks.h"
#include <array>
#include <vector>

/// Turns the polys of a search into the points of a walk. A search takes the shortest line, so it touches each wall and
/// turns sharp at its corner. A human leaves some room, and walks around it in a curve. It only moves the bends of the
/// way, and that is faster than many small steps along the ground. Not in cmangos.
class MoveShaper
{
public:
    /// For the ways on this ground. `filter`: where a way may go, and what a yard costs.
    MoveShaper(dtNavMesh const& navMesh, dtNavMeshQuery const& query, dtQueryFilter const& filter);

    /// The points from `start` to `end` over these polys, in the order of Detour and a little above the ground. Empty
    /// when it cannot do it, for example over a jump.
    [[nodiscard]] std::vector<NavPoint> Shape(float const* start, float const* end,
                                              std::vector<dtPolyRef> const& polys) const;

private:
    /// A place of the way, with the poly that it stands on.
    struct Place
    {
        NavPoint point{};
        dtPolyRef poly = 0;
    };

    /// What lies under a straight line.
    struct Line
    {
        static constexpr int MAX_POLYS = 128;
        // Not set to zero: that takes longer than to look at the line.
        std::array<dtPolyRef, MAX_POLYS> polys;
        int count = 0;
    };

    /// The corners of the shortest line over these polys.
    [[nodiscard]] std::vector<Place> FindBends(float const* start, float const* end,
                                               std::vector<dtPolyRef> const& polys) const;
    /// Moves each bend away from the wall that it touches.
    [[nodiscard]] std::vector<Place> MoveOffWalls(std::vector<Place> const& bends) const;
    /// How far bend number `i` should go from its wall.
    [[nodiscard]] static float GetWantedRoom(std::vector<Place> const& bends, std::size_t i);
    /// A place up to `room` yards from the wall, or in the middle when there is less room. `away`: where to go.
    [[nodiscard]] Place FindRoom(Place const& bend, NavPoint const& away, float room, float maxPrice) const;
    /// Takes bends out that the way does not need, and moves the others a part of the way between their neighbours.
    void CalmDown(std::vector<Place>& bends) const;
    /// Walks around a bend in a curve, from the last point of the way to the line behind the bend.
    /// @return false when something is in the way
    bool AddCurve(Place& last, Place const& bend, Place const& next, std::vector<NavPoint>& points) const;
    /// Goes straight to a place. When that is not free: over the ground, along the walls.
    void AddLine(Place const& from, Place const& to, std::vector<NavPoint>& points) const;
    /// Adds the points that a straight line needs to stay on the ground.
    void AddHeights(Place const& from, Place const& to, Line const& line, std::vector<NavPoint>& points) const;

    /// Can one walk straight on between these, over the same floor? Puts `to` on the ground.
    bool IsFree(Place const& from, Place& to, Line& line) const;
    /// The same, and no yard of it costs more than this.
    bool IsFree(Place const& from, Place& to, float maxPrice) const;
    /// What a yard costs on this poly.
    [[nodiscard]] float GetPrice(dtPolyRef poly) const;
    /// Puts a place on the ground of its poly.
    void SetHeight(Place& place) const;

    dtNavMesh const& _navMesh;
    dtNavMeshQuery const& _query;
    dtQueryFilter const& _filter;
};

#endif
