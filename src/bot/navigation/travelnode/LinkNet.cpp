/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "LinkNet.h"
#include <algorithm>
#include <cfloat>
#include <functional>
#include <queue>
#include <utility>

namespace
{
// A way over other nodes may cost so much more than the link. cmangos: 1.1, and it counts yards. With 1.2 there are as
// many links as it makes, although nearly all nodes have a way to each other here.
constexpr float MAX_DETOUR = 1.2f;
}  // namespace

std::size_t LinkNet::AddNode(bool canPass)
{
    _nodes.push_back({canPass, {}});
    return _nodes.size() - 1;
}

std::size_t LinkNet::AddLink(std::size_t first, std::size_t second, float price, bool isOneWay)
{
    std::size_t const number = _links.size();
    _links.push_back({first, second, price, isOneWay});
    _nodes[first].links.push_back(number);
    _nodes[second].links.push_back(number);
    return number;
}

std::vector<std::size_t> LinkNet::RemoveUseless(std::size_t first)
{
    // The most expensive one first: then the short links that take its place are still there.
    std::vector<std::size_t> order;
    for (std::size_t i = first; i < _links.size(); ++i)
    {
        order.push_back(i);
    }

    std::ranges::stable_sort(order, std::greater<>(), [this](std::size_t number) { return _links[number].price; });
    std::vector<std::size_t> useless;
    for (std::size_t const number : order)
    {
        Link const& link = _links[number];
        // One that goes both ways is only useless when there is another way there and another way back.
        if (HasOtherWay(link, link.first, link.second) && (link.isOneWay || HasOtherWay(link, link.second, link.first)))
        {
            std::erase(_nodes[link.first].links, number);
            std::erase(_nodes[link.second].links, number);
            useless.push_back(number);
        }
    }

    return useless;
}

// The search of Dijkstra, but only as far as it makes sense.
bool LinkNet::HasOtherWay(Link const& link, std::size_t from, std::size_t to) const
{
    using Entry = std::pair<float, std::size_t>;
    std::vector<float> prices(_nodes.size(), FLT_MAX);
    std::priority_queue<Entry, std::vector<Entry>, std::greater<>> open;
    prices[from] = 0.0f;
    open.emplace(0.0f, from);
    while (!open.empty())
    {
        auto const [price, number] = open.top();
        open.pop();
        if (number == to)
        {
            return true;
        }

        if (price > prices[number] || (number != from && !_nodes[number].canPass))
        {
            continue;
        }

        for (std::size_t const i : _nodes[number].links)
        {
            Link const& next = _links[i];
            std::size_t const other = next.first == number ? next.second : next.first;
            float const total = price + next.price;
            bool const canGo = &next != &link && (!next.isOneWay || next.first == number);
            if (canGo && total < link.price * MAX_DETOUR && total < prices[other])
            {
                prices[other] = total;
                open.emplace(total, other);
            }
        }
    }

    return false;
}
