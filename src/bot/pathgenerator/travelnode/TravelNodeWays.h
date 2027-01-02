/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TRAVELNODEWAYS_H
#define PLAYERBOTS_TRAVELNODEWAYS_H

#include "GroundNet.h"
#include "RoadMap.h"
#include "TravelMgr.h"
#include "TravelNodePathGenerator.h"
#include "TravelNodeTerrain.h"
#include <map>
#include <memory>
#include <utility>
#include <vector>

class TravelNode;
struct CreatureData;

/// All ways on foot between the travel nodes of one continent, while the server makes them. It knows the roads and the
/// enemies of the continent. The same way goes there and back.
class TravelNodeWays
{
public:
    /// Two nodes, the order does not matter.
    using NodePair = std::pair<TravelNode*, TravelNode*>;

    /// Reads the roads and the enemies. Null for a dungeon, raid or battleground: those have no roads, and there the
    /// search of the bots makes the ways.
    static std::unique_ptr<TravelNodeWays> Create(uint32 mapId);
    /// Would this creature attack a player of both sides? One with a service for players never counts.
    static bool IsEnemyOfAll(CreatureData const& creature);

    /// Use Create.
    TravelNodeWays(dtNavMesh& navMesh, std::vector<NavPoint> const& roads, std::vector<NavPoint> const& enemies);

    /// Searches all these ways, on `threads` threads at the same time.
    void SearchAll(std::vector<NodePair> const& pairs, uint32 threads);
    /// The way as the search gives it, or empty when there is none.
    [[nodiscard]] std::vector<WorldPosition> GetWay(TravelNode* from, TravelNode* to);
    /// Is there a way?
    [[nodiscard]] bool HasWay(TravelNode* from, TravelNode* to);
    /// Gives all these ways the shape of a walk, on `threads` threads at the same time. Only for the links that stay.
    void ShapeAll(std::vector<NodePair> const& pairs, uint32 threads);
    /// The same way as a human would walk it.
    [[nodiscard]] std::vector<WorldPosition> GetShapedWay(TravelNode* from, TravelNode* to);
    /// Can only the search of the bots find a way here, for example through the sea?
    [[nodiscard]] bool CanHaveOtherWay(TravelNode* from, TravelNode* to) const;
    /// Does this way go over ground that is too steep for a player?
    [[nodiscard]] bool IsTooSteep(std::vector<WorldPosition> const& way) const;
    /// What the way of a link costs: its yards, times the price of the ground. `way`: the one of the link, when it was
    /// there before, or when the search of the bots made it.
    [[nodiscard]] float GetPrice(TravelNode* from, TravelNode* to, std::vector<WorldPosition> const& way) const;

private:
    /// The pair with its nodes in a fixed order: the same way goes there and back.
    [[nodiscard]] static NodePair MakePair(TravelNode* from, TravelNode* to);
    /// All different pairs, sorted by their first node.
    [[nodiscard]] static std::vector<NodePair> SortPairs(std::vector<NodePair> const& pairs);
    /// Searches it when that was not done yet. From the first node of the pair to the second one.
    std::vector<WayPoint> const& FindWay(NodePair const& pair);
    /// From the order of Detour to places in the world. The ends are the nodes.
    [[nodiscard]] static std::vector<WorldPosition> ToWorld(std::vector<NavPoint> const& points, NodePair const& pair,
                                                            TravelNode const* from);

    RoadMap _roads;
    TravelNodeTerrain _terrain;
    GroundNet _net;
    TravelNodePathGenerator _generator;
    std::map<NodePair, std::vector<WayPoint>> _ways;
    std::map<NodePair, std::vector<NavPoint>> _shapedWays;
};

#endif
