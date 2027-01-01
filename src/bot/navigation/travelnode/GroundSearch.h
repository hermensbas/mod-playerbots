/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GROUNDSEARCH_H
#define PLAYERBOTS_GROUNDSEARCH_H

#include "GroundNet.h"
#include <limits>
#include <unordered_map>
#include <utility>
#include <vector>

/// A place of a way, with the poly that it stands on.
struct WayPoint
{
    NavPoint point{};
    dtPolyRef poly = 0;
};

/// Searches the cheapest ways from one place to many others, all at once (Dijkstra). A node has about 40 others around
/// it: one search for each of them would look at the same ground again and again. One object for each thread.
class GroundSearch
{
public:
    /// The polys of a way, from the start to the goal.
    using Polys = std::vector<dtPolyRef>;

    /// For the ways over this net.
    explicit GroundSearch(GroundNet const& net);

    /// The way to each goal. Empty when there is none, or when the goal has no poly. `maxSteep`: no way goes over more
    /// ground that is too steep, in yards, and it goes around that ground wherever it can. Without it, steep ground is
    /// only expensive.
    std::vector<Polys> FindWays(WayPoint const& start, std::vector<WayPoint> const& goals,
                                float maxSteep = std::numeric_limits<float>::max());

private:
    /// The best way to a border or to a goal until now. Its price is in `_prices`: a search mostly asks for that.
    struct State
    {
        // Yards of it that are too steep.
        float steep = 0.0f;
        // The border before this one.
        uint32 last = GroundNet::NONE;
        // The poly between the two.
        uint32 over = GroundNet::NONE;
    };

    /// From a border, or from the start, to all borders and goals of the next poly.
    void Enter(uint32 poly, NavPoint const& place, uint32 border);
    /// Remembers a way when it is the best one until now.
    void Reach(uint32 number, float price, State const& state);
    /// Takes the cheapest one out of the open ones.
    std::pair<float, uint32> TakeNext();
    /// The polys on the way to a goal.
    [[nodiscard]] Polys GetPolys(uint32 goal) const;

    GroundNet const& _net;
    // First of all borders, then of all goals.
    std::vector<float> _prices;
    std::vector<State> _states;
    // The price, and the number in `_states`. The cheapest one is the first.
    std::vector<std::pair<float, uint32>> _open;
    std::vector<WayPoint> _goals;
    std::unordered_multimap<uint32, uint32> _goalsOfPolys;
    float _maxSteep = 0.0f;
};

#endif
