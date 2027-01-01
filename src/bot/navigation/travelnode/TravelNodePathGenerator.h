/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TRAVELNODEPATHGENERATOR_H
#define PLAYERBOTS_TRAVELNODEPATHGENERATOR_H

#include "DetourNavMeshQuery.h"
#include "GroundSearch.h"
#include "NavMarks.h"
#include <memory>
#include <vector>

class TravelNodeTerrain;

/// Searches the ways between the travel nodes. They are made one time and then many bots walk them, so this search may
/// take long: it finds the best way, and not only the next part of one. Bots have their own, fast search
/// (BotPathGenerator). One object for each thread.
class TravelNodePathGenerator
{
public:
    /// For the ways on this ground. `net`: the same ground, with its marks.
    TravelNodePathGenerator(TravelNodeTerrain const& terrain, GroundNet const& net);

    /// The way to each goal that costs the least. Empty when there is none without ground that is too steep.
    [[nodiscard]] std::vector<std::vector<WayPoint>> FindWays(NavPoint const& start,
                                                              std::vector<NavPoint> const& goals);
    /// Can only another kind of search find a way here? Yes when a node is not on the ground (in the sea), or when
    /// there is a gap in the ground near them. When the ground hangs together, FindWays has looked at all of it.
    [[nodiscard]] bool CanHaveOtherWay(NavPoint const& start, NavPoint const& goal) const;
    /// Does a way of another search go over ground that is too steep for a player?
    [[nodiscard]] bool IsTooSteep(std::vector<NavPoint> const& points) const;
    /// What a way of this search costs: its yards, times the price of the ground.
    [[nodiscard]] float GetPrice(std::vector<WayPoint> const& way) const;
    /// The same for a way of another search.
    [[nodiscard]] float GetPrice(std::vector<NavPoint> const& points) const;

private:
    /// Calls `visit` with the area and the length of each small piece of a way.
    template <typename Visit>
    void VisitPieces(std::vector<NavPoint> const& points, Visit const& visit) const;
    /// The ground at a node. Without a poly when the node does not stand on it.
    [[nodiscard]] WayPoint FindGround(NavPoint const& node) const;
    /// The pieces of ground around a node that do not hang together, by their numbers in the net.
    [[nodiscard]] std::vector<uint32> FindIslandsAround(NavPoint const& node) const;
    /// The points of a way over these polys.
    [[nodiscard]] std::vector<WayPoint> MakeWay(WayPoint const& start, WayPoint const& goal,
                                                GroundSearch::Polys const& polys) const;
    /// How many yards of the way are too steep for a player?
    [[nodiscard]] float GetSteepLength(std::vector<WayPoint> const& way) const;

    TravelNodeTerrain const& _terrain;
    GroundNet const& _net;
    GroundSearch _search;
    std::unique_ptr<dtNavMeshQuery, decltype(&dtFreeNavMeshQuery)> _query;
    dtQueryFilter _filter;
};

#endif
