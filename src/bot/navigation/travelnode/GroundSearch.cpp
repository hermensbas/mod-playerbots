/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GroundSearch.h"
#include "DetourCommon.h"
#include <algorithm>
#include <functional>

namespace
{
// A yard of steep ground costs as much as 500 yards of open ground, when a way must go around it.
constexpr float STEEP_PRICE_TO_AVOID = 1000.0f;
}  // namespace

GroundSearch::GroundSearch(GroundNet const& net) : _net(net) {}

std::vector<GroundSearch::Polys> GroundSearch::FindWays(WayPoint const& start, std::vector<WayPoint> const& goals,
                                                        float maxSteep)
{
    _maxSteep = maxSteep;
    _goals = goals;
    _goalsOfPolys.clear();
    for (uint32 i = 0; i < goals.size(); ++i)
    {
        // For a goal without a connection the search would look at the whole continent.
        if (goals[i].poly && _net.IsConnected(start.poly, goals[i].poly))
        {
            _goalsOfPolys.emplace(_net.GetNumber(goals[i].poly), i);
        }
    }

    std::size_t missing = _goalsOfPolys.size();
    if (!missing)
    {
        return std::vector<Polys>(goals.size());
    }

    uint32 const borderCount = _net.GetBorderCount();
    _prices.assign(borderCount + goals.size(), std::numeric_limits<float>::max());
    _states.resize(borderCount + goals.size());
    // A goal that this search does not reach has no way from the last one.
    std::fill(_states.begin() + borderCount, _states.end(), State());
    _open.clear();
    Enter(_net.GetNumber(start.poly), start.point, GroundNet::NONE);
    while (missing && !_open.empty())
    {
        auto const [price, number] = TakeNext();
        if (price > _prices[number])
        {
            // A cheaper way came later.
            continue;
        }

        if (number >= borderCount)
        {
            --missing;
            continue;
        }

        GroundNet::Border const& border = _net.GetBorder(number);
        Enter(border.polys[border.polys[0] == _states[number].over ? 1 : 0], border.middle, number);
    }

    std::vector<Polys> ways;
    for (uint32 i = 0; i < goals.size(); ++i)
    {
        ways.push_back(GetPolys(i));
    }

    return ways;
}

void GroundSearch::Enter(uint32 poly, NavPoint const& place, uint32 border)
{
    GroundNet::Poly const& ground = _net.GetPoly(poly);
    bool const isToAvoid = ground.isSteep && _maxSteep < std::numeric_limits<float>::max();
    float const yardPrice = isToAvoid ? STEEP_PRICE_TO_AVOID : ground.price;
    float const price = border == GroundNet::NONE ? 0.0f : _prices[border];
    float const steep = border == GroundNet::NONE ? 0.0f : _states[border].steep;
    auto const reach = [&](uint32 number, NavPoint const& next)
    {
        float const yards = dtVdist(place.data(), next.data());
        Reach(number, price + yards * yardPrice, {steep + (ground.isSteep ? yards : 0.0f), border, poly});
    };
    for (uint32 const next : _net.GetBordersOf(poly))
    {
        if (next != border)
        {
            reach(next, _net.GetBorder(next).middle);
        }
    }

    auto const [first, last] = _goalsOfPolys.equal_range(poly);
    for (auto goal = first; goal != last; ++goal)
    {
        reach(_net.GetBorderCount() + goal->second, _goals[goal->second].point);
    }
}

void GroundSearch::Reach(uint32 number, float price, State const& state)
{
    if (price < _prices[number] && state.steep <= _maxSteep)
    {
        _prices[number] = price;
        _states[number] = state;
        _open.emplace_back(price, number);
        std::ranges::push_heap(_open, std::greater<>());
    }
}

std::pair<float, uint32> GroundSearch::TakeNext()
{
    std::ranges::pop_heap(_open, std::greater<>());
    std::pair<float, uint32> const next = _open.back();
    _open.pop_back();
    return next;
}

GroundSearch::Polys GroundSearch::GetPolys(uint32 goal) const
{
    Polys polys;
    State state = _states[_net.GetBorderCount() + goal];
    while (state.over != GroundNet::NONE)
    {
        polys.push_back(_net.GetRef(state.over));
        state = state.last == GroundNet::NONE ? State() : _states[state.last];
    }

    std::ranges::reverse(polys);
    return polys;
}
