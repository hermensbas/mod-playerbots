/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TRAVELNODE_H
#define PLAYERBOTS_TRAVELNODE_H

#include "G3D/Vector3.h"
#include "PlayerbotsDatabase.h"
#include "TravelMgr.h"
#include <algorithm>
#include <map>
#include <memory>
#include <set>
#include <shared_mutex>
#include <unordered_set>
#include <utility>
#include <vector>

class PlayerbotAI;
class TravelNodeWays;

// THEORY
//
//  Pathfinding uses the detour recast navmesh engine for mob, npc, and bot movement.
//  Because mobs and npc movement is based on following a player or a set path the PathGenerator is limited to 296y.
//  This means that when trying to find a path from A to B distances beyond 296y will be a best guess often moving in a
//  straight path. Bots would get stuck moving from Northshire to Stormwind because there is no 296y path that doesn't
//  go (initially) the wrong direction.
//
//  To remedy this limitation without altering the PathGenerator limits too much this node system was introduced.
//
//   <S> ---> [N1] ---> [N2] ---> [N3] ---> <E>
//
//  Bot at <S> wants to move to <E>
//  [N1],[N2],[N3] are predefined nodes for which we know we can move from [N1] to [N2] and from [N2] to [N3] but not
//  from [N1] to [N3]. If we can move from [S] to [N1] and from [N3] to [E] we have a complete route to travel.
//
//  Terminology:
//  Node:  A location on a map for which we know bots are likely to want to travel to or need to travel past to reach
//         other nodes. Stored in DB table `playerbots_travelnode`.
//  Link:  The connection between two nodes. A link signifies that the bot can travel from one node to another.
//         A link is one-directional. Stored in `playerbots_travelnode_link`.
//  Path:  The waypoint path returned by the standard PathGenerator to move from one node (or position) to another.
//         A path can be incomplete or empty which means there is no link. Stored in `playerbots_travelnode_path`.
//  Route: The list of nodes that give the shortest route from a node to a distant node. Routes are calculated using
//         a standard A* search based on links.
//
//  Edge types (TravelNodePathType):
//    walk(1)          — Walk via navmesh waypoints (stored in DB)
//    portal(2)        — AreaTrigger teleport (auto-discovered at startup)
//    transport(3)     — Boat/zeppelin (auto-discovered from MO_TRANSPORT)
//    flightPath(4)    — Taxi flight between flight masters
//    teleportSpell(5) — Hearthstone or mage teleport. Not stored: made for one route search (PortalNode)
//    staticPortal(6)  — Manually defined teleport link (DB only, not pruned by generation)
//  A flight on an own mount uses no links: MovementAction::FlyDirect plans it while the bot flies.
//
//  On server start saved nodes and links are loaded via TravelNodeMap::Init(). An index of nodes by zone is prepared
//  (instead of scanning all ~4000 nodes), precomputes connected components for O(1) reachability checks, and builds
//  a taxi BFS graph. Paths and routes are calculated on the fly and saved for future use. Nodes are only added at
//  startup or via the console `.generate` command — runtime mutation was removed because taking a unique_lock
//  caused 100-250ms contention spikes against bot threads.
//
//  Initially the current nodes have been made:
//  Flightmasters and Inns (Bots can use these to fast-travel so eventually they will be included in the route
//  calculation) WorldBosses and Unique bosses in instances (These are logical places bots might want to go in
//  instances) Player start spawns (Obviously all lvl1 bots will spawn and move from here) Area triggers locations with
//  teleport and their teleport destinations (These used to travel in or between maps) Transports including elevators
//  (Again used to travel in and in maps) (sub)Zone means (These are the center most point for each sub-zone which is
//  good for global coverage).
//
//  To increase coverage, extra nodes can be added with ".playerbots travel addnode". Bots use them at once. "travel
//  savenode" keeps them, and the next server start makes their final links. They are manual: a generation never changes
//  them. "travel generatenode" makes the generated nodes and all walk links new from the game data.
//
//  Travel Flow:
//
//  MovementAction::JourneyTo asks getFullPath for a path. That first tries 40 searches on the navmesh. When they do not
//  reach the destination, getRoute finds a route over the nodes, and buildPath makes one flat TravelPath of it with
//  typed points (walk, area trigger, portal, transport, flight). HandleSpecialMovement does each point that is not a
//  walk. A route to another map goes over the links of portals and transports.
//
//  Without a path the move fails. The caller counts that, and the bot chooses another destination (cmangos).
//
//  A hearthstone or a mage teleport is a temporary node of one route search. It belongs to that route and does not
//  change the shared graph.
//
//  Thread Safety:
//
//  After Init, only ".playerbots travel addnode" and "travel remnode" change the graph. They run in the world thread
//  while no map runs, under the exclusive lock of m_nMapMtx. The route searches of the bots take the shared lock.
//

enum class TravelNodePathType : uint8
{
    none = 0,
    walk = 1,
    portal = 2,
    transport = 3,
    flightPath = 4,
    teleportSpell = 5,
    staticPortal = 6
};

/// A connection between two nodes.
class TravelNodePath
{
public:
    // Constructor
    /// `extraCost`: how long it takes besides the way itself, in seconds. `pathObject`: which ship, flight, portal or
    /// spell.
    TravelNodePath(float distance = 0.1f, float extraCost = 0, uint8 pathType = (uint8)TravelNodePathType::walk,
                   uint32 pathObject = 0, bool calculated = false, std::vector<uint8> maxLevelCreature = {0, 0, 0},
                   float swimDistance = 0)
        : extraCost(extraCost),
          calculated(calculated),
          distance(distance),
          maxLevelCreature(maxLevelCreature),
          swimDistance(swimDistance),
          pathType(TravelNodePathType(pathType)),
          pathObject(pathObject)  // reorder args - whipowill
    {
        if (pathType != (uint8)TravelNodePathType::walk)
        {
            complete = true;
        }
    }

    /// A copy of another connection.
    TravelNodePath(TravelNodePath* basePath)
    {
        complete = basePath->complete;
        path = basePath->path;
        extraCost = basePath->extraCost;
        calculated = basePath->calculated;
        distance = basePath->distance;
        maxLevelCreature = basePath->maxLevelCreature;
        swimDistance = basePath->swimDistance;
        pathType = basePath->pathType;
        pathObject = basePath->pathObject;
    }

    // Getters
    /// Does it go all the way?
    bool getComplete() { return complete || pathType != TravelNodePathType::walk; }
    /// The points of the way.
    std::vector<WorldPosition> GetPath() const { return path; }

    /// On foot, by ship, flight, portal or spell.
    TravelNodePathType getPathType() const { return pathType; }
    /// Which ship, flight, portal or spell.
    uint32 getPathObject() const { return pathObject; }

    /// How long the way is.
    float getDistance() { return distance; }
    /// How long the way through water is.
    float getSwimDistance() { return swimDistance; }
    /// How long it takes besides the way itself, in seconds.
    float getExtraCost() { return extraCost; }
    /// The highest level of the creatures beside the way, for each side.
    std::vector<uint8> getMaxLevelCreature() { return maxLevelCreature; }

    /// Is its length known?
    bool getCalculated() { return calculated; }

    /// The connection as text, for the file with the nodes.
    std::string const print();

    // Setters
    /// Marks whether it goes all the way.
    void setComplete(bool complete1) { complete = complete1; }

    /// Sets the points of the way.
    void setPath(std::vector<WorldPosition> path1) { path = path1; }

    /// Sets how long the way is.
    void setDistance(float distance1) { distance = distance1; }
    /// Sets how long it takes besides the way itself, in seconds.
    void setExtraCost(float extraCost1) { extraCost = extraCost1; }

    /// Finds out how long and how dangerous the way is. `distanceOnly`: only how long.
    void calculateCost(bool distanceOnly = false);

    /// How long the way takes for this bot, in seconds, with danger and money. -1 when it cannot go there.
    float getCost(Player* bot = nullptr, uint32 cGold = 0);
    /// What the flight costs, in copper.
    uint32 getPrice();

private:
    // Does the path have all the points to get to the destination?
    bool complete = false;

    // List of WorldPositions to get to the destination.
    std::vector<WorldPosition> path = {};

    // The extra (loading/transport) time it takes to take this path.
    float extraCost = 0;

    bool calculated = false;

    // Derived distance in yards
    float distance = 0.1f;

    // Calculated mobs level along the way.
    std::vector<uint8> maxLevelCreature = {0, 0, 0};  // mobs, horde, alliance

    // Calculated swiming distances along the way.
    float swimDistance = 0;

    TravelNodePathType pathType = TravelNodePathType::walk;
    uint32 pathObject = 0;

    /*
    //Is the path a portal/teleport to the destination?
    bool portal = false;
    //Area trigger Id
    uint32 portalId = 0;

    //Is the path transport based?
    bool transport = false;

    // Is the path a flightpath?
    bool flightPath = false;
    */
};

/// A waypoint to travel from or to.
/// Each node knows which other nodes can be reached without help.
class TravelNode
{
public:
    // Constructors
    /// Nowhere, without a name.
    TravelNode() {}

    /// `important1`: a place where the generator always wants a node.
    TravelNode(WorldPosition point1, std::string const nodeName1 = "Travel Node", bool important1 = false)
    {
        nodeName = nodeName1;
        point = point1;
        important = important1;
    }

    /// A copy of another node.
    TravelNode(TravelNode* baseNode)
    {
        nodeName = baseNode->nodeName;
        point = baseNode->point;
        important = baseNode->important;
    }

    // Setters
    /// Marks that its connections are made.
    void setLinked(bool linked1) { linked = linked1; }
    /// Its number in the database.
    void SetId(uint32 newId) { id = newId; }
    /// Marks it as made by hand.
    void SetManual() { manual = true; }
    /// Moves it.
    void SetPosition(WorldPosition const& position) { point = position; }

    // Getters
    /// Its number in the database.
    uint32 GetId() const { return id; }
    /// Its name.
    std::string const getName() { return nodeName; }
    /// Where it is.
    WorldPosition* getPosition() { return &point; }
    /// All connections that begin here.
    std::unordered_map<TravelNode*, TravelNodePath>* getPaths() { return &paths; }
    /// The connections that a bot may use.
    std::unordered_map<TravelNode*, TravelNodePath*>* getLinks() { return &links; }
    /// Is it a place where the generator always wants a node?
    bool isImportant() { return important; }
    /// Are its connections made?
    bool isLinked() { return linked; }
    /// Somebody added it, or it comes from the set of cmangos and the generator cannot make it. If not: generated.
    [[nodiscard]] bool IsManual() const { return manual; }

    /// Does a ship or a lift stop here?
    bool isTransport()
    {
        for (auto const& link : *getLinks())
        {
            if (link.second->getPathType() == TravelNodePathType::transport)
            {
                return true;
            }
        }

        return false;
    }

    /// Which ship or lift stops here, or 0.
    uint32 getTransportId()
    {
        for (auto const& link : *getLinks())
        {
            if (link.second->getPathType() == TravelNodePathType::transport)
            {
                return link.second->getPathObject();
            }
        }

        return false;
    }

    /// All links count: a stop also has a transport link with number 0, to its dock node.
    bool IsStopOf(uint32 transportEntry)
    {
        for (auto const& link : *getLinks())
        {
            if (link.second->getPathType() == TravelNodePathType::transport &&
                link.second->getPathObject() == transportEntry)
            {
                return true;
            }
        }

        return false;
    }

    /// A link to ride a ship, zeppelin or lift.
    bool HasRide() { return HasTransportLink(true); }
    /// A stop of a ship, zeppelin or lift: a link to ride, and a link to its dock node. A bot reaches it only through
    /// the dock, so it gets no walk links (makeDockNode).
    bool IsTransportStop() { return HasRide() && HasTransportLink(false); }

    /// Is there a portal here?
    bool isPortal()
    {
        for (auto const& link : *getLinks())
        {
            if (link.second->getPathType() == TravelNodePathType::portal ||
                link.second->getPathType() == TravelNodePathType::staticPortal)
            {
                return true;
            }
        }

        return false;
    }

    // WorldLocation shortcuts
    /// The map where it is.
    uint32 GetMapId() { return point.GetMapId(); }
    /// One of its coordinates.
    float getX() { return point.GetPositionX(); }
    /// One of its coordinates.
    float getY() { return point.GetPositionY(); }
    /// One of its coordinates.
    float getZ() { return point.GetPositionZ(); }
    /// Its direction.
    float getO() { return point.GetOrientation(); }
    /// How far it is to a place.
    float getDistance(WorldPosition pos) { return point.distance(pos); }
    /// How far it is to another node.
    float getDistance(TravelNode* node) { return point.distance(node->getPosition()); }
    /// About how far it is to another node.
    float fDist(TravelNode* node) { return point.fDist(node->getPosition()); }
    /// About how far it is to a place.
    float fDist(WorldPosition pos) { return point.fDist(pos); }

    /// Sets the connection to another node. `isLink`: bots may use it.
    TravelNodePath* setPathTo(TravelNode* node, TravelNodePath path = TravelNodePath(), bool isLink = true)
    {
        if (this != node)
        {
            paths[node] = path;
            if (isLink)
            {
                links[node] = &paths[node];
            }

            return &paths[node];
        }

        return nullptr;
    }

    /// Is there a connection to this node?
    bool hasPathTo(TravelNode* node) { return paths.find(node) != paths.end(); }
    /// The connection to this node. Makes an empty one when there is none.
    TravelNodePath* getPathTo(TravelNode* node) { return &paths[node]; }
    /// Is there a connection to this node that goes all the way?
    bool hasCompletePathTo(TravelNode* node) { return hasPathTo(node) && getPathTo(node)->getComplete(); }
    /// Searches the way to another node on foot. `postProcess`: finds out how dangerous it is too.
    TravelNodePath* BuildPath(TravelNode* endNode, Unit* bot, bool postProcess = false);

    /// Lets bots use the connection to this node.
    void setLinkTo(TravelNode* node, float distance = 0.1f)
    {
        if (this != node)
        {
            if (!hasPathTo(node))
            {
                setPathTo(node, TravelNodePath(distance));
            }
            else
            {
                links[node] = &paths[node];
            }
        }
    }

    /// May bots use a connection to this node?
    bool hasLinkTo(TravelNode* node) { return links.find(node) != links.end(); }
    /// How long the connection to this node is.
    float linkDistanceTo(TravelNode* node) { return paths.find(node)->second.getDistance(); }
    /// Takes the connection to this node away, or all of them with nullptr. `removePaths`: also the ways themselves.
    void removeLinkTo(TravelNode* node, bool removePaths = false);

    /// Removes links to other nodes that can also be reached by passing another node.
    bool isUselessLink(TravelNode* farNode);
    /// Takes connections away that are not shorter than a way over other nodes.
    /// @return true when there were any
    bool cropUselessLinks();

    /// Returns all nodes that can be reached from this node.
    /// mapOnly: only nodes on the map of this node.
    std::vector<TravelNode*> getNodeMap(bool importantOnly = false, std::vector<TravelNode*> ignoreNodes = {},
                                        bool mapOnly = false);

    /// Checks if it is even possible to route to this node. As in cmangos, the first call after
    /// clearRoutes fills the cache, so mapOnly applies only to that call.
    bool hasRouteTo(TravelNode* node, bool mapOnly = false)
    {
        if (!mapOnly && routeGroup && node->routeGroup)
        {
            return routeGroup == node->routeGroup;
        }

        if (routes.empty())
        {
            for (auto mNode : getNodeMap(false, {}, mapOnly))
            {
                routes[mNode] = true;
            }
        }

        return routes.find(node) != routes.end();
    }

    /// The area trigger of which this node is the entrance, or 0 (cmangos TravelNode::getAreaTriggerId).
    uint32 getAreaTriggerId();
    /// Whether a bot goes from here through this area trigger.
    bool IsEntranceOf(uint32 areaTriggerId);
    /// True when this node is the exit of the area trigger, or of any area trigger for 0.
    bool isAreaTriggerTarget(uint32 areaTriggerId = 0);

    /// Forgets which nodes can be reached from here.
    void clearRoutes()
    {
        routes.clear();
        routeGroup = 0;
    }
    /// Nodes with the same number can reach each other.
    void SetRouteGroup(uint32 group) { routeGroup = group; }

    /// Writes the node and its connections to files, for a map. `printFailed`: also ways that did not work.
    void print(bool printFailed = true);

protected:
    /// Does a ship stop here? `isRide`: a connection with the ship itself, else the walk on the deck.
    bool HasTransportLink(bool isRide)
    {
        return std::ranges::any_of(paths,
                                   [isRide](auto& entry)
                                   {
                                       return entry.second.getPathType() == TravelNodePathType::transport &&
                                              (entry.second.getPathObject() != 0) == isRide;
                                   });
    }

    // Logical name of the node
    std::string nodeName;
    // WorldPosition of the node.
    WorldPosition point;

    // List of paths to other nodes.
    std::unordered_map<TravelNode*, TravelNodePath> paths;
    // List of links to other nodes.
    std::unordered_map<TravelNode*, TravelNodePath*> links;

    // List of nodes and if there is 'any' route possible
    std::unordered_map<TravelNode*, bool> routes;
    // The nodes of one group can reach each other. 0 = not known, then `routes` is used.
    uint32 routeGroup = 0;

    // This node should not be removed
    bool important = false;

    // This node has been checked for nearby links
    bool linked = false;

    // The column `origin` in the database
    bool manual = false;

    // The number of this node in the database
    uint32 id = 0;
};

/// A copy of a node with one link: a teleport spell of the bot to another node. It lives as long as the
/// route that uses it, and the shared graph does not know it.
class PortalNode : public TravelNode
{
public:
    /// `spellId`: the spell from `baseNode` to `endNode`.
    PortalNode(TravelNode* baseNode, TravelNode* endNode, uint32 spellId) : TravelNode(baseNode)
    {
        setPathTo(endNode, TravelNodePath(0.1f, 0.1f, (uint8)TravelNodePathType::teleportSpell, spellId, true));
    }
};

/// A teleport spell that the bot can cast now, for a route search.
struct TeleportSpellTarget
{
    TravelNode* node;  // the node at the destination
    uint32 spellId;
    float cost;  // in seconds: walk when the bot gets there on foot in this time
};

/// What a search without a result has seen, so that the next one does not look there again.
struct FailedNodeSearch
{
    std::unordered_set<TravelNode*> reached;
    // It could not pay a flight after another one. From a node on its way the bot can perhaps go farther.
    bool isShortOfMoney = false;
};

// The kind of a step of a route. The same numbers as in cmangos.
enum class PathNodeType : uint8
{
    NODE_PREPATH = 0,
    NODE_PATH = 1,
    NODE_NODE = 2,
    NODE_AREA_TRIGGER = 3,
    NODE_TRANSPORT = 4,
    NODE_FLIGHTPATH = 5,
    NODE_TELEPORT = 6,
    NODE_STATIC_PORTAL = 7
};

/// A point on the way between two travel nodes, and what happens there.
struct PathNodePoint
{
    WorldPosition point;
    PathNodeType type = PathNodeType::NODE_PATH;
    uint32 entry = 0;

    /// Is it the same point?
    bool operator==(PathNodePoint const& p1) const { return point == p1.point && type == p1.type && entry == p1.entry; }
    /// A "walkable" node is one we traverse on foot. Portals/transports/
    /// taxis/teleports are entry/exit hops, not points to anchor a
    /// shortcut on. Used by makeShortCut to skip them when picking the
    /// closest-point-on-path to the bot.
    bool isWalkable() const { return (uint8)type <= (uint8)PathNodeType::NODE_NODE; }
};

/// A complete list of points the bots has to walk to or teleport to.
class TravelPath
{
public:
    // Squared distance above which two successive points are not connected (about 11 yards).
    static constexpr float MAX_HOP_SQ = 125.0f;

    /// No points yet.
    TravelPath() {}
    /// From points with their kinds.
    TravelPath(std::vector<PathNodePoint> fullPath1) { fullPath = fullPath1; }
    /// From places. All points are of this kind.
    TravelPath(std::vector<WorldPosition> path, PathNodeType type = PathNodeType::NODE_PATH, uint32 entry = 0)
    {
        addPath(path, type, entry);
    }

    /// Adds a point at the end.
    void addPoint(PathNodePoint point) { fullPath.push_back(point); }
    /// Adds a point at the end.
    void addPoint(WorldPosition point, PathNodeType type = PathNodeType::NODE_PATH, uint32 entry = 0)
    {
        fullPath.push_back(PathNodePoint{point, type, entry});
    }
    /// Adds places at the end, all of this kind.
    void addPath(std::vector<WorldPosition> path, PathNodeType type = PathNodeType::NODE_PATH, uint32 entry = 0)
    {
        for (auto& p : path)
        {
            fullPath.push_back(PathNodePoint{p, type, entry});
        }
    }
    /// Adds points at the end.
    void addPath(std::vector<PathNodePoint> newPath)
    {
        fullPath.insert(fullPath.end(), newPath.begin(), newPath.end());
    }
    /// Takes all points away.
    void clear() { fullPath.clear(); }

    /// Are there no points?
    bool empty() const { return fullPath.empty(); }
    /// How many points there are.
    size_t size() const { return fullPath.size(); }
    /// A path without travel nodes has only NODE_PATH points; a node route starts with NODE_PREPATH points.
    bool UsesNodes() const
    {
        return std::any_of(fullPath.begin(), fullPath.end(),
                           [](PathNodePoint const& point) { return point.type != PathNodeType::NODE_PATH; });
    }
    /// Is a flight a part of it?
    bool UsesFlight() const
    {
        return std::any_of(fullPath.begin(), fullPath.end(),
                           [](PathNodePoint const& point) { return point.type == PathNodeType::NODE_FLIGHTPATH; });
    }
    /// The point with this number.
    PathNodePoint const& operator[](size_t idx) const { return fullPath[idx]; }
    /// All points.
    std::vector<PathNodePoint> GetPath() { return fullPath; }
    /// All points, without a copy.
    std::vector<PathNodePoint> const& GetPathRef() const { return fullPath; }
    /// The first place.
    WorldPosition getFront() { return fullPath.front().point; }
    /// The last place.
    WorldPosition getBack() { return fullPath.back().point; }

    /// How far it is along the path from the point nearest to `place` to the end.
    float GetLengthLeft(WorldPosition const& place) const;

    /// All places, without their kinds.
    std::vector<WorldPosition> getPointPath()
    {
        std::vector<WorldPosition> retVec;
        for (auto const& p : fullPath)
        {
            retVec.push_back(p.point);
        }
        return retVec;
    }

    /// Cuts off what the bot has behind it. `maxDist`: how near the way it must be.
    /// @return false when the way is of no use any more
    bool makeShortCut(WorldPosition startPos, float maxDist, Unit* bot = nullptr);
    /// For a bot that left this path not far from here: straight to a point a little ahead of it, and on from there.
    /// False when that is not possible with one short search. Then the path stays as it is.
    bool Rejoin(WorldPosition const& startPos, Unit* bot);

    // cmangos A->B movement layer (ported from cmangos TravelNode.cpp). These
    // operate on the live fullPath, so they take/return it by reference.
    // Mutable by-ref accessor used by the cmangos clipping/cutting helpers.
    /// All points, to change them.
    std::vector<PathNodePoint>& getPath() { return fullPath; }
    /// Erase everything before (or up to and including) the given point.
    bool cutTo(PathNodePoint point, bool including);
    /// Decide whether the walker should keep advancing to the next point.
    bool shouldMoveToNextPoint(WorldPosition startPos, std::vector<PathNodePoint>::iterator beg,
                               std::vector<PathNodePoint>::iterator ed, std::vector<PathNodePoint>::iterator p,
                               float& moveDist, float maxDist);
    /// Closest reachable next waypoint to move to within maxDist.
    std::vector<PathNodePoint>::iterator getNextPoint(WorldPosition startPos, float maxDist, bool onTransport);
    /// True when the next leg is a special movement (portal/AT/transport/
    /// flight/teleport); cuts the path to the activation point.
    bool UpcommingSpecialMovement(WorldPosition startPos, float maxDist, bool onTransport);
    /// The point where a bot waits for the transport of this leg.
    std::vector<PathNodePoint>::iterator GetDock(std::vector<PathNodePoint>::iterator legP);
    /// Clip the path at the first gap, special point or transport leg.
    void ClipPath(Unit* mover);

    /// Reject paths the navmesh accepts but a player can't walk:
    /// 2-point shortcut over 5y, or > 10y vertical drop with slope steeper than 2:1.
    static bool IsPathCheating(std::vector<WorldPosition> const& path, float endpointDistance);

    /// The way as text, for a program that draws maps.
    std::ostringstream const print();

private:
    /// The walkable point nearest to `place`, on the same level when there is one, or size() without a point this near.
    size_t FindNearest(WorldPosition const& place, float maxDistance) const;

    std::vector<PathNodePoint> fullPath;
};

/// An stored A* search that gives a complete route from one node to another.
class TravelNodeRoute
{
public:
    /// No nodes yet.
    TravelNodeRoute() {}
    /// `tempNodes1`: nodes only for this route, such as a teleport spell.
    TravelNodeRoute(std::vector<TravelNode*> nodes1, std::vector<std::shared_ptr<TravelNode>> tempNodes1 = {})
        : nodes(std::move(nodes1)), tempNodes(std::move(tempNodes1))
    {
    }

    /// Are there no nodes?
    bool isEmpty() { return nodes.empty(); }

    /// Is this node a part of it?
    bool hasNode(TravelNode* node) { return findNode(node) != nodes.end(); }
    /// How long the whole route is.
    float getTotalDistance();
    /// The time of the route in seconds, or -1 when the bot cannot use one of the links (cmangos).
    float getTotalCost(Player* bot, uint32 cGold);

    /// All nodes, in their order.
    std::vector<TravelNode*> getNodes() { return nodes; }

    /// cmangos A->B routing (ported from cmangos TravelNode.cpp:1236). Emits
    /// NODE_AREA_TRIGGER / NODE_STATIC_PORTAL legs the cmangos movement layer
    /// consumes.
    /// bot: rebuild missing links in the graph (generation only). legUnit: the bot that walks the route;
    /// a missing link on its own map is pathed with it into a local copy (runtime).
    TravelPath buildPath(std::vector<WorldPosition> pathToStart = {}, std::vector<WorldPosition> pathToEnd = {},
                         Unit* bot = nullptr, Unit* legUnit = nullptr);

    /// The route as text, for a program that draws maps.
    std::ostringstream const print();

private:
    /// Where this node is in the route.
    std::vector<TravelNode*>::iterator findNode(TravelNode* node)
    {
        return std::find(nodes.begin(), nodes.end(), node);
    }
    std::vector<TravelNode*> nodes;
    std::vector<std::shared_ptr<TravelNode>> tempNodes;  // the PortalNodes that `nodes` can point to
};

/// A node container to aid A* calculations with nodes.
class TravelNodeStub
{
public:
    /// `dataNode1`: the node itself.
    TravelNodeStub(TravelNode* dataNode1) { dataNode = dataNode1; }

    TravelNode* dataNode;
    float totalCost = 0.0;
    float costFromStart = 0.0;
    float heuristic = 0.0;
    bool open = false;
    bool closed = false;
    TravelNodeStub* parent = nullptr;
    uint32 currentGold = 0;
};

/// The container of all nodes.
class TravelNodeMap
{
public:
    /// The only one, for the whole server.
    static TravelNodeMap& instance()
    {
        static TravelNodeMap instance;

        return instance;
    }

    /// Adds a node, or gives the one that is there already. `transportId`: the ship or lift that stops there.
    TravelNode* addNode(WorldPosition pos, std::string const preferedName = "Travel Node", bool isImportant = false,
                        bool checkDuplicate = true, bool transport = false, uint32 transportId = 0);
    /// Takes a node away, with all its connections.
    void removeNode(TravelNode* node);

    /// The nodes that a game master adds or removes, in memory. The nodes around them get test links at once, so that
    /// the bots can use the change. `unit` is on the map of the node: the path search uses its navmesh. The caller
    /// holds m_nMapMtx (exclusive), also for SaveNodeChanges.
    TravelNode* InsertNode(WorldPosition pos, std::string const& name, Unit* unit);
    /// Takes a node away for ever, and connects its neighbours with each other.
    void DeleteNode(TravelNode* node, Unit* unit);
    /// Write the added and removed nodes to the database, without the test links: the next server start makes the final
    /// links, with the mob areas and the costs. Returns false when there is nothing to save.
    bool SaveNodeChanges();
    /// Is this the node of a flight, ship, lift or portal?
    bool HasRide(TravelNode* node);

    /// How many nodes and links there are: generated, manual, and all together.
    std::vector<std::string> GetStats();
    /// The complete overview of the nodes, the links and the places of the game: titles, and values behind four spaces.
    std::vector<std::string> GetReport();
    /// Places of the game data that have no node, or a node without a link.
    std::vector<std::string> GetMissingPlaces();

    /// Get all nodes
    std::vector<TravelNode*> getNodes() { return nodes; }
    /// transportEntry: when set, only nodes belonging to that transport
    /// are returned (route starts for a bot standing on a boat/zeppelin).
    std::vector<TravelNode*> getNodes(WorldPosition pos, float range = -1, uint32 transportEntry = 0);

    /// Find nearest node.
    TravelNode* getNode(TravelNode* sameNode)
    {
        for (auto& node : nodes)
        {
            if (node->getName() == sameNode->getName() && node->getPosition() == sameNode->getPosition())
            {
                return node;
            }
        }

        return nullptr;
    }

    /// The nearest node from which the bot can go to this place. `ppath`: gets the way. `range`: how far, -1 = any
    /// distance.
    TravelNode* getNode(WorldPosition pos, std::vector<WorldPosition>& ppath, Unit* bot = nullptr, float range = -1);
    /// The nearest node from which the bot can go to this place, or nullptr.
    TravelNode* getNode(WorldPosition pos, Unit* bot = nullptr, float range = -1)
    {
        std::vector<WorldPosition> ppath;
        return getNode(pos, ppath, bot, range);
    }

    /// Finds the best nodePath between two nodes (A* over the node graph). With `teleports` the route can
    /// begin with one of these spells instead of a walk.
    /// `failed` gets all nodes that a search without a result has reached.
    TravelNodeRoute GetNodeRoute(TravelNode* start, TravelNode* goal, Player* bot,
                                 std::vector<TeleportSpellTarget> const& teleports = {},
                                 FailedNodeSearch* failed = nullptr);

    /// The teleport spells that the bot can cast now, and the nodes at their destinations.
    std::vector<TeleportSpellTarget> GetTeleportSpells(Player* bot);
    /// The spell of a gameobject that teleports its user, otherwise 0.
    static uint32 GetPortalSpell(GameObjectTemplate const* portal);

    /// Route selection shared by both resolvers: cycles the closest
    /// candidate nodes on both ends and only accepts a route whose begin
    /// and tail legs are proven walkable. startPath carries the caller's
    /// mmap probe in (crop candidate for the begin leg) and the validated
    /// dense begin leg out; endPath carries the dense tail leg out. Both
    /// are left empty for on-transport routes, which cannot be
    /// walk-validated from a moving deck. Callers hold m_nMapMtx (shared).
    TravelNodeRoute getRoute(WorldPosition startPos, WorldPosition endPos, std::vector<WorldPosition>& startPath,
                             std::vector<WorldPosition>& endPath, Unit* unit);

    /// Why the last getRoute on this thread returned empty (for the
    /// route-resolution debug whisper).
    static std::string const& GetLastRouteFailReason();

    /// True while Init generates nodes and paths, before any map runs. Only then may a path be planned
    /// without the bot that walks it (with a temporary source on the base map): at runtime that source
    /// would use the navmesh query of another map from this thread.
    bool IsGenerating() const { return generating; }
    /// A shared lock for readers outside the route search.
    bool HasNodes()
    {
        std::shared_lock<std::shared_timed_mutex> guard(m_nMapMtx);
        return !nodes.empty();
    }

    /// A place of the game data that should have a node.
    struct Place
    {
        char const* kind;
        std::string name;
        WorldPosition pos;
        // For a ship, an elevator or a tram: its stops have the node.
        uint32 ride = 0;
        // For an entrance: its node can stand far from the middle of the area trigger.
        uint32 trigger = 0;
    };
    /// The creatures that get a node, for the generator and for the report.
    static std::vector<Place> GetNpcPlaces();
    /// All places in the game data that should have a node.
    static std::vector<Place> GetPlaces();
    /// Whether a place has a travel node, and whether that one has a link.
    struct PlaceState
    {
        bool hasNode = false;
        bool hasLink = false;
    };
    /// The caller holds m_nMapMtx.
    PlaceState FindPlace(Place const& place);

    /// Adds a node for each creature with an important service.
    void generateNpcNodes();
    /// Adds a node where each race begins.
    void generateStartNodes();
    /// Adds nodes for the entrances and exits of dungeons, and connects them.
    void generateAreaTriggerNodes();
    /// Adds all nodes from the game data.
    void generateNodes();
    /// Adds nodes for the stops of ships, and connects them.
    void generateTransportNodes();
    /// Adds a node in the middle of the creatures of each area.
    void generateZoneMeanNodes();
    /// Adds nodes for the stops of a lift, and connects them.
    void generateElevatorNodes(uint32 entry, GameObjectTemplate const* data);
    /// Adds nodes for portals, and connects them.
    void generatePortalNodes();
    /// Adds the nodes that are written in the code.
    void addManualNodes();
    /// Add a node on the navmesh near the stop of a transport, linked to the stop (cmangos makeDockNode).
    void makeDockNode(TravelNode* node, WorldPosition pos, std::string const& dockName);
    // The stops for which the log already says that there is no dock.
    std::unordered_set<TravelNode const*> stopsWithoutDock;

    /// A link between two travel nodes, kept while the server makes new ones.
    struct OldLink
    {
        TravelNode* from;
        TravelNode* to;
        TravelNodePath path;
    };
    /// The links from before, to use them again when nothing changed.
    struct OldLinks
    {
        std::vector<OldLink> walks;
        std::vector<OldLink> others;  // portals, rides and flights
    };

    /// A full generation makes all links new. A new node that is a double of an old one is removed,
    /// and the old one takes its place when it is a generated one.
    OldLinks RemoveLinks();
    /// Takes new nodes away that stand next to an old one.
    void RemoveDoubleNodes(std::unordered_set<TravelNode*> const& oldNodes);
    /// Generated nodes for something that is not in the game data any more. Manual nodes always stay, and the middle of
    /// an area too, unless another one is near it.
    void RemoveStaleNodes(std::unordered_set<TravelNode*>& oldNodes, OldLinks& oldLinks);
    /// The generator cannot make a lift of cmangos that the game data does not have.
    void RestoreManualLinks(std::vector<OldLink> const& oldLinks);
    /// Not every old link can be made again: the map data is not the same. An old link comes back when there is no
    /// other way between its nodes without a flight, and when it really arrives.
    void RestoreNeededLinks(std::vector<OldLink> const& oldLinks);
    /// The points of an old link, from node to node. Empty when it does not arrive.
    std::vector<WorldPosition> GetWayOfOldLink(OldLink const& link);

    /// Marks the enemies on each map with one of these nodes that has no TravelNodeWays.
    void SetMobAvoidArea(std::vector<TravelNode*> const& mapNodes);
    /// Reads the roads and the enemies of each map with one of these nodes, before the first search.
    void PrepareWalks(std::vector<TravelNode*> const& mapNodes);
    /// Searches the ways from these nodes of a continent to all nodes near them, on many threads.
    void SearchWalks(uint32 mapId, std::vector<TravelNode*> const& mapNodes);
    /// The way on foot from one node to another one. `begin`: the part that is there already.
    std::vector<WorldPosition> FindWalk(TravelNode* from, TravelNode* to, std::vector<WorldPosition> const& begin,
                                        Unit* bot);
    /// Does the way between these nodes come from TravelNodeWays? It gets its shape later, when the link stays.
    bool HasShapedWalk(TravelNode* from, TravelNode* to);
    /// Takes the link on foot between two nodes away, in both directions.
    static void RemoveWalk(TravelNode* first, TravelNode* second);
    /// The entrance of a dungeon next to its exit needs no other links on foot.
    static void RemoveWalksOfEntrance(TravelNode* entrance);
    /// Takes the links on foot of a continent away that only lie next to others. `newLinks`: only look at these, all
    /// other links stay. Without it, at all.
    void RemoveUselessWalks(uint32 mapId, std::set<std::pair<TravelNode*, TravelNode*>> const* newLinks = nullptr);
    /// Gives the way between two nodes the shape of a human walk, in both directions.
    void ShapeWalk(TravelNode* from, TravelNode* to);
    /// The same for all links that stay.
    void ShapeWalks();
    /// Says in the log what is wrong with the new ways, and how long they are against the old ones.
    void CheckWalks(std::vector<OldLink> const& oldLinks);
    /// Searches the ways on foot between the nodes of one map.
    void generateWalkPathMap(uint32 mapId);
    /// Searches the ways on foot for all maps at the same time.
    void generateWalkPaths();
    /// Takes groups of nodes away that have no way out.
    void removeLowNodes(std::unordered_set<TravelNode*> const& oldNodes);
    /// Takes new nodes away that have no connection.
    void RemoveNodesWithoutLinks();
    /// Takes connections away that no bot needs.
    void removeUselessPaths();
    /// Finds out how long and how dangerous all connections are.
    void calculatePathCosts();
    /// Connects the flight masters.
    void generateTaxiPaths();
    /// Does all steps after the nodes are there.
    void generatePaths(std::unordered_set<TravelNode*> const& oldNodes, std::vector<OldLink> const& oldLinks);

    /// Generation is not safe while the maps run: it uses and changes the navmesh of each map. The
    /// command stores a request; the next server start generates before any map runs (Init).
    /// Returns false when the request cannot be stored.
    static bool RequestGeneration();
    /// Create every grid of each map with one of these nodes, with its navmesh tile (cmangos LoadMaps).
    void LoadMaps(std::vector<TravelNode*> const& mapNodes);

    /// Reads the nodes from the database, or makes them. Once, at the start.
    void Init();

    /// Writes all nodes to files, for a map.
    void printMap();

    /// Writes all nodes to a file with code.
    void printNodeStore();
    /// Saves all nodes in the database, when something changed.
    void saveNodeStore();
    /// Reads all nodes from the database.
    void LoadNodeStore();
    /// Repairs mistakes of old nodes, after they were read.
    void RepairLoadedPaths();

    /// Finds a place for each map on one picture of the whole world.
    void calcMapOffset();
    /// Where this map is on the picture of the whole world.
    WorldPosition getMapOffset(uint32 mapId);

    // Taxi graph (BFS-based path lookup between taxi nodes)
    /// Finds the shortest ways between all flight points. Once, at the start.
    void InitTaxiGraph();
    /// The flight points from one to the other, with changes on the way. Empty when there is no way.
    std::vector<uint32> FindTaxiPath(uint32 fromNode, uint32 toNode);

    /// Sorts all nodes by zone and map, so that the nearest one is found quickly.
    void BuildZoneIndex();
    /// Sorts one node by zone and map.
    void AddToZoneIndex(TravelNode* node);
    /// Finds out which nodes can reach each other, so that no search looks for a way that is not there.
    void PrecomputeReachability();

    /// All nodes registered to a zone (post-BuildZoneIndex). Returns an
    /// empty static vector for unknown zones.
    std::vector<TravelNode*> const& GetNodesInZone(uint32 zoneId) const;

    /// cmangos A->B full-path resolver (ported from cmangos TravelNode.cpp:1894).
    /// Returns a flat TravelPath (mmap probe first, then node-graph route).
    /// `prefersFlight`: also looks for a route with a flight when the unit can walk, and takes it when that is faster.
    TravelPath getFullPath(WorldPosition startPos, WorldPosition endPos, Unit* unit = nullptr,
                           bool prefersFlight = false);

    std::shared_timed_mutex m_nMapMtx;

private:
    /// Begins empty.
    TravelNodeMap();
    /// Nothing to clean up.
    ~TravelNodeMap();

    /// It cannot be copied.
    TravelNodeMap(TravelNodeMap const&) = delete;
    /// It cannot be assigned.
    TravelNodeMap& operator=(TravelNodeMap const&) = delete;

    /// It cannot be moved.
    TravelNodeMap(TravelNodeMap&&) = delete;
    /// It cannot be moved.
    TravelNodeMap& operator=(TravelNodeMap&&) = delete;

    /// Is the walk that a path search found faster than the route with a flight, ship or lift?
    static bool IsWalkFaster(TravelNodeRoute& route, WorldPosition startPos, WorldPosition endPos,
                             std::vector<WorldPosition> const& walkPath, std::vector<WorldPosition> const& startPath,
                             std::vector<WorldPosition> const& endPath, Unit* unit);

    // Taxi graph internals
    /// Notes which flight points have a flight between them.
    void BuildTaxiGraph();
    /// Finds the shortest way between all flight points. Once, at the start.
    void ComputeAllPaths();
    /// Looks from one flight point at all others.
    /// @return for each one, from where somebody comes to it
    std::unordered_map<uint32, uint32> BFS(uint32 startNode);
    /// Makes a list of flight points out of the result of `BFS`.
    std::vector<uint32> BuildPath(uint32 fromNode, uint32 toNode, std::unordered_map<uint32, uint32> const& parentMap);

    std::unordered_map<uint32, std::vector<uint32>> m_taxiGraph;
    std::map<uint32, std::map<uint32, std::vector<uint32>>> m_taxiPathCache;

    using NodeLink = std::pair<TravelNode*, TravelNode*>;

    /// Link two nodes in both directions when a bot can walk between them and the link is not useless.
    bool LinkNodes(TravelNode* first, TravelNode* second, Unit* unit);
    /// Link a node to the nodes around it that it has no link with. Returns the nodes that got a link.
    std::vector<TravelNode*> LinkToNearNodes(TravelNode* node, Unit* unit);
    /// At the server start: make and save the links of the nodes that are not linked. All other links stay.
    void LinkNewNodes();
    /// The links go in this transaction, together with what is in it already. It waits until all is saved.
    void SaveLinks(std::vector<NodeLink> const& links, PlayerbotsDatabaseTransaction trans);

    std::vector<TravelNode*> nodes;

    // The changes of a game master that are not in the database yet.
    std::vector<TravelNode*> unsavedNodes;
    std::vector<uint32> removedIds;

    std::unordered_map<uint32, std::vector<TravelNode*>> m_zoneIndex;
    std::unordered_map<uint32, std::vector<TravelNode*>> m_mapIndex;

    std::vector<std::pair<uint32, WorldPosition>> mapOffsets;

    // Nodes that the running generation found in the game data.
    std::unordered_set<TravelNode const*> foundNodes;

    bool hasToSave = false;
    bool generating = false;
    // By map, only while the links are made: it holds the marks on the walking maps.
    std::map<uint32, std::unique_ptr<TravelNodeWays>> walkWays;
    bool hasToGen = false;
    bool hasToFullGen = false;
};

#define sTravelNodeMap TravelNodeMap::instance()

#endif
