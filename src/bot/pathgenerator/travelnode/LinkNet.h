/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LINKNET_H
#define PLAYERBOTS_LINKNET_H

#include <cstddef>
#include <vector>

/// The links on foot of one continent as a net, to find the ones that nobody needs: nearly every node has a way to all
/// nodes around it, and most of those only lie next to others. It counts the price of a way and not its length. So a
/// straight way on a road stays, also when one over a node in the grass beside it is as short.
class LinkNet
{
public:
    /// Gives the number of the new node. `canPass`: may a journey go on from there?
    std::size_t AddNode(bool canPass);
    /// Gives the number of the new link. `isOneWay`: only from the first node to the second one.
    std::size_t AddLink(std::size_t first, std::size_t second, float price, bool isOneWay);
    /// The numbers of all links that are no use. After this, those are gone from the net. Links with a number below
    /// `first` always stay.
    std::vector<std::size_t> RemoveUseless(std::size_t first);

private:
    /// A link, and which two nodes it connects.
    struct Link
    {
        std::size_t first;
        std::size_t second;
        float price;
        bool isOneWay;
    };

    /// A node, with the numbers of its links.
    struct Node
    {
        bool canPass;
        std::vector<std::size_t> links;
    };

    /// Is there a way from one end of this link to the other one over other nodes that is nearly as cheap?
    [[nodiscard]] bool HasOtherWay(Link const& link, std::size_t from, std::size_t to) const;

    std::vector<Node> _nodes;
    std::vector<Link> _links;
};

#endif
