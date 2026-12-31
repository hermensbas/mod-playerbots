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
#include <memory>
#include <shared_mutex>
#include <unordered_set>
#include <utility>
#include <vector>

class PlayerbotAI;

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

// A connection between two nodes.
class TravelNodePath
{
public:
    // Constructor
    TravelNodePath(float distance = 0.1f, float extraCost = 0,
                   uint8 pathType = (uint8)TravelNodePathType::walk,
                   uint32 pathObject = 0, bool calculated = false,
                   std::vector<uint8> maxLevelCreature = {0, 0, 0},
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
            complete = true;
    }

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
    bool getComplete() { return complete || pathType != TravelNodePathType::walk; }
    std::vector<WorldPosition> GetPath() const { return path; }

    TravelNodePathType getPathType() const { return pathType; }
    uint32 getPathObject() const { return pathObject; }

    float getDistance() { return distance; }
    float getSwimDistance() { return swimDistance; }
    float getExtraCost() { return extraCost; }
    std::vector<uint8> getMaxLevelCreature() { return maxLevelCreature; }

    bool getCalculated() { return calculated; }

    std::string const print();

    // Setters
    void setComplete(bool complete1) { complete = complete1; }

    void setPath(std::vector<WorldPosition> path1) { path = path1; }

    void setDistance(float distance1) { distance = distance1; }
    void setExtraCost(float extraCost1) { extraCost = extraCost1; }

    void calculateCost(bool distanceOnly = false);

    float getCost(Player* bot = nullptr, uint32 cGold = 0);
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

// A waypoint to travel from or to.
// Each node knows which other nodes can be reached without help.
class TravelNode
{
public:
    // Constructors
    TravelNode() {}

    TravelNode(WorldPosition point1, std::string const nodeName1 = "Travel Node",
               bool important1 = false)
    {
        nodeName = nodeName1;
        point = point1;
        important = important1;
    }

    TravelNode(TravelNode* baseNode)
    {
        nodeName = baseNode->nodeName;
        point = baseNode->point;
        important = baseNode->important;
    }

    // Setters
    void setLinked(bool linked1) { linked = linked1; }
    void SetId(uint32 newId) { id = newId; }
    void SetManual() { manual = true; }
    void SetPosition(WorldPosition const& position) { point = position; }

    // Getters
    uint32 GetId() const { return id; }
    std::string const getName() { return nodeName; }
    WorldPosition* getPosition() { return &point; }
    std::unordered_map<TravelNode*, TravelNodePath>* getPaths() { return &paths; }
    std::unordered_map<TravelNode*, TravelNodePath*>* getLinks() { return &links; }
    bool isImportant() { return important; }
    bool isLinked() { return linked; }
    // Somebody added it, or it comes from the set of cmangos and the generator cannot make it. If not: generated.
    [[nodiscard]] bool IsManual() const { return manual; }

    bool isTransport()
    {
        for (auto const& link : *getLinks())
            if (link.second->getPathType() == TravelNodePathType::transport)
                return true;

        return false;
    }

    uint32 getTransportId()
    {
        for (auto const& link : *getLinks())
            if (link.second->getPathType() == TravelNodePathType::transport)
                return link.second->getPathObject();

        return false;
    }

    // All links count: a stop also has a transport link with number 0, to its dock node.
    bool IsStopOf(uint32 transportEntry)
    {
        for (auto const& link : *getLinks())
            if (link.second->getPathType() == TravelNodePathType::transport &&
                link.second->getPathObject() == transportEntry)
                return true;

        return false;
    }

    // A link to ride a ship, zeppelin or lift.
    bool HasRide() { return HasTransportLink(true); }
    // A stop of a ship, zeppelin or lift: a link to ride, and a link to its dock node. A bot reaches it only through
    // the dock, so it gets no walk links (makeDockNode).
    bool IsTransportStop() { return HasRide() && HasTransportLink(false); }

    bool isPortal()
    {
        for (auto const& link : *getLinks())
            if (link.second->getPathType() == TravelNodePathType::portal ||
                link.second->getPathType() == TravelNodePathType::staticPortal)
                return true;

        return false;
    }

    // WorldLocation shortcuts
    uint32 GetMapId() { return point.GetMapId(); }
    float getX() { return point.GetPositionX(); }
    float getY() { return point.GetPositionY(); }
    float getZ() { return point.GetPositionZ(); }
    float getO() { return point.GetOrientation(); }
    float getDistance(WorldPosition pos) { return point.distance(pos); }
    float getDistance(TravelNode* node)
    {
        return point.distance(node->getPosition());
    }
    float fDist(TravelNode* node)
    {
        return point.fDist(node->getPosition());
    }
    float fDist(WorldPosition pos) { return point.fDist(pos); }

    TravelNodePath* setPathTo(TravelNode* node,
                              TravelNodePath path = TravelNodePath(),
                              bool isLink = true)
    {
        if (this != node)
        {
            paths[node] = path;
            if (isLink)
                links[node] = &paths[node];

            return &paths[node];
        }

        return nullptr;
    }

    bool hasPathTo(TravelNode* node)
    {
        return paths.find(node) != paths.end();
    }
    TravelNodePath* getPathTo(TravelNode* node)
    {
        return &paths[node];
    }
    bool hasCompletePathTo(TravelNode* node)
    {
        return hasPathTo(node) && getPathTo(node)->getComplete();
    }
    TravelNodePath* BuildPath(TravelNode* endNode, Unit* bot,
                              bool postProcess = false);

    void setLinkTo(TravelNode* node, float distance = 0.1f)
    {
        if (this != node)
        {
            if (!hasPathTo(node))
                setPathTo(node, TravelNodePath(distance));
            else
                links[node] = &paths[node];
        }
    }

    bool hasLinkTo(TravelNode* node)
    {
        return links.find(node) != links.end();
    }
    float linkDistanceTo(TravelNode* node)
    {
        return paths.find(node)->second.getDistance();
    }
    void removeLinkTo(TravelNode* node, bool removePaths = false);

    // Removes links to other nodes that can also be reached by passing another node.
    bool isUselessLink(TravelNode* farNode);
    bool cropUselessLinks();

    // Returns all nodes that can be reached from this node.
    // mapOnly: only nodes on the map of this node.
    std::vector<TravelNode*> getNodeMap(bool importantOnly = false,
        std::vector<TravelNode*> ignoreNodes = {}, bool mapOnly = false);

    // Checks if it is even possible to route to this node. As in cmangos, the first call after
    // clearRoutes fills the cache, so mapOnly applies only to that call.
    bool hasRouteTo(TravelNode* node, bool mapOnly = false)
    {
        if (!mapOnly && routeGroup && node->routeGroup)
            return routeGroup == node->routeGroup;

        if (routes.empty())
            for (auto mNode : getNodeMap(false, {}, mapOnly))
                routes[mNode] = true;

        return routes.find(node) != routes.end();
    }

    // The area trigger of which this node is the entrance, or 0 (cmangos TravelNode::getAreaTriggerId).
    uint32 getAreaTriggerId();
    // Whether a bot goes from here through this area trigger.
    bool IsEntranceOf(uint32 areaTriggerId);
    // True when this node is the exit of the area trigger, or of any area trigger for 0.
    bool isAreaTriggerTarget(uint32 areaTriggerId = 0);

    void clearRoutes()
    {
        routes.clear();
        routeGroup = 0;
    }
    void SetRouteGroup(uint32 group) { routeGroup = group; }

    void print(bool printFailed = true);

protected:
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

// A copy of a node with one link: a teleport spell of the bot to another node. It lives as long as the
// route that uses it, and the shared graph does not know it.
class PortalNode : public TravelNode
{
public:
    PortalNode(TravelNode* baseNode, TravelNode* endNode, uint32 spellId) : TravelNode(baseNode)
    {
        setPathTo(endNode, TravelNodePath(0.1f, 0.1f, (uint8)TravelNodePathType::teleportSpell, spellId, true));
    }
};

// A teleport spell that the bot can cast now, for a route search.
struct TeleportSpellTarget
{
    TravelNode* node;   // the node at the destination
    uint32 spellId;
    float cost;         // in seconds: walk when the bot gets there on foot in this time
};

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

struct PathNodePoint
{
    WorldPosition point;
    PathNodeType type = PathNodeType::NODE_PATH;
    uint32 entry = 0;

    bool operator==(PathNodePoint const& p1) const
    {
        return point == p1.point && type == p1.type && entry == p1.entry;
    }
    // A "walkable" node is one we traverse on foot. Portals/transports/
    // taxis/teleports are entry/exit hops, not points to anchor a
    // shortcut on. Used by makeShortCut to skip them when picking the
    // closest-point-on-path to the bot.
    bool isWalkable() const { return (uint8)type <= (uint8)PathNodeType::NODE_NODE; }
};

// A complete list of points the bots has to walk to or teleport to.
class TravelPath
{
public:
    // Squared distance above which two successive points are not connected (about 11 yards).
    static constexpr float MAX_HOP_SQ = 125.0f;

    TravelPath() {}
    TravelPath(std::vector<PathNodePoint> fullPath1)
    {
        fullPath = fullPath1;
    }
    TravelPath(std::vector<WorldPosition> path,
               PathNodeType type = PathNodeType::NODE_PATH,
               uint32 entry = 0)
    {
        addPath(path, type, entry);
    }

    void addPoint(PathNodePoint point) { fullPath.push_back(point); }
    void addPoint(WorldPosition point,
                  PathNodeType type = PathNodeType::NODE_PATH,
                  uint32 entry = 0)
    {
        fullPath.push_back(PathNodePoint{point, type, entry});
    }
    void addPath(std::vector<WorldPosition> path,
                 PathNodeType type = PathNodeType::NODE_PATH,
                 uint32 entry = 0)
    {
        for (auto& p : path)
            fullPath.push_back(PathNodePoint{p, type, entry});
    }
    void addPath(std::vector<PathNodePoint> newPath)
    {
        fullPath.insert(fullPath.end(), newPath.begin(), newPath.end());
    }
    void clear() { fullPath.clear(); }

    bool empty() const { return fullPath.empty(); }
    size_t size() const { return fullPath.size(); }
    // A path without travel nodes has only NODE_PATH points; a node route starts with NODE_PREPATH points.
    bool UsesNodes() const
    {
        return std::any_of(fullPath.begin(), fullPath.end(),
                           [](PathNodePoint const& point) { return point.type != PathNodeType::NODE_PATH; });
    }
    bool UsesFlight() const
    {
        return std::any_of(fullPath.begin(), fullPath.end(), [](PathNodePoint const& point)
                           { return point.type == PathNodeType::NODE_FLIGHTPATH; });
    }
    PathNodePoint const& operator[](size_t idx) const { return fullPath[idx]; }
    std::vector<PathNodePoint> GetPath() { return fullPath; }
    std::vector<PathNodePoint> const& GetPathRef() const { return fullPath; }
    WorldPosition getFront() { return fullPath.front().point; }
    WorldPosition getBack() { return fullPath.back().point; }

    // How far it is along the path from the point nearest to `place` to the end.
    float GetLengthLeft(WorldPosition const& place) const;

    std::vector<WorldPosition> getPointPath()
    {
        std::vector<WorldPosition> retVec;
        for (auto const& p : fullPath)
            retVec.push_back(p.point);
        return retVec;
    }

    bool makeShortCut(WorldPosition startPos, float maxDist, Unit* bot = nullptr);
    // For a bot that left this path not far from here: straight to a point a little ahead of it, and on from there.
    // False when that is not possible with one short search. Then the path stays as it is.
    bool Rejoin(WorldPosition const& startPos, Unit* bot);

    // cmangos A->B movement layer (ported from cmangos TravelNode.cpp). These
    // operate on the live fullPath, so they take/return it by reference.
    // Mutable by-ref accessor used by the cmangos clipping/cutting helpers.
    std::vector<PathNodePoint>& getPath() { return fullPath; }
    // Erase everything before (or up to and including) the given point.
    bool cutTo(PathNodePoint point, bool including);
    // Decide whether the walker should keep advancing to the next point.
    bool shouldMoveToNextPoint(WorldPosition startPos,
                               std::vector<PathNodePoint>::iterator beg,
                               std::vector<PathNodePoint>::iterator ed,
                               std::vector<PathNodePoint>::iterator p,
                               float& moveDist, float maxDist);
    // Closest reachable next waypoint to move to within maxDist.
    std::vector<PathNodePoint>::iterator getNextPoint(WorldPosition startPos,
                                                      float maxDist,
                                                      bool onTransport);
    // True when the next leg is a special movement (portal/AT/transport/
    // flight/teleport); cuts the path to the activation point.
    bool UpcommingSpecialMovement(WorldPosition startPos, float maxDist,
                                  bool onTransport);
    // The point where a bot waits for the transport of this leg.
    std::vector<PathNodePoint>::iterator GetDock(std::vector<PathNodePoint>::iterator legP);
    // Clip the path at the first gap, special point or transport leg.
    void ClipPath(Unit* mover);

    // Reject paths the navmesh accepts but a player can't walk:
    // 2-point shortcut over 5y, or > 10y vertical drop with slope steeper than 2:1.
    static bool IsPathCheating(std::vector<WorldPosition> const& path,
                               float endpointDistance);

    std::ostringstream const print();

private:
    // The walkable point nearest to `place`, on the same level when there is one, or size() without a point this near.
    size_t FindNearest(WorldPosition const& place, float maxDistance) const;

    std::vector<PathNodePoint> fullPath;
};

// An stored A* search that gives a complete route from one node to another.
class TravelNodeRoute
{
public:
    TravelNodeRoute() {}
    TravelNodeRoute(std::vector<TravelNode*> nodes1, std::vector<std::shared_ptr<TravelNode>> tempNodes1 = {})
        : nodes(std::move(nodes1)), tempNodes(std::move(tempNodes1))
    {
    }

    bool isEmpty() { return nodes.empty(); }

    bool hasNode(TravelNode* node)
    {
        return findNode(node) != nodes.end();
    }
    float getTotalDistance();
    // The time of the route in seconds, or -1 when the bot cannot use one of the links (cmangos).
    float getTotalCost(Player* bot, uint32 cGold);

    std::vector<TravelNode*> getNodes() { return nodes; }

    // cmangos A->B routing (ported from cmangos TravelNode.cpp:1236). Emits
    // NODE_AREA_TRIGGER / NODE_STATIC_PORTAL legs the cmangos movement layer
    // consumes.
    // bot: rebuild missing links in the graph (generation only). legUnit: the bot that walks the route;
    // a missing link on its own map is pathed with it into a local copy (runtime).
    TravelPath buildPath(
        std::vector<WorldPosition> pathToStart = {},
        std::vector<WorldPosition> pathToEnd = {},
        Unit* bot = nullptr,
        Unit* legUnit = nullptr);

    std::ostringstream const print();

private:
    std::vector<TravelNode*>::iterator findNode(TravelNode* node)
    {
        return std::find(nodes.begin(), nodes.end(), node);
    }
    std::vector<TravelNode*> nodes;
    std::vector<std::shared_ptr<TravelNode>> tempNodes;  // the PortalNodes that `nodes` can point to
};

// A node container to aid A* calculations with nodes.
class TravelNodeStub
{
public:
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

// The container of all nodes.
class TravelNodeMap
{
public:
    static TravelNodeMap& instance()
    {
        static TravelNodeMap instance;

        return instance;
    }

    TravelNode* addNode(WorldPosition pos,
                        std::string const preferedName = "Travel Node",
                        bool isImportant = false,
                        bool checkDuplicate = true,
                        bool transport = false,
                        uint32 transportId = 0);
    void removeNode(TravelNode* node);

    // The nodes that a game master adds or removes, in memory. The nodes around them get test links at once, so that
    // the bots can use the change. `unit` is on the map of the node: the path search uses its navmesh. The caller holds
    // m_nMapMtx (exclusive), also for SaveNodeChanges.
    TravelNode* InsertNode(WorldPosition pos, std::string const& name, Unit* unit);
    void DeleteNode(TravelNode* node, Unit* unit);
    // Write the added and removed nodes to the database, without the test links: the next server start makes the final
    // links, with the mob areas and the costs. Returns false when there is nothing to save.
    bool SaveNodeChanges();
    // Is this the node of a flight, ship, lift or portal?
    bool HasRide(TravelNode* node);

    // How many nodes and links there are: generated, manual, and all together.
    std::vector<std::string> GetStats();
    // The complete overview of the nodes, the links and the places of the game: titles, and values behind four spaces.
    std::vector<std::string> GetReport();
    // Places of the game data that have no node, or a node without a link.
    std::vector<std::string> GetMissingPlaces();

    // Get all nodes
    std::vector<TravelNode*> getNodes() { return nodes; }
    // transportEntry: when set, only nodes belonging to that transport
    // are returned (route starts for a bot standing on a boat/zeppelin).
    std::vector<TravelNode*> getNodes(WorldPosition pos, float range = -1, uint32 transportEntry = 0);

    // Find nearest node.
    TravelNode* getNode(TravelNode* sameNode)
    {
        for (auto& node : nodes)
        {
            if (node->getName() == sameNode->getName()
                && node->getPosition() == sameNode->getPosition())
                return node;
        }

        return nullptr;
    }

    TravelNode* getNode(WorldPosition pos,
                        std::vector<WorldPosition>& ppath,
                        Unit* bot = nullptr, float range = -1);
    TravelNode* getNode(WorldPosition pos, Unit* bot = nullptr,
                        float range = -1)
    {
        std::vector<WorldPosition> ppath;
        return getNode(pos, ppath, bot, range);
    }

    // Finds the best nodePath between two nodes (A* over the node graph). With `teleports` the route can
    // begin with one of these spells instead of a walk.
    // `failed` gets all nodes that a search without a result has reached.
    TravelNodeRoute GetNodeRoute(TravelNode* start, TravelNode* goal, Player* bot,
                                 std::vector<TeleportSpellTarget> const& teleports = {},
                                 FailedNodeSearch* failed = nullptr);

    // The teleport spells that the bot can cast now, and the nodes at their destinations.
    std::vector<TeleportSpellTarget> GetTeleportSpells(Player* bot);
    // The spell of a gameobject that teleports its user, otherwise 0.
    static uint32 GetPortalSpell(GameObjectTemplate const* portal);

    // Route selection shared by both resolvers: cycles the closest
    // candidate nodes on both ends and only accepts a route whose begin
    // and tail legs are proven walkable. startPath carries the caller's
    // mmap probe in (crop candidate for the begin leg) and the validated
    // dense begin leg out; endPath carries the dense tail leg out. Both
    // are left empty for on-transport routes, which cannot be
    // walk-validated from a moving deck. Callers hold m_nMapMtx (shared).
    TravelNodeRoute getRoute(WorldPosition startPos, WorldPosition endPos,
                             std::vector<WorldPosition>& startPath,
                             std::vector<WorldPosition>& endPath, Unit* unit);

    // Why the last getRoute on this thread returned empty (for the
    // route-resolution debug whisper).
    static std::string const& GetLastRouteFailReason();

    // True while Init generates nodes and paths, before any map runs. Only then may a path be planned
    // without the bot that walks it (with a temporary source on the base map): at runtime that source
    // would use the navmesh query of another map from this thread.
    bool IsGenerating() const { return generating; }
    // A shared lock for readers outside the route search.
    bool HasNodes()
    {
        std::shared_lock<std::shared_timed_mutex> guard(m_nMapMtx);
        return !nodes.empty();
    }

    // A place of the game data that should have a node.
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
    // The creatures that get a node, for the generator and for the report.
    static std::vector<Place> GetNpcPlaces();
    static std::vector<Place> GetPlaces();
    struct PlaceState
    {
        bool hasNode = false;
        bool hasLink = false;
    };
    // The caller holds m_nMapMtx.
    PlaceState FindPlace(Place const& place);

    void generateNpcNodes();
    void generateStartNodes();
    void generateAreaTriggerNodes();
    void generateNodes();
    void generateTransportNodes();
    void generateZoneMeanNodes();
    void generateElevatorNodes(uint32 entry, GameObjectTemplate const* data);
    void generatePortalNodes();
    void addManualNodes();
    // Add a node on the navmesh near the stop of a transport, linked to the stop (cmangos makeDockNode).
    void makeDockNode(TravelNode* node, WorldPosition pos, std::string const& dockName);
    // The stops for which the log already says that there is no dock.
    std::unordered_set<TravelNode const*> stopsWithoutDock;

    struct OldLink
    {
        TravelNode* from;
        TravelNode* to;
        TravelNodePath path;
    };
    struct OldLinks
    {
        std::vector<OldLink> walks;
        std::vector<OldLink> others;  // portals, rides and flights
    };

    // A full generation makes all links new. A new node that is a double of an old one is removed,
    // and the old one takes its place when it is a generated one.
    OldLinks RemoveLinks();
    void RemoveDoubleNodes(std::unordered_set<TravelNode*> const& oldNodes);
    // Generated nodes for something that is not in the game data any more. Manual nodes always stay, and the middle of
    // an area too, unless another one is near it.
    void RemoveStaleNodes(std::unordered_set<TravelNode*>& oldNodes, OldLinks& oldLinks);
    // The generator cannot make a lift of cmangos that the game data does not have.
    void RestoreManualLinks(std::vector<OldLink> const& oldLinks);
    // Not every old link can be made again: the map data is not the same. An old link comes back when there is no
    // other way between its nodes without a flight, and when it really arrives.
    void RestoreNeededLinks(std::vector<OldLink> const& oldLinks);
    // The points of an old link, from node to node. Empty when it does not arrive.
    std::vector<WorldPosition> GetWayOfOldLink(OldLink const& link);

    // On each map with one of these nodes.
    void SetMobAvoidArea(std::vector<TravelNode*> const& mapNodes);
    void generateWalkPathMap(uint32 mapId);
    void generateWalkPaths();
    void removeLowNodes(std::unordered_set<TravelNode*> const& oldNodes);
    void RemoveNodesWithoutLinks();
    void removeUselessPaths();
    void calculatePathCosts();
    void generateTaxiPaths();
    void generatePaths(std::unordered_set<TravelNode*> const& oldNodes, std::vector<OldLink> const& oldLinks);

    // Generation is not safe while the maps run: it uses and changes the navmesh of each map. The
    // command stores a request; the next server start generates before any map runs (Init).
    // Returns false when the request cannot be stored.
    static bool RequestGeneration();
    // Create every grid of each map with one of these nodes, with its navmesh tile (cmangos LoadMaps).
    void LoadMaps(std::vector<TravelNode*> const& mapNodes);

    void Init();

    void printMap();

    void printNodeStore();
    void saveNodeStore();
    void LoadNodeStore();
    void RepairLoadedPaths();

    void calcMapOffset();
    WorldPosition getMapOffset(uint32 mapId);

    // Taxi graph (BFS-based path lookup between taxi nodes)
    void InitTaxiGraph();
    std::vector<uint32> FindTaxiPath(uint32 fromNode, uint32 toNode);

    void BuildZoneIndex();
    void AddToZoneIndex(TravelNode* node);
    void PrecomputeReachability();

    // All nodes registered to a zone (post-BuildZoneIndex). Returns an
    // empty static vector for unknown zones.
    std::vector<TravelNode*> const& GetNodesInZone(uint32 zoneId) const;

    // cmangos A->B full-path resolver (ported from cmangos TravelNode.cpp:1894).
    // Returns a flat TravelPath (mmap probe first, then node-graph route).
    // `prefersFlight`: also looks for a route with a flight when the unit can walk, and takes it when that is faster.
    TravelPath getFullPath(WorldPosition startPos, WorldPosition endPos, Unit* unit = nullptr,
                           bool prefersFlight = false);

    std::shared_timed_mutex m_nMapMtx;

private:
    TravelNodeMap() = default;
    ~TravelNodeMap() = default;

    TravelNodeMap(TravelNodeMap const&) = delete;
    TravelNodeMap& operator=(TravelNodeMap const&) = delete;

    TravelNodeMap(TravelNodeMap&&) = delete;
    TravelNodeMap& operator=(TravelNodeMap&&) = delete;

    // Is the walk that a path search found faster than the route with a flight, ship or lift?
    static bool IsWalkFaster(TravelNodeRoute& route, WorldPosition startPos, WorldPosition endPos,
                             std::vector<WorldPosition> const& walkPath, std::vector<WorldPosition> const& startPath,
                             std::vector<WorldPosition> const& endPath, Unit* unit);

    // Taxi graph internals
    void BuildTaxiGraph();
    void ComputeAllPaths();
    std::unordered_map<uint32, uint32> BFS(uint32 startNode);
    std::vector<uint32> BuildPath(uint32 fromNode, uint32 toNode,
                                  std::unordered_map<uint32, uint32> const& parentMap);

    std::unordered_map<uint32, std::vector<uint32>> m_taxiGraph;
    std::map<uint32, std::map<uint32, std::vector<uint32>>>
        m_taxiPathCache;

    using NodeLink = std::pair<TravelNode*, TravelNode*>;

    // Link two nodes in both directions when a bot can walk between them and the link is not useless.
    bool LinkNodes(TravelNode* first, TravelNode* second, Unit* unit);
    // Link a node to the nodes around it that it has no link with. Returns the nodes that got a link.
    std::vector<TravelNode*> LinkToNearNodes(TravelNode* node, Unit* unit);
    // At the server start: make and save the links of the nodes that are not linked. All other links stay.
    void LinkNewNodes();
    // The links go in this transaction, together with what is in it already. It waits until all is saved.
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
    bool hasToGen = false;
    bool hasToFullGen = false;
};

#define sTravelNodeMap TravelNodeMap::instance()

#endif
