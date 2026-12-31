/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_EDGEDISTANCE_H
#define PLAYERBOTS_EDGEDISTANCE_H

#include "BotPathGenerator.h"
#include "TravelMgr.h"
#include <array>
#include <memory>
#include <vector>

/// Keeps a finished way off the walls and the cliffs. A path search takes the shortest line, so it cuts each corner on
/// the edge of the walking map, half a yard from the wall. Not in cmangos.
class EdgeDistance
{
public:
    /// For the ways on this walking map.
    explicit EdgeDistance(dtNavMesh const* navMesh);

    /// Moves the points that are too near to an edge over the ground away from it. On a narrow path or a bridge they go
    /// to the middle. A point stays where it is when the way to the next one would be blocked or steeper.
    void MoveAway(std::vector<WorldPosition>& way) const;

private:
    /// A place on the walking map, in the order of Detour: Y, Z, X.
    struct Spot
    {
        std::array<float, VERTEX_SIZE> point{};
        dtPolyRef poly = 0;
    };

    /// The ground below a point of a way. Without a poly when the point is not on the walking map.
    Spot FindSpot(WorldPosition const& position) const;
    /// How far is the edge of the ground? `away`: the direction that leads from it.
    float GetDistance(Spot const& spot, std::array<float, VERTEX_SIZE>& away) const;
    /// Goes over the ground in this direction. False when there is none.
    bool Walk(Spot const& from, std::array<float, VERTEX_SIZE> const& direction, float length, Spot& to) const;
    /// The spot, as far from the edge as we want, or as there is room.
    Spot MoveSpot(Spot const& spot) const;
    /// Brings the points that moved between their neighbours, or a bot sways from left to right along a wall.
    void Smooth(std::vector<Spot> const& before, std::vector<Spot>& after) const;
    /// Can a bot walk straight on between these, and not steeper than `maxSlope`?
    bool IsFree(Spot const& from, Spot const& to, float maxSlope) const;

    std::unique_ptr<dtNavMeshQuery, decltype(&dtFreeNavMeshQuery)> _query;
    dtQueryFilter _filter;
};

#endif
