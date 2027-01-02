/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

// The path search of AzerothCore's PathGenerator with the rules of the cmangos PathFinder for a unit
// without a client. See BotPathGenerator.h.

#include "BotPathGenerator.h"
#include "BotMovementFlags.h"
#include "Creature.h"
#include "DetourCommon.h"
#include "Geometry.h"
#include "Log.h"
#include "Map.h"
#include "Metric.h"
#include "MoveShaper.h"
#include "Player.h"
#include "Playerbots.h"
#include "WorldGround.h"
#include "WorldSession.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <utility>

namespace
{
// A path up to this size is made on the stack: 592 yards, the default of
// Playerbots.BotPathGenerator.Search.World.MaxYards. A longer one gets its own memory.
constexpr uint32 STACK_PATH_SIZE = 148;

// In a dungeon a path longer than these distances gets two, three or four times the poly and point
// limits (cmangos PathFinder::BuildPolyPath).
constexpr float DUNGEON_PATH_DISTANCE_X2 = 100.0f;
constexpr float DUNGEON_PATH_DISTANCE_X3 = 200.0f;
constexpr float DUNGEON_PATH_DISTANCE_X4 = 300.0f;

// A point nearer than this to the line between its neighbours is removed, but not more than
// MAX_STRAIGHT_LINE_REMOVALS points in a row (cmangos LINE_FAULT, SKIP_POINT_LIMIT).
constexpr float STRAIGHT_LINE_TOLERANCE = 0.5f;
constexpr uint32 MAX_STRAIGHT_LINE_REMOVALS = 6;

// The cost of the ground near creatures, and of the ground where they notice the bot (NavMarks). The first pair
// is that of cmangos. The others are for the last try, when it runs out of nodes with the pair before it.
constexpr std::array<std::pair<float, float>, 3> MOB_AREA_COSTS = {{{5.0f, 20.0f}, {2.0f, 5.0f}, {1.0f, 1.0f}}};

// Detour counts the rest of a way with a price of 1 for a yard. When all prices are lower, the search believes more in
// the straight direction: it looks at fewer polys and gets farther, and the way is hardly longer. Lower for a plan,
// because that one goes far. The links of the travel nodes want the best way: no pull.
constexpr float PRICES_OF_MOVE = 0.7f;
constexpr float PRICES_OF_PLAN = 0.5f;

// One path does not go farther than about this. A search for a destination beyond it always runs out of nodes, and
// the next path goes on from its end. So it keeps the full cost, or a bot walks through all creatures on a long
// trip.
constexpr float LOWER_COST_MAX_DISTANCE = 600.0f;

// A piece of the navmesh with more polys than this is not a pocket (FindPocket). The top of a mountain can have
// several thousand.
constexpr size_t MAX_POCKET_POLYS = 16384;

// A piece with not more polys than this is a thing and not a place to walk (FindSpotBeside).
constexpr size_t MAX_THING_POLYS = 100;
// The floor behind a counter. A closed room has more.
constexpr size_t MAX_COUNTER_POLYS = 16;
constexpr float SAME_FLOOR_HEIGHT = 1.5f;
constexpr size_t MAX_POLYS_BESIDE = 128;

// A swimmer goes in a straight line where the water has no navmesh. The line is tested against the ground at these
// steps.
constexpr float SWIM_CHECK_STEP = 5.0f;
constexpr float SWIM_GROUND_TOLERANCE = 2.0f;

// Such a line can begin on land, or end there, when it is not longer than this. On a longer way the bot would go
// through the air. It takes the path along the surface and dives at the end of it (BuildPathWithDive).
constexpr float MAX_SWIM_LINE_FROM_LAND = 20.0f;

// An object under water can lie this much below the ground, as in cmangos.
constexpr float BELOW_SEA_FLOOR_MAX = 2.0f;
constexpr float START_BELOW_SEA_FLOOR_MAX = 10.0f;
constexpr float ABOVE_SEA_FLOOR = 0.1f;

// A unit less deep than this is at the surface: the search from there gives the same path.
constexpr float MIN_DEPTH_FOR_SURFACE_START = 1.0f;

// Down to a goal that is this far below the water surface, a path can end with a dive. In less depth the bot is near
// enough at the surface.
constexpr float MIN_DEPTH_FOR_DIVE = 2.0f;

// A bot at the water surface can float this far above it.
constexpr float FLOAT_HEIGHT = 1.0f;

// This near to the place above the goal, the way is straight down.
constexpr float DIVE_DOWN_RANGE = 3.0f;

// The navmesh is not as exact as the ground. A place farther below it than this is in the ground.
constexpr float MAX_DEPTH_BELOW_POLY = 1.0f;

// The path from the surface must end this much nearer to the destination than the path from the floor.
constexpr float MIN_SURFACE_PATH_GAIN = 1.0f;

// The smooth path runs in a circle when a step ends at one of this many last points: nearer to it
// than this distance in 2D and this height.
constexpr uint32 CIRCLE_CHECK_POINTS = 10;
constexpr float CIRCLE_POINT_DISTANCE = 0.2f;
constexpr float CIRCLE_POINT_HEIGHT = 1.0f;

// FindSmoothPath puts its points this far above the navmesh.
constexpr float SMOOTH_PATH_HEIGHT_OFFSET = 0.5f;

// A larger height difference between two points of the corner path is another floor.
constexpr float MAX_CORNER_PATH_HEIGHT_STEP = 2.0f * SMOOTH_PATH_STEP_SIZE;

/// Gives the memory of a search object back.
struct NavMeshQueryDeleter
{
    /// Frees the object.
    void operator()(dtNavMeshQuery* query) const { dtFreeNavMeshQuery(query); }
};

// The queries of each map, like the query of the core: a query is not thread safe, and a map runs on
// one thread at a time. ForgetMap removes the query of a map that is destroyed.
std::mutex navMeshQueriesLock;
/// The search objects of one map: for walking, for a last try and for travel nodes.
struct NavMeshQueries
{
    std::unique_ptr<dtNavMeshQuery, NavMeshQueryDeleter> normal;
    std::unique_ptr<dtNavMeshQuery, NavMeshQueryDeleter> lastTry;
    std::unique_ptr<dtNavMeshQuery, NavMeshQueryDeleter> travelNodeGeneration;
    WorldGround worldGround;
};
std::unordered_map<Map const*, NavMeshQueries> navMeshQueries;
}

// Blades Edge Arena Ropes normalization
namespace
{
constexpr float BLADE_EDGE_ROPE_SNAP_DIST = 1.5f;
constexpr float BLADE_EDGE_ROPE_SNAP_DIST2 = BLADE_EDGE_ROPE_SNAP_DIST * BLADE_EDGE_ROPE_SNAP_DIST;

/// A rope of the bridge in the Blade's Edge arena.
struct BladeEdgeArenaRope
{
    G3D::Vector3 Start;
    G3D::Vector3 End;
    float Sag;
};

static const std::array<BladeEdgeArenaRope, 2> BladeEdgeArenaRopes = {
    {{{6243.1523f, 267.53094f, 10.929295f}, {6245.9717f, 271.29346f, 10.879172f}, 0.43f},
     {{6234.3213f, 256.29733f, 11.002348f}, {6231.3247f, 252.58781f, 10.976968f}, 0.46f}}};

/// Is this point too far from the rope to the side?
bool IsOutsideExpandedXYBounds(G3D::Vector3 const& point, BladeEdgeArenaRope const& rope)
{
    float const minX = std::min(rope.Start.x, rope.End.x) - BLADE_EDGE_ROPE_SNAP_DIST;
    float const maxX = std::max(rope.Start.x, rope.End.x) + BLADE_EDGE_ROPE_SNAP_DIST;
    float const minY = std::min(rope.Start.y, rope.End.y) - BLADE_EDGE_ROPE_SNAP_DIST;
    float const maxY = std::max(rope.Start.y, rope.End.y) + BLADE_EDGE_ROPE_SNAP_DIST;

    return point.x < minX || point.x > maxX || point.y < minY || point.y > maxY;
}

/// The nearest point on a rope of the arena in the Blade's Edge Mountains.
bool GetClosestPointOnBladeEdgeArenaRope(G3D::Vector3 const& point, BladeEdgeArenaRope const& rope,
                                         G3D::Vector3& closestPoint)
{
    G3D::Vector3 const ropeVector = rope.End - rope.Start;

    float const ropeLength2XY = ropeVector.x * ropeVector.x + ropeVector.y * ropeVector.y;
    if (ropeLength2XY < 0.00001f)
    {
        return false;
    }

    G3D::Vector3 const pointVector = point - rope.Start;

    float t = (pointVector.x * ropeVector.x + pointVector.y * ropeVector.y) / ropeLength2XY;
    t = std::clamp(t, 0.0f, 1.0f);

    float const closestX = rope.Start.x + ropeVector.x * t;
    float const closestY = rope.Start.y + ropeVector.y * t;

    float const dx = point.x - closestX;
    float const dy = point.y - closestY;

    // If the point is already too far in XY, it cannot be within the 3D snap radius.
    if (dx * dx + dy * dy >= BLADE_EDGE_ROPE_SNAP_DIST2)
    {
        return false;
    }

    float const linearZ = rope.Start.z + (rope.End.z - rope.Start.z) * t;
    float const sagZ = rope.Sag * std::sin(M_PI * t);

    closestPoint = {closestX, closestY, linearZ - sagZ};
    return true;
}

/// Moves a point onto the nearest rope.
/// @return true when there is one near enough
bool TrySnapToBladeEdgeArenaRope(G3D::Vector3& point)
{
    bool snapped = false;
    float bestDist2 = BLADE_EDGE_ROPE_SNAP_DIST2;
    G3D::Vector3 bestPoint;

    for (BladeEdgeArenaRope const& rope : BladeEdgeArenaRopes)
    {
        if (IsOutsideExpandedXYBounds(point, rope))
        {
            continue;
        }

        G3D::Vector3 closestPoint;
        if (!GetClosestPointOnBladeEdgeArenaRope(point, rope, closestPoint))
        {
            continue;
        }

        float const dist2 = (point - closestPoint).squaredLength();
        if (dist2 < bestDist2)
        {
            bestDist2 = dist2;
            bestPoint = closestPoint;
            snapped = true;
        }
    }

    if (snapped)
    {
        point = bestPoint;
    }

    return snapped;
}
}

namespace
{
/// Whether a straight line through the water goes into the ground: under an island or the shore. A line that begins
/// under the ground is in a cave, or the bot is already where it should not be and has to get out.
bool GoesIntoGround(Map const* map, G3D::Vector3 const& start, G3D::Vector3 const& end)
{
    auto const isUnderGround = [map](G3D::Vector3 const& point)
    { return point.z < map->GetGridHeight(point.x, point.y) - SWIM_GROUND_TOLERANCE; };

    if (isUnderGround(start))
    {
        return false;
    }

    int const steps = int(std::ceil((end - start).length() / SWIM_CHECK_STEP));
    for (int i = 1; i <= steps; ++i)
    {
        if (isUnderGround(start + (end - start) * (float(i) / float(steps))))
        {
            return true;
        }
    }

    return false;
}
}

bool BotPathGenerator::EntersImpassable(Map const* map, G3D::Vector3 const& from, G3D::Vector3 const& to)
{
    G3D::Vector3 lastClear = to;
    return map->StopBeforeImpassable(from.x, from.y, from.z, lastClear.x, lastClear.y, lastClear.z);
}

// Most quest objects under water lie a little below the ground. cmangos still counts that as water
// (GridMap::getLiquidStatus); for this core there is no water there, so a bot would not dive to them.
G3D::Vector3 BotPathGenerator::RaiseToSeaFloor(WorldObject const* source, G3D::Vector3 const& point)
{
    return RaiseToSeaFloor(source, point, BELOW_SEA_FLOOR_MAX);
}

G3D::Vector3 BotPathGenerator::RaiseToSeaFloor(WorldObject const* source, G3D::Vector3 const& point, float maxDepth)
{
    Map const* map = source->GetMap();
    float const ground = map->GetGridHeight(point.x, point.y);
    if (point.z >= ground || point.z < ground - maxDepth)
    {
        return point;
    }

    G3D::Vector3 const raised(point.x, point.y, ground + ABOVE_SEA_FLOOR);
    bool const isInWater =
        map->IsInWater(source->GetPhaseMask(), raised.x, raised.y, raised.z, source->GetCollisionHeight());
    return isInWater ? raised : point;
}

dtNavMeshQuery const* BotPathGenerator::GetNavMeshQuery(Map const* map, dtNavMesh const* navMesh, SearchKind kind)
{
    if (!navMesh)
    {
        return nullptr;
    }

    std::lock_guard<std::mutex> guard(navMeshQueriesLock);

    // With the normal size a route through a city, up a tree house or into a mine can end halfway, and a bot has no
    // player who steers it around the dead end. So the last try looks at more. Different from cmangos, the links of the
    // travel nodes are made with more as well: that happens one time, before anybody plays, and all bots follow them.
    NavMeshQueries& queries = navMeshQueries[map];
    bool const isLastTry = kind == SearchKind::LastTry;
    bool const isNormal = kind == SearchKind::Normal;
    auto& query = isNormal ? queries.normal : isLastTry ? queries.lastTry : queries.travelNodeGeneration;
    if (!query)
    {
        query.reset(dtAllocNavMeshQuery());
        PathSearchLimits const& limits = sPlayerbotAIConfig.GetPathSearch(map->GetId());
        int const maxNodes = isNormal    ? limits.MaxNodes
                             : isLastTry ? limits.LastTryMaxNodes
                                         : sPlayerbotAIConfig.PathSearchTravelNodeMaxNodes;
        if (!query || dtStatusFailed(query->init(navMesh, maxNodes)))
        {
            query.reset();
            return nullptr;
        }
    }

    return query.get();
}

WorldGround& BotPathGenerator::GetWorldGround(Map const* map)
{
    std::lock_guard<std::mutex> guard(navMeshQueriesLock);
    return navMeshQueries[map].worldGround;
}

void BotPathGenerator::ForgetMap(Map const* map)
{
    std::lock_guard<std::mutex> guard(navMeshQueriesLock);
    navMeshQueries.erase(map);
}

void BotPathGenerator::EndTravelNodeGeneration()
{
    std::lock_guard<std::mutex> guard(navMeshQueriesLock);
    for (auto& [map, queries] : navMeshQueries)
    {
        queries.travelNodeGeneration.reset();
    }
}

namespace
{
/// The last way that a bot got through the core, and for what it asked.
struct LastWay
{
    ObjectGuid bot;
    uint32 time = 0;
    G3D::Vector3 start;
    G3D::Vector3 goal;
    G3D::Vector3 end;
    PathType type = PATHFIND_BLANK;
    Movement::PointsArray points;
};
// A map runs on one thread at a time, and the two questions for the same way follow directly after each other.
thread_local LastWay lastWay;

/// Gives the last way again when it is for the same move. A move is asked for two times: DispatchMovement tests it, and
/// then the core searches it again to walk it (PointMovementGenerator).
bool UseLastWay(ObjectGuid bot, PathGenerator& path)
{
    // The core stops the bot in between, so it can stand a little farther.
    constexpr float SAME_START = 0.5f;
    constexpr float SAME_GOAL = 0.01f;
    constexpr uint32 MAX_AGE_MS = 50;
    G3D::Vector3 const& start = path.GetStartPosition();
    G3D::Vector3 const& goal = path.GetEndPosition();
    bool const isSameGoal = (lastWay.goal - goal).length() < SAME_GOAL;
    bool const isItsEnd = (lastWay.end - goal).length() < SAME_GOAL;
    if (lastWay.bot != bot || GetMSTimeDiffToNow(lastWay.time) > MAX_AGE_MS || lastWay.points.size() < 2 ||
        (lastWay.start - start).length() > SAME_START || (!isSameGoal && !isItsEnd))
    {
        return false;
    }

    Movement::PointsArray points = lastWay.points;
    points.front() = start;
    // Who asks for the end of a part of a way gets a whole way.
    PathType const type = isSameGoal ? lastWay.type : PATHFIND_NORMAL;
    return path.SetPath(std::move(points), lastWay.end, type);
}
}  // namespace

bool BotPathGenerator::CalculateFor(WorldObject const* source, PathGenerator& path, bool forceDest)
{
    Player const* player = source->ToPlayer();
    if (!player || !player->GetSession())
    {
        return false;
    }

    // A SelfBot has a client, but the client does not steer it.
    if (!player->GetSession()->IsHeadless() && !IsSelfBot(const_cast<Player*>(player)))
    {
        return false;
    }

    bool const isUsualMove = !forceDest && !path.HasSlopeCheck() && !path.UsesStraightPath() && !path.UsesRaycast() &&
                             path.GetPointPathLimit() >= MAX_POINT_PATH_LENGTH;
    if (isUsualMove && UseLastWay(player->GetGUID(), path))
    {
        return true;
    }

    BotPathGenerator botPath(source);
    botPath.SetSlopeCheck(path.HasSlopeCheck());
    botPath.SetUseStraightPath(path.UsesStraightPath());
    botPath.SetUseRaycast(path.UsesRaycast());

    // The limit of the core is its own maximum unless a caller made it shorter.
    if (path.GetPointPathLimit() < MAX_POINT_PATH_LENGTH)
    {
        botPath.SetPointPathLimit(path.GetPointPathLimit());
    }

    G3D::Vector3 const& start = path.GetStartPosition();
    G3D::Vector3 const& end = path.GetEndPosition();
    if (!botPath.CalculatePath(start.x, start.y, start.z, end.x, end.y, end.z, forceDest))
    {
        return false;
    }

    G3D::Vector3 const actualEnd = botPath.GetActualEndPosition();
    PathType const type = botPath.GetPathType();
    bool const isWay = !(type & (PATHFIND_NOPATH | PATHFIND_SHORTCUT | PATHFIND_NOT_USING_PATH));
    if (isUsualMove && isWay)
    {
        lastWay = {player->GetGUID(), getMSTime(), start, end, actualEnd, type, botPath._pathPoints};
    }

    return path.SetPath(std::move(botPath._pathPoints), actualEnd, type);
}

BotPathGenerator::BotPathGenerator(WorldObject const* owner)
    : _maxPoints(uint32(sPlayerbotAIConfig.GetPathSearch(owner->GetMapId()).MaxYards / SMOOTH_PATH_STEP_SIZE)),
      _pathPolyRefs(_maxPoints, INVALID_POLYREF),
      _polyLength(0),
      _type(PATHFIND_BLANK),
      _useStraightPath(false),
      _forceDestination(false),
      _slopeCheck(false),
      _pointPathLimit(_maxPoints),
      _pathScale(1),
      _useRaycast(false),
      _ignoreNormalization(false),
      _endPosition(G3D::Vector3::zero()),
      _source(owner),
      _navMesh(nullptr),
      _navMeshQuery(nullptr)
{
    Map* map = _source->GetMap();
    MMapData& mmapData = map->GetMapCollisionData().GetMMapData();
    _navMesh = mmapData.GetNavMesh();
    _navMeshQuery = GetNavMeshQuery(map, _navMesh, SearchKind::Normal);
    if (!_navMeshQuery)
    {
        _navMeshQuery = mmapData.GetNavMeshQuery();
    }

    CreateFilter();
}

void BotPathGenerator::SetLastTry()
{
    UseLargeSearch(SearchKind::LastTry);
}

void BotPathGenerator::SetMustArrive()
{
    // Dungeons have no such marks (SetAvoidAreaAction), so the same search would run again.
    _canLowerCost = !_source->GetMap()->Instanceable();
}

void BotPathGenerator::SetTravelNodeGeneration()
{
    _maxPoints = uint32(sPlayerbotAIConfig.PathSearchTravelNodeMaxYards / SMOOTH_PATH_STEP_SIZE);
    _pointPathLimit = _maxPoints;
    _pathPolyRefs.assign(_maxPoints, INVALID_POLYREF);
    UseLargeSearch(SearchKind::TravelNodeGeneration);
}

void BotPathGenerator::UseLargeSearch(SearchKind kind)
{
    dtNavMeshQuery const* query = GetNavMeshQuery(_source->GetMap(), _navMesh, kind);
    if (!query)
    {
        return;
    }

    _navMeshQuery = query;
    _canLowerCost = true;
}

bool BotPathGenerator::CalculatePath(float destX, float destY, float destZ, bool forceDest)
{
    float x, y, z;
    _source->GetPosition(x, y, z);

    return CalculatePath(x, y, z, destX, destY, destZ, forceDest);
}

bool BotPathGenerator::CalculatePath(float x, float y, float z, float destX, float destY, float destZ, bool forceDest)
{
    if (!Acore::IsValidMapCoord(destX, destY, destZ) || !Acore::IsValidMapCoord(x, y, z))
    {
        return false;
    }

    METRIC_DETAILED_EVENT("mmap_events", "CalculatePath", "");

    G3D::Vector3 const dest = RaiseToSeaFloor(_source, G3D::Vector3(destX, destY, destZ));
    SetEndPosition(dest);

    G3D::Vector3 start = RaiseToSeaFloor(_source, G3D::Vector3(x, y, z));
    SetStartPosition(start);

    _forceDestination = forceDest;

    // make sure navMesh works - we can run on map w/o mmap
    // check if the start and end point have a .mmtile loaded (can we pass via not loaded tile on the way?)
    Unit const* _sourceUnit = _source->ToUnit();
    if (!_navMesh || !_navMeshQuery || (_sourceUnit && _sourceUnit->HasUnitState(UNIT_STATE_IGNORE_PATHFINDING)) ||
        !HaveTileOrTerrain(start) || !HaveTileOrTerrain(dest))
    {
        BuildShortcut();

        // Where the navmesh is missing there is no path, not a straight line through the geometry. A
        // unit that ignores pathfinding by its state still moves straight.
        bool const ignoresPathfinding = _sourceUnit && _sourceUnit->HasUnitState(UNIT_STATE_IGNORE_PATHFINDING);
        _type = ignoresPathfinding ? PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH) : PATHFIND_NOPATH;
        return true;
    }

    UpdateFilter();

    // A dive can take the bot some yards into the sea floor. A cave below the sea has a navmesh.
    G3D::Vector3 const seaFloor = RaiseToSeaFloor(_source, start, START_BELOW_SEA_FLOOR_MAX);
    if (seaFloor != start && GetPolyByLocation(start) == INVALID_POLYREF)
    {
        start = seaFloor;
        SetStartPosition(start);
    }

    BuildPolyPath(start, dest);

    if (_type & (PATHFIND_INCOMPLETE | PATHFIND_NOPATH))
    {
        BuildPathFromWaterSurface(start, dest);
    }

    if (_type & (PATHFIND_INCOMPLETE | PATHFIND_NOPATH))
    {
        BuildPathWithDive(start, dest);
    }

    if (_type & PATHFIND_NOPATH)
    {
        BuildPathFromOpenSea(start, dest);
    }

    return true;
}

BotPathGenerator::Result BotPathGenerator::TakeResult()
{
    Result result{std::move(_pathPoints), _actualEndPosition, _type, _isWayFound};
    Clear();
    return result;
}

void BotPathGenerator::PutBack(Result&& result)
{
    Clear();
    _pathPoints = std::move(result.points);
    _type = result.type;
    _isWayFound = result.isWayFound;
    SetActualEndPosition(result.end);
}

// The floor under water can be a piece of the navmesh without a link to the shore. For a unit on that
// floor the search starts there and does not get out, but the water surface above it has the link.
void BotPathGenerator::BuildPathFromWaterSurface(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos)
{
    Unit const* sourceUnit = _source->ToUnit();
    if (!sourceUnit || !sourceUnit->CanSwim() || _useRaycast)
    {
        return;
    }

    LiquidData const liquid = _source->GetMap()->GetLiquidData(_source->GetPhaseMask(), startPos.x, startPos.y,
                                                               startPos.z, _source->GetCollisionHeight(), {});
    if (liquid.Status == LIQUID_MAP_NO_WATER || !(liquid.Flags & (MAP_LIQUID_TYPE_WATER | MAP_LIQUID_TYPE_OCEAN)) ||
        liquid.Level - startPos.z < MIN_DEPTH_FOR_SURFACE_START)
    {
        return;
    }

    Result floor = TakeResult();
    SetActualEndPosition(endPos);
    BuildPolyPath(G3D::Vector3(startPos.x, startPos.y, liquid.Level), endPos);

    // Without a path from the floor, any path is better.
    bool const closer = (floor.type & PATHFIND_NOPATH) ||
                        (_actualEndPosition - endPos).length() + MIN_SURFACE_PATH_GAIN < (floor.end - endPos).length();
    if ((_type & (PATHFIND_NOPATH | PATHFIND_SHORTCUT | PATHFIND_NOT_USING_PATH)) || !closer)
    {
        PutBack(std::move(floor));
        return;
    }

    // Swim up first. The path starts at the surface.
    _pathPoints.insert(_pathPoints.begin(), startPos);
}

// The goal can be on such a piece of the floor too, or away from the navmesh. A bot in the water near it swims there in
// a straight line. Other bots go to the place at the surface above the goal, then down.
void BotPathGenerator::BuildPathWithDive(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos)
{
    Unit const* sourceUnit = _source->ToUnit();
    if (!sourceUnit || !sourceUnit->CanSwim() || _useRaycast)
    {
        return;
    }

    Map* map = _source->GetMap();
    uint32 const phaseMask = _source->GetPhaseMask();
    float const collisionHeight = _source->GetCollisionHeight();
    LiquidData const liquid = map->GetLiquidData(phaseMask, endPos.x, endPos.y, endPos.z, collisionHeight, {});
    if (liquid.Status == LIQUID_MAP_NO_WATER || !(liquid.Flags & (MAP_LIQUID_TYPE_WATER | MAP_LIQUID_TYPE_OCEAN)) ||
        liquid.Level - endPos.z < MIN_DEPTH_FOR_DIVE)
    {
        return;
    }

    // Not through the ground, and not through a wall. Straight down also through the deck of a sunken ship: the navmesh
    // has no way into it, and cmangos moves each bot in the water in a straight line without a check.
    auto const isFree = [&](G3D::Vector3 const& from)
    {
        return !GoesIntoGround(map, from, endPos) && !EntersImpassable(map, from, endPos) &&
               ((from - endPos).xy().length() < DIVE_DOWN_RANGE ||
                map->isInLineOfSight(from.x, from.y, from.z, endPos.x, endPos.y, endPos.z, phaseMask,
                                     LINEOFSIGHT_CHECK_VMAP, VMAP::ModelIgnoreFlags::Nothing));
    };

    if ((endPos - startPos).length() < MAX_DIVE_DISTANCE &&
        map->IsInWater(phaseMask, startPos.x, startPos.y, startPos.z - FLOAT_HEIGHT, collisionHeight) &&
        isFree(startPos))
    {
        _pathPoints = {startPos};
        AppendSwimPath(endPos);
        _type = PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH);
        return;
    }

    G3D::Vector3 const surface(endPos.x, endPos.y, liquid.Level);
    if (!isFree(surface))
    {
        return;
    }

    Result old = TakeResult();
    SetActualEndPosition(surface);
    BuildPolyPath(startPos, surface);
    bool const isPath = !(_type & (PATHFIND_NOPATH | PATHFIND_SHORT | PATHFIND_SHORTCUT | PATHFIND_NOT_USING_PATH));
    bool const isPart = _type & PATHFIND_INCOMPLETE;
    auto const isNearerThan = [&](G3D::Vector3 const& place)
    { return (_actualEndPosition - endPos).length() + MIN_SURFACE_PATH_GAIN < (place - endPos).length(); };

    // A long way ends on the surface before the goal, and the next search goes on from there. Not when the first search
    // found the whole way, for example through a tunnel.
    if (isPath && isPart && !old.isWayFound && isNearerThan(startPos) &&
        ((old.type & PATHFIND_NOPATH) || isNearerThan(old.end)))
    {
        return;
    }

    if (!isPath || isPart)
    {
        PutBack(std::move(old));
        return;
    }

    AppendSwimPath(endPos);
}

// The open sea has no navmesh. As in cmangos (ResolveMovePath, PathFinder::BuildPolyPath) a bot swims from there to a
// goal that is near in a straight line, also through an island, the coast or ground where nobody may walk: this is the
// last way out for a bot at sea. To a goal farther away there is no path.
void BotPathGenerator::BuildPathFromOpenSea(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos)
{
    Unit const* sourceUnit = _source->ToUnit();
    if (!sourceUnit || !sourceUnit->CanSwim() || _useRaycast ||
        (endPos - startPos).length() > sPlayerbotAIConfig.SightDistance * 3.0f ||
        GetPolyByLocation(startPos) != INVALID_POLYREF)
    {
        return;
    }

    LiquidData const liquid = _source->GetMap()->GetLiquidData(_source->GetPhaseMask(), startPos.x, startPos.y,
                                                               startPos.z, _source->GetCollisionHeight(), {});
    if (!(liquid.Status & MAP_LIQUID_STATUS_IN_CONTACT) ||
        !(liquid.Flags & (MAP_LIQUID_TYPE_WATER | MAP_LIQUID_TYPE_OCEAN)) ||
        GetPolyByLocation(G3D::Vector3(startPos.x, startPos.y, liquid.Level)) != INVALID_POLYREF)
    {
        return;
    }

    Clear();
    _pathPoints = {startPos};
    AppendSwimPath(endPos);
    _type = PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH);
}

// A straight way through the water from the last point of the path. It has a point every few yards: two points that are
// far apart count as a line through the world (TravelPath::IsPathCheating).
void BotPathGenerator::AppendSwimPath(G3D::Vector3 const& endPos)
{
    G3D::Vector3 const from = _pathPoints.back();
    int const steps = std::max(1, int(std::ceil((endPos - from).length() / SWIM_CHECK_STEP)));
    for (int i = 1; i <= steps; ++i)
    {
        _pathPoints.push_back(from + (endPos - from) * (float(i) / float(steps)));
    }

    SetActualEndPosition(endPos);
}

dtPolyRef BotPathGenerator::GetPathPolyByPosition(dtPolyRef const* polyPath, uint32 polyPathSize, float const* point,
                                                  float* distance) const
{
    if (!polyPath || !polyPathSize)
    {
        return INVALID_POLYREF;
    }

    dtPolyRef nearestPoly = INVALID_POLYREF;
    float minDist = FLT_MAX;

    for (uint32 i = 0; i < polyPathSize; ++i)
    {
        float closestPoint[VERTEX_SIZE];
        if (dtStatusFailed(_navMeshQuery->closestPointOnPoly(polyPath[i], point, closestPoint, nullptr)))
        {
            continue;
        }

        float d = dtVdistSqr(point, closestPoint);
        if (d < minDist)
        {
            minDist = d;
            nearestPoly = polyPath[i];
        }

        if (minDist < 1.0f)  // shortcut out - close enough for us
        {
            break;
        }
    }

    if (distance)
    {
        *distance = dtMathSqrtf(minDist);
    }

    return (minDist < 3.0f) ? nearestPoly : INVALID_POLYREF;
}

dtPolyRef BotPathGenerator::GetPolyByLocation(float const* point, float* distance) const
{
    // first we check the current path
    // if the current path doesn't contain the current poly,
    // we need to use the expensive navMesh.findNearestPoly
    dtPolyRef polyRef = GetPathPolyByPosition(_pathPolyRefs.data(), _polyLength, point, distance);
    if (polyRef != INVALID_POLYREF)
    {
        return polyRef;
    }

    // we don't have it in our old path
    // try to get it by findNearestPoly()
    // first try with low search box
    // The search box is 5y, then 10y, in every direction. The filter excludes steep polys, so a start
    // or end point is often more than 3y from an allowed poly, and a 50y vertical box can pick a poly
    // on another floor.
    float extents[VERTEX_SIZE] = {5.0f, 5.0f, 5.0f};  // bounds of poly search area

    float closestPoint[VERTEX_SIZE] = {0.0f, 0.0f, 0.0f};
    if (dtStatusSucceed(_navMeshQuery->findNearestPoly(point, extents, &_filter, &polyRef, closestPoint)) &&
        polyRef != INVALID_POLYREF)
    {
        *distance = dtVdist(closestPoint, point);
        return polyRef;
    }

    // still nothing ..
    // try with bigger search box
    // Note that the extent should not overlap more than 128 polygons in the navmesh (see
    // dtNavMeshQuery::findNearestPoly)
    extents[0] = extents[1] = extents[2] = 10.0f;

    if (dtStatusSucceed(_navMeshQuery->findNearestPoly(point, extents, &_filter, &polyRef, closestPoint)) &&
        polyRef != INVALID_POLYREF)
    {
        *distance = dtVdist(closestPoint, point);
        return polyRef;
    }

    *distance = FLT_MAX;
    return INVALID_POLYREF;
}

dtPolyRef BotPathGenerator::GetPolyByLocation(G3D::Vector3 const& point) const
{
    float const position[VERTEX_SIZE] = {point.y, point.z, point.x};
    float distance = 0.0f;
    return GetPolyByLocation(position, &distance);
}

bool BotPathGenerator::SnapToNavMesh(G3D::Vector3& point) const
{
    if (!_navMesh || !_navMeshQuery || !HaveTile(point))
    {
        return false;
    }

    float const position[VERTEX_SIZE] = {point.y, point.z, point.x};
    float closestPoint[VERTEX_SIZE];
    dtPolyRef const poly = GetPolyByLocation(point);
    if (poly == INVALID_POLYREF ||
        dtStatusFailed(_navMeshQuery->closestPointOnPoly(poly, position, closestPoint, nullptr)))
    {
        return false;
    }

    point = G3D::Vector3(closestPoint[2], closestPoint[0], closestPoint[1]);
    return true;
}

bool BotPathGenerator::FindPocket(G3D::Vector3 const& point)
{
    return FindPocket(point, MAX_POCKET_POLYS);
}

bool BotPathGenerator::FindPocket(G3D::Vector3 const& point, size_t maxPolys)
{
    _pocket.clear();
    if (!_navMesh || !_navMeshQuery || !HaveTile(point))
    {
        return false;
    }

    std::vector<dtPolyRef> polys;
    if (dtPolyRef const poly = GetPolyByLocation(point); poly != INVALID_POLYREF)
    {
        polys.push_back(poly);
    }

    LiquidData const liquid = _source->GetMap()->GetLiquidData(_source->GetPhaseMask(), point.x, point.y, point.z,
                                                               _source->GetCollisionHeight(), {});
    if (liquid.Status & MAP_LIQUID_STATUS_IN_CONTACT)
    {
        if (dtPolyRef const poly = GetPolyByLocation(G3D::Vector3(point.x, point.y, liquid.Level));
            poly != INVALID_POLYREF)
        {
            polys.push_back(poly);
        }
    }

    return !polys.empty() && FloodPocket(std::move(polys), maxPolys);
}

// Follow all links from the polys until there are no new ones (a pocket), or too many (the rest of the world).
bool BotPathGenerator::FloodPocket(std::vector<dtPolyRef> open, size_t maxPolys)
{
    WorldGround& worldGround = GetWorldGround(_source->GetMap());
    // In lava or slime the bot may go where others may not (UpdateFilter): then the answers are not the same.
    bool const isUsualGround = _filter.getIncludeFlags() == (NAV_GROUND | NAV_WATER);
    auto const isWorld = [&](dtPolyRef poly) { return isUsualGround && worldGround.Contains(*_navMesh, poly); };
    _pocket = std::unordered_set<dtPolyRef>(open.begin(), open.end());
    if (std::ranges::any_of(open, isWorld))
    {
        _pocket.clear();
        return false;
    }

    while (!open.empty())
    {
        dtMeshTile const* tile = nullptr;
        dtPoly const* current = nullptr;
        _navMesh->getTileAndPolyByRefUnsafe(open.back(), &tile, &current);
        open.pop_back();

        for (uint32 link = current->firstLink; link != DT_NULL_LINK; link = tile->links[link].next)
        {
            dtPolyRef const next = tile->links[link].ref;
            if (next == INVALID_POLYREF)
            {
                continue;
            }

            dtMeshTile const* nextTile = nullptr;
            dtPoly const* nextPoly = nullptr;
            _navMesh->getTileAndPolyByRefUnsafe(next, &nextTile, &nextPoly);
            if (!_filter.passFilter(next, nextTile, nextPoly) || _pocket.contains(next))
            {
                continue;
            }

            bool const isNextWorld = isWorld(next);
            if (isNextWorld || _pocket.size() >= maxPolys)
            {
                if (isUsualGround && (isNextWorld || maxPolys >= MAX_POCKET_POLYS))
                {
                    for (dtPolyRef const poly : _pocket)
                    {
                        worldGround.Add(*_navMesh, poly);
                    }
                }

                _pocket.clear();
                return false;
            }

            _pocket.insert(next);
            open.push_back(next);
        }
    }

    return true;
}

bool BotPathGenerator::IsInPocket(G3D::Vector3 const& point) const
{
    return !_pocket.empty() && HaveTile(point) && _pocket.contains(GetPolyByLocation(point));
}

bool BotPathGenerator::FindSpotBeside(G3D::Vector3 const& start, G3D::Vector3& goal)
{
    if (!FindPocket(goal, MAX_THING_POLYS) || IsInPocket(start))
    {
        return false;
    }

    float const center[VERTEX_SIZE] = {goal.y, goal.z, goal.x};
    float const extents[VERTEX_SIZE] = {INTERACTION_DISTANCE, INTERACTION_DISTANCE, INTERACTION_DISTANCE};
    std::array<dtPolyRef, MAX_POLYS_BESIDE> polys;
    int count = 0;
    if (dtStatusFailed(_navMeshQuery->queryPolygons(center, extents, &_filter, polys.data(), &count, polys.size())))
    {
        return false;
    }

    struct Spot
    {
        float distance;
        dtPolyRef poly;
        G3D::Vector3 point;
    };
    std::vector<Spot> spots;
    for (int i = 0; i < count; ++i)
    {
        float closestPoint[VERTEX_SIZE];
        if (_pocket.contains(polys[i]) ||
            dtStatusFailed(_navMeshQuery->closestPointOnPoly(polys[i], center, closestPoint, nullptr)))
        {
            continue;
        }

        float const distance = dtVdist(center, closestPoint);
        if (distance <= INTERACTION_DISTANCE)
        {
            spots.push_back({distance, polys[i], {closestPoint[2], closestPoint[0], closestPoint[1]}});
        }
    }

    std::sort(spots.begin(), spots.end(),
              [](Spot const& first, Spot const& second) { return first.distance < second.distance; });

    // Not through a wall or a floor. The thing itself is in the way as well, so only buildings count.
    // The same height for a small and a tall bot.
    constexpr float EYE_HEIGHT = 2.0f;
    // The bankers of Stormwind are behind bars. Nobody has to see them for the bank, only to be near them.
    bool const isBehindCounter = _pocket.size() <= MAX_COUNTER_POLYS;
    std::optional<G3D::Vector3> hidden;
    for (Spot const& spot : spots)
    {
        if (FloodPocket({spot.poly}, MAX_THING_POLYS))
        {
            continue;
        }

        if (_source->GetMap()->isInLineOfSight(spot.point.x, spot.point.y, spot.point.z + EYE_HEIGHT, goal.x, goal.y,
                                               goal.z + EYE_HEIGHT, _source->GetPhaseMask(), LINEOFSIGHT_CHECK_VMAP,
                                               VMAP::ModelIgnoreFlags::M2))
        {
            goal = spot.point;
            return true;
        }

        if (isBehindCounter && !hidden && std::fabs(spot.point.z - goal.z) < SAME_FLOOR_HEIGHT)
        {
            hidden = spot.point;
        }
    }

    goal = hidden.value_or(goal);
    return hidden.has_value();
}

bool BotPathGenerator::FindGroundBelow(G3D::Vector3 const& start, float minDrop, float maxDrop, G3D::Vector3& ground)
{
    // As far as a jump goes.
    constexpr float RANGE = 15.0f;
    constexpr size_t MAX_POLYS_BELOW = 512;
    if (!FindPocket(start, MAX_THING_POLYS))
    {
        return false;
    }

    float const point[VERTEX_SIZE] = {start.y, start.z, start.x};
    float const center[VERTEX_SIZE] = {start.y, start.z - (minDrop + maxDrop) / 2.0f, start.x};
    float const extents[VERTEX_SIZE] = {RANGE, (maxDrop - minDrop) / 2.0f, RANGE};
    std::vector<dtPolyRef> polys(MAX_POLYS_BELOW);
    int count = 0;
    if (dtStatusFailed(_navMeshQuery->queryPolygons(center, extents, &_filter, polys.data(), &count, polys.size())))
    {
        return false;
    }

    std::vector<std::pair<float, dtPolyRef>> places;
    for (int i = 0; i < count; ++i)
    {
        float place[VERTEX_SIZE];
        if (!_pocket.contains(polys[i]) &&
            dtStatusSucceed(_navMeshQuery->closestPointOnPoly(polys[i], point, place, nullptr)) &&
            dtVdist2D(point, place) <= RANGE && point[1] - place[1] >= minDrop && point[1] - place[1] <= maxDrop)
        {
            places.emplace_back(dtVdist(point, place), polys[i]);
        }
    }

    std::sort(places.begin(), places.end());
    for (auto const& [distance, poly] : places)
    {
        // Not onto the next small thing.
        float place[VERTEX_SIZE];
        if (!FloodPocket({poly}, MAX_THING_POLYS) &&
            dtStatusSucceed(_navMeshQuery->closestPointOnPoly(poly, point, place, nullptr)))
        {
            ground = G3D::Vector3(place[2], place[0], place[1]);
            return true;
        }
    }

    return false;
}

dtStatus BotPathGenerator::FindPolys(dtPolyRef startPoly, dtPolyRef endPoly, float const* startPoint,
                                     float const* endPoint)
{
    dtStatus result = DT_FAILURE;
    // The mob areas make a path go around mobs, also when it begins or ends in such an area (as in cmangos).
    // With their full cost a search can spend its node pool outside of them, and end on the nearest cheap poly
    // (the hill above a cave, another level). The last try and the last walk of a journey (SetMustArrive) go
    // on with a lower cost then, and at last as on normal ground.
    bool const canLowerCost = _canLowerCost && dtVdist(startPoint, endPoint) < LOWER_COST_MAX_DISTANCE;
    for (auto const& [proximityCost, aggroCost] : MOB_AREA_COSTS)
    {
        _filter.setAreaCost(NAV_AREA_MOB_PROXIMITY, proximityCost);
        _filter.setAreaCost(NAV_AREA_MOB_AGGRO, aggroCost);
        dtQueryFilter const searchFilter = MakeSearchFilter();
        result = _navMeshQuery->findPath(startPoly,             // start polygon
                                         endPoly,               // end polygon
                                         startPoint,            // start position
                                         endPoint,              // end position
                                         &searchFilter,         // polygon search filter
                                         _pathPolyRefs.data(),  // [out] path
                                         (int*)&_polyLength,
                                         GetPolyPathLimit());  // max number of polygons in output path

        _isWayFound = !dtStatusDetail(result, DT_PARTIAL_RESULT);
        if (_isWayFound || !canLowerCost || !dtStatusDetail(result, DT_OUT_OF_NODES))
        {
            break;
        }
    }
    _filter.setAreaCost(NAV_AREA_MOB_PROXIMITY, MOB_AREA_COSTS[0].first);
    _filter.setAreaCost(NAV_AREA_MOB_AGGRO, MOB_AREA_COSTS[0].second);
    return result;
}

void BotPathGenerator::BuildPolyPath(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos)
{
    ApplyPathScale(startPos, endPos);
    _isWayFound = false;

    // *** getting start/end poly logic ***

    float distToStartPoly, distToEndPoly;
    float startPoint[VERTEX_SIZE] = {startPos.y, startPos.z, startPos.x};
    float endPoint[VERTEX_SIZE] = {endPos.y, endPos.z, endPos.x};

    dtPolyRef startPoly = GetPolyByLocation(startPoint, &distToStartPoly);
    dtPolyRef endPoly = GetPolyByLocation(endPoint, &distToEndPoly);

    _type = PathType(PATHFIND_NORMAL);

    // we have a hole in our mesh
    // make shortcut path and mark it as NOPATH ( with flying and swimming exception )
    // its up to caller how he will use this info
    if (startPoly == INVALID_POLYREF || endPoly == INVALID_POLYREF)
    {
        BuildShortcut();

        // A straight line is only valid in the air for a flyer, or through water
        // for a swimmer: both ends in water, or the end off the navmesh in water and in line of sight.
        // Everywhere else the navmesh has no path, so the result is NOPATH and not a line through the
        // geometry. A non-player source never shortcuts.
        bool shortcut = false;
        Unit const* sourceUnit = _source->ToUnit();
        if (sourceUnit && sourceUnit->IsPlayer())
        {
            if (sourceUnit->CanFly())
            {
                shortcut = true;
            }
            else if (sourceUnit->CanSwim())
            {
                Map const* map = _source->GetMap();
                uint32 const phaseMask = _source->GetPhaseMask();
                float const collisionHeight = _source->GetCollisionHeight();
                bool const startInWater =
                    map->IsInWater(phaseMask, startPos.x, startPos.y, startPos.z, collisionHeight);
                bool const endInWater = map->IsInWater(phaseMask, endPos.x, endPos.y, endPos.z, collisionHeight);
                bool const offMeshInWater =
                    (startPoly == INVALID_POLYREF && startInWater) || (endPoly == INVALID_POLYREF && endInWater);

                shortcut = offMeshInWater && !GoesIntoGround(map, startPos, endPos) &&
                           ((startInWater && endInWater) ||
                            ((endPos - startPos).length() < MAX_SWIM_LINE_FROM_LAND &&
                             map->isInLineOfSight(startPos.x, startPos.y, startPos.z + collisionHeight, endPos.x,
                                                  endPos.y, endPos.z + collisionHeight, phaseMask,
                                                  LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing)));
            }
        }

        _type = shortcut ? PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH) : PATHFIND_NOPATH;
        return;
    }

    // we may need a better number here
    bool startFarFromPoly = distToStartPoly > 7.0f;
    bool endFarFromPoly = distToEndPoly > 7.0f;

    // create a shortcut if the path begins or end too far
    // away from the desired path points.
    // swimming creatures should not use a shortcut
    // because exiting the water must be done following a proper path
    // we just need to remove/normalize paths between 2 adjacent points
    if (startFarFromPoly || endFarFromPoly)
    {
        bool buildShortcut = false;
        Unit const* _sourceUnit = _source->ToUnit();

        // A shortcut only when the far point is under water and the unit can
        // swim, or when the unit can fly; never for a falling unit, and never up to a higher end
        // point. A non-player source never shortcuts.
        if (_sourceUnit && _sourceUnit->IsPlayer())
        {
            G3D::Vector3 const& farPoint = startFarFromPoly ? startPos : endPos;
            if (_source->GetMap()->IsUnderWater(_source->GetPhaseMask(), farPoint.x, farPoint.y, farPoint.z,
                                                _source->GetCollisionHeight()))
            {
                buildShortcut = _sourceUnit->CanSwim() && !GoesIntoGround(_source->GetMap(), startPos, endPos) &&
                                ((endPos - startPos).length() < MAX_SWIM_LINE_FROM_LAND ||
                                 _source->GetMap()->IsInWater(_source->GetPhaseMask(), startPos.x, startPos.y,
                                                              startPos.z, _source->GetCollisionHeight()));
            }
            else
            {
                buildShortcut = _sourceUnit->CanFly();
            }

            if (endPos.z > startPos.z)
            {
                buildShortcut = false;
            }
        }

        if (buildShortcut)
        {
            BuildShortcut();
            _type = PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH);

            AddFarFromPolyFlags(startFarFromPoly, endFarFromPoly);

            return;
        }
        else
        {
            float closestPoint[VERTEX_SIZE];
            // we may want to use closestPointOnPolyBoundary instead
            if (dtStatusSucceed(_navMeshQuery->closestPointOnPoly(endPoly, endPoint, closestPoint, nullptr)))
            {
                dtVcopy(endPoint, closestPoint);
                SetActualEndPosition(G3D::Vector3(endPoint[2], endPoint[0], endPoint[1]));
            }

            _type = PathType(PATHFIND_INCOMPLETE);

            AddFarFromPolyFlags(startFarFromPoly, endFarFromPoly);
        }
    }

    RaiseOutOfGround(endPoly, endPoint);

    // *** poly path generating logic ***

    // start and end are on same polygon
    // handle this case as if they were 2 different polygons, building a line path split in some few points
    if (startPoly == endPoly && !_useRaycast)
    {
        _pathPolyRefs[0] = startPoly;
        _polyLength = 1;

        if (startFarFromPoly || endFarFromPoly)
        {
            _type = PathType(PATHFIND_INCOMPLETE);

            AddFarFromPolyFlags(startFarFromPoly, endFarFromPoly);
        }
        else
        {
            _type = PATHFIND_NORMAL;
        }

        BuildPointPath(startPoint, endPoint);
        return;
    }

    // look for startPoly/endPoly in current path
    /// @todo we can merge it with getPathPolyByPosition() loop
    bool startPolyFound = false;
    bool endPolyFound = false;
    uint32 pathStartIndex = 0;
    uint32 pathEndIndex = 0;

    if (_polyLength)
    {
        for (; pathStartIndex < _polyLength; ++pathStartIndex)
        {
            // here to catch few bugs
            if (_pathPolyRefs[pathStartIndex] == INVALID_POLYREF)
            {
                break;
            }

            if (_pathPolyRefs[pathStartIndex] == startPoly)
            {
                startPolyFound = true;
                break;
            }
        }

        for (pathEndIndex = _polyLength - 1; pathEndIndex > pathStartIndex; --pathEndIndex)
        {
            if (_pathPolyRefs[pathEndIndex] == endPoly)
            {
                endPolyFound = true;
                break;
            }
        }
    }

    // A straight line always needs the raycast: the old path can go around a gap that the line crosses (cmangos).
    if (startPolyFound && endPolyFound && !_useRaycast)
    {
        // we moved along the path and the target did not move out of our old poly-path
        // our path is a simple subpath case, we have all the data we need
        // just "cut" it out

        _polyLength = pathEndIndex - pathStartIndex + 1;
        memmove(_pathPolyRefs.data(), _pathPolyRefs.data() + pathStartIndex, _polyLength * sizeof(dtPolyRef));
    }
    // No reuse of the first part of an old path when the target moved out of it: that part still
    // points toward the old goal. A full new search follows.
    else
    {
        // either we have no path at all -> first run
        // or something went really wrong -> we aren't moving along the path to the target
        // just generate new path

        // free and invalidate old path data
        Clear();

        dtStatus dtResult;
        if (_useRaycast)
        {
            float hit = 0;
            float hitNormal[3];
            memset(hitNormal, 0, sizeof(hitNormal));

            dtResult = _navMeshQuery->raycast(startPoly, startPoint, endPoint, &_filter, &hit, hitNormal,
                                              _pathPolyRefs.data(), (int*)&_polyLength, GetPolyPathLimit());

            if (!_polyLength || dtStatusFailed(dtResult))
            {
                BuildShortcut();
                _type = PATHFIND_NOPATH;
                AddFarFromPolyFlags(startFarFromPoly, endFarFromPoly);
                return;
            }

            // raycast() sets hit to FLT_MAX if there is a ray between start and end
            if (hit != FLT_MAX)
            {
                float hitPos[3];

                // Walk back a bit from the hit point to make sure it's in the mesh (sometimes the point is actually
                // outside of the polygons due to float precision issues)
                hit *= 0.99f;
                dtVlerp(hitPos, startPoint, endPoint, hit);

                // if it fails again, clamp to poly boundary
                if (dtStatusFailed(_navMeshQuery->getPolyHeight(_pathPolyRefs[_polyLength - 1], hitPos, &hitPos[1])))
                {
                    _navMeshQuery->closestPointOnPolyBoundary(_pathPolyRefs[_polyLength - 1], hitPos, hitPos);
                }

                _pathPoints.resize(2);
                _pathPoints[0] = GetStartPosition();
                _pathPoints[1] = G3D::Vector3(hitPos[2], hitPos[0], hitPos[1]);

                NormalizePath();
                _type = PATHFIND_INCOMPLETE;
                AddFarFromPolyFlags(startFarFromPoly, false);
                return;
            }
            else
            {
                // clamp to poly boundary if we fail to get the height
                if (dtStatusFailed(
                        _navMeshQuery->getPolyHeight(_pathPolyRefs[_polyLength - 1], endPoint, &endPoint[1])))
                {
                    _navMeshQuery->closestPointOnPolyBoundary(_pathPolyRefs[_polyLength - 1], endPoint, endPoint);
                }

                _pathPoints.resize(2);
                _pathPoints[0] = GetStartPosition();
                _pathPoints[1] = G3D::Vector3(endPoint[2], endPoint[0], endPoint[1]);

                NormalizePath();
                if (startFarFromPoly || endFarFromPoly)
                {
                    _type = PathType(PATHFIND_INCOMPLETE);

                    AddFarFromPolyFlags(startFarFromPoly, endFarFromPoly);
                }
                else
                {
                    _type = PATHFIND_NORMAL;
                }
                return;
            }
        }
        else
        {
            dtResult = FindPolys(startPoly, endPoly, startPoint, endPoint);
        }

        if (!_polyLength || dtStatusFailed(dtResult))
        {
            // only happens if we passed bad data to findPath(), or navmesh is messed up
            LOG_ERROR("movement", "BotPathGenerator::BuildPolyPath: {} Path Build failed: 0 length path",
                      _source->GetGUID().ToString());
            BuildShortcut();
            _type = PATHFIND_NOPATH;
            return;
        }
    }

    if (!_polyLength)
    {
        LOG_ERROR("movement", "BotPathGenerator::BuildPolyPath: {} Path Build failed: 0 length path",
                  _source->GetGUID().ToString());
        BuildShortcut();
        _type = PATHFIND_NOPATH;
        return;
    }

    // by now we know what type of path we can get
    if (_pathPolyRefs[_polyLength - 1] == endPoly && !(_type & PATHFIND_INCOMPLETE))
    {
        _type = PATHFIND_NORMAL;
    }
    else
    {
        _type = PATHFIND_INCOMPLETE;
    }

    AddFarFromPolyFlags(startFarFromPoly, endFarFromPoly);

    // A path that does not reach the end poly ends on its last poly, as in cmangos
    // (PathFinder::findSmoothPath clamps the end to the last poly). Without this the point path of a
    // one-poly path ends at the destination itself: a straight line through the geometry from the
    // nearest point that the unit can reach.
    dtPolyRef const lastPoly = _pathPolyRefs[_polyLength - 1];
    if (lastPoly != endPoly)
    {
        float closestPoint[VERTEX_SIZE];
        if (dtStatusSucceed(_navMeshQuery->closestPointOnPoly(lastPoly, endPoint, closestPoint, nullptr)))
        {
            dtVcopy(endPoint, closestPoint);
        }
    }

    // generate the point-path out of our up-to-date poly-path
    BuildPointPath(startPoint, endPoint);
}

dtQueryFilter BotPathGenerator::MakeSearchFilter() const
{
    dtQueryFilter filter = _filter;
    if (sTravelNodeMap.IsGenerating())
    {
        return filter;
    }

    float const part = _isPlan ? PRICES_OF_PLAN : PRICES_OF_MOVE;
    for (int i = 0; i < DT_MAX_AREAS; ++i)
    {
        filter.setAreaCost(i, _filter.getAreaCost(i) * part);
    }

    return filter;
}

uint32 BotPathGenerator::FindPoints(float const* startPoint, float const* endPoint, float* points, uint32 maxPoints,
                                    dtStatus& result, bool& isShaped)
{
    // The slope check looks at each small step along the ground.
    if (!_slopeCheck)
    {
        std::vector<dtPolyRef> const polys(_pathPolyRefs.begin(), _pathPolyRefs.begin() + _polyLength);
        std::vector<NavPoint> const shaped =
            MoveShaper(*_navMesh, *_navMeshQuery, _filter).Shape(startPoint, endPoint, polys);
        isShaped = !shaped.empty();
        if (isShaped)
        {
            uint32 const count = std::min<uint32>(shaped.size(), maxPoints);
            std::copy_n(shaped.front().data(), count * VERTEX_SIZE, points);
            result = DT_SUCCESS;
            return count;
        }
    }

    // Over a jump, and with the slope check: many small steps along the ground.
    int count = 0;
    result = FindSmoothPath(startPoint, endPoint, _pathPolyRefs.data(), _polyLength, points, &count, maxPoints);
    return static_cast<uint32>(count);
}

void BotPathGenerator::TakePoints(float const* points, uint32 count, bool isShaped)
{
    _pathPoints.clear();
    for (uint32 i = 0; i < count; ++i)
    {
        float const* point = &points[i * VERTEX_SIZE];
        _pathPoints.emplace_back(point[2], point[0], point[1]);
    }

    if (!isShaped)
    {
        RemoveStraightLinePoints();
    }

    NormalizePath();
}

void BotPathGenerator::BuildPointPath(float const* startPoint, float const* endPoint)
{
    uint32 const pointPathLimit = GetPointPathLimit();

    // A long path needs more points than the buffer on the stack holds.
    float pathPointsBuffer[STACK_PATH_SIZE * VERTEX_SIZE];
    std::vector<float> largePathPoints;
    float* pathPoints = pathPointsBuffer;
    if (pointPathLimit > STACK_PATH_SIZE)
    {
        largePathPoints.resize(pointPathLimit * VERTEX_SIZE);
        pathPoints = largePathPoints.data();
    }

    uint32 pointCount = 0;
    dtStatus dtResult = DT_FAILURE;
    bool isShaped = false;
    if (_useRaycast)
    {
        // _straightLine uses raycast and it currently doesn't support building a point path, only a 2-point path with
        // start and hitpoint/end is returned
        LOG_ERROR("movement", "BotPathGenerator::BuildPointPath() called with _useRaycast for unit {}",
                  _source->GetGUID().ToString());
        BuildShortcut();
        _type = PATHFIND_NOPATH;
        return;
    }
    else if (_useStraightPath)
    {
        dtResult = _navMeshQuery->findStraightPath(startPoint,            // start position
                                                   endPoint,              // end position
                                                   _pathPolyRefs.data(),  // current path
                                                   _polyLength,           // lenth of current path
                                                   pathPoints,            // [out] path corner points
                                                   nullptr,               // [out] flags
                                                   nullptr,               // [out] shortened path
                                                   (int*)&pointCount,
                                                   pointPathLimit);  // maximum number of points/polygons to use
    }
    else
    {
        pointCount = FindPoints(startPoint, endPoint, pathPoints, pointPathLimit, dtResult, isShaped);
    }

    // Special case with start and end positions very close to each other
    if (_polyLength == 1 && pointCount == 1 && !(dtResult & DT_SLOPE_TOO_STEEP))
    {
        // First point is start position, append end position
        dtVcopy(&pathPoints[1 * VERTEX_SIZE], endPoint);
        pointCount++;
    }
    else if (pointCount >= 2 && pointCount >= pointPathLimit)
    {
        // The smooth path used all its points before the end of the poly path. The
        // points are a valid part of the path, so return them as a partial path, not as NOPATH.
        TakePoints(pathPoints, pointCount, isShaped);
        SetActualEndPosition(_pathPoints.back());
        _type = PathType((_type & ~PATHFIND_NORMAL) | PATHFIND_INCOMPLETE);
        return;
    }
    else if (pointCount < 2 || dtStatusFailed(dtResult))
    {
        // If its too steep, just return incomplete path.
        if (pointCount > 0 && dtResult & DT_SLOPE_TOO_STEEP)
        {
            _pathPoints.resize(pointCount);
            for (uint32 i = 0; i < pointCount; ++i)
            {
                _pathPoints[i] = G3D::Vector3(pathPoints[i * VERTEX_SIZE + 2], pathPoints[i * VERTEX_SIZE],
                                              pathPoints[i * VERTEX_SIZE + 1]);
            }

            NormalizePath();

            // first point is always our current location - we need the next one
            SetActualEndPosition(_pathPoints[pointCount - 1]);

            _type = PathType(_type | PATHFIND_INCOMPLETE);
            return;
        }

        // only happens if pass bad data to findStraightPath or navmesh is broken
        // single point paths can be generated here
        /// @todo check the exact cases
        BuildShortcut();
        _type = PathType(_type | PATHFIND_NOPATH);
        return;
    }

    TakePoints(pathPoints, pointCount, isShaped);

    // first point is always our current location - we need the next one
    SetActualEndPosition(_pathPoints.back());

    // force the given destination, if needed
    if (_forceDestination &&
        (!(_type & PATHFIND_NORMAL) || !InRange(GetEndPosition(), GetActualEndPosition(), 1.0f, 1.0f)))
    {
        // we may want to keep partial subpath
        if (Dist3DSqr(GetActualEndPosition(), GetEndPosition()) <
            0.3f * Dist3DSqr(GetStartPosition(), GetEndPosition()))
        {
            SetActualEndPosition(GetEndPosition());
            _pathPoints[_pathPoints.size() - 1] = GetEndPosition();
        }
        else
        {
            SetActualEndPosition(GetEndPosition());
            BuildShortcut();
        }

        _type = PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH);
    }
}

void BotPathGenerator::NormalizePath()
{
    if (_ignoreNormalization)
    {
        return;
    }

    // A shortcut has no polygons.
    auto const polys = _pathPolyRefs.begin();
    bool const crossesWater =
        _source->IsPlayer() && !_source->ToPlayer()->CanFly() &&
        (!_polyLength || std::any_of(polys, polys + _polyLength, [this](dtPolyRef poly) { return IsWater(poly); }));
    bool const snapBladeEdgeArenaRopes = _source->GetMapId() == MAP_BLADES_EDGE_ARENA;
    for (G3D::Vector3& point : _pathPoints)
    {
        if (snapBladeEdgeArenaRopes && TrySnapToBladeEdgeArenaRope(point))
        {
            continue;
        }

        float ground = INVALID_HEIGHT;
        _source->UpdateAllowedPositionZ(point.x, point.y, point.z, &ground);
        if (crossesWater)
        {
            SetWaterHeight(point, ground);
        }
    }
}

// The area can be a mark of NavMarks, the flag stays.
bool BotPathGenerator::IsWater(dtPolyRef poly) const
{
    uint16 flags = 0;
    return dtStatusSucceed(_navMesh->getPolyFlags(poly, &flags)) && (flags & NAV_WATER);
}

// The path ends at the height that was asked, also when that is inside a hill: a place at the own height of a bot that
// walks up a slope. The core only lifts it up to the head of a unit (NormalizePath). In the water a bot can dive.
void BotPathGenerator::RaiseOutOfGround(dtPolyRef poly, float* point) const
{
    float closestPoint[VERTEX_SIZE];
    if (IsWater(poly) || dtStatusFailed(_navMeshQuery->closestPointOnPoly(poly, point, closestPoint, nullptr)) ||
        point[1] >= closestPoint[1] - MAX_DEPTH_BELOW_POLY)
    {
        return;
    }

    // Not inside a hill but on a floor below the poly, for example in a cellar.
    float const floor = _source->GetMapHeight(point[2], point[0], point[1]);
    if (floor > INVALID_HEIGHT &&
        std::fabs(floor - point[1]) <= std::max(_source->GetCollisionHeight(), Z_OFFSET_FIND_HEIGHT))
    {
        return;
    }

    dtVcopy(point, closestPoint);
}

// The core lets every unit that can swim float with 59% of its height in the water, also with Water Walking. For its
// rules a player is only in the water from 75% on: it leaves the mount there, and keeps the aquatic form.
void BotPathGenerator::SetWaterHeight(G3D::Vector3& point, float ground) const
{
    Unit const* unit = _source->ToUnit();
    LiquidData const liquid =
        unit->GetMap()->GetLiquidData(unit->GetPhaseMask(), point.x, point.y, point.z, unit->GetCollisionHeight(), {});
    if (!(liquid.Status & MAP_LIQUID_STATUS_IN_CONTACT) ||
        !(liquid.Flags & (MAP_LIQUID_TYPE_WATER | MAP_LIQUID_TYPE_OCEAN)))
    {
        return;
    }

    // The ground can be a dock or stairs in the water: the liquid data only knows the terrain.
    float const swimDepth = BotMovementFlags::GetSwimDepth(unit);
    float const bed = std::max(liquid.DepthLevel, ground);
    if (BotMovementFlags::WalksOnWater(unit))
    {
        point.z = liquid.Level;
    }
    else if (liquid.Level - bed < swimDepth)
    {
        point.z = bed;
    }
    else
    {
        point.z = std::min(point.z, liquid.Level - swimDepth);
    }
}

void BotPathGenerator::BuildShortcut()
{
    Clear();

    // make two point path, our curr pos is the start, and dest is the end
    _pathPoints.resize(2);

    // set start and a default next position
    _pathPoints[0] = GetStartPosition();
    _pathPoints[1] = GetActualEndPosition();

    NormalizePath();

    _type = PATHFIND_SHORTCUT;
}
// Ground and water, never lava or slime, and never steep ground (the 50 to 60 degree slopes that the map
// generator tags), so the path keeps off steep mountainsides. poly.area == NavTerrain, so NAV_WATER is
// also the water area index. Deep water and the areas that NavMarks writes cost more.
void BotPathGenerator::CreateFilter()
{
    _filter.setIncludeFlags(NAV_GROUND | NAV_WATER);
    _filter.setExcludeFlags(NAV_MAGMA | NAV_SLIME | BOT_NAV_GROUND_STEEP);

    Unit const* unit = _source->ToUnit();
    _filter.setAreaCost(NAV_WATER, unit && BotMovementFlags::WalksOnWater(unit) ? 1.0f : 20.0f);
    _filter.setAreaCost(NAV_AREA_MOB_PROXIMITY, MOB_AREA_COSTS[0].first);
    _filter.setAreaCost(NAV_AREA_MOB_AGGRO, MOB_AREA_COSTS[0].second);

    UpdateFilter();
}

void BotPathGenerator::ApplyPathScale(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos)
{
    // A dungeon path winds through corridors, so it needs more polys and points for the same distance.
    // The limits grow with the distance, as in cmangos PathFinder::BuildPolyPath.
    _pathScale = 1;

    if (_source->GetMap()->IsDungeon())
    {
        float const distance = (endPos - startPos).length();

        if (distance > DUNGEON_PATH_DISTANCE_X4)
        {
            _pathScale = 4;
        }
        else if (distance > DUNGEON_PATH_DISTANCE_X3)
        {
            _pathScale = 3;
        }
        else if (distance > DUNGEON_PATH_DISTANCE_X2)
        {
            _pathScale = 2;
        }
    }

    if (_pathPolyRefs.size() < _maxPoints * _pathScale)
    {
        _pathPolyRefs.resize(_maxPoints * _pathScale, INVALID_POLYREF);
    }
}

void BotPathGenerator::RemoveStraightLinePoints()
{
    // cmangos PathFinder::BuildPointPath (option PathFinder.OptimizePath): remove a point that is on the
    // line between its neighbours in the XY plane, but keep at least every seventh point. As in cmangos,
    // a removed point reads as zero when it is the previous neighbour of the next point, so the next
    // point is almost always kept: about every second point of a straight run goes.
    if (_pathPoints.size() <= 2)
    {
        return;
    }

    G3D::Vector3 const removed = G3D::Vector3::zero();
    uint32 removedInRow = 0;

    for (size_t i = 1; i + 1 < _pathPoints.size(); ++i)
    {
        G3D::Vector3 const& point = _pathPoints[i];
        G3D::Vector3 const& prev = _pathPoints[i - 1];
        G3D::Vector3 const& next = _pathPoints[i + 1];

        float const lineDistance =
            (prev.y - next.y) * point.x + (next.x - prev.x) * point.y + (prev.x * next.y - next.x * prev.y);

        if (std::fabs(lineDistance) < STRAIGHT_LINE_TOLERANCE && removedInRow < MAX_STRAIGHT_LINE_REMOVALS)
        {
            _pathPoints[i] = removed;
            ++removedInRow;
        }
        else
        {
            removedInRow = 0;
        }
    }

    _pathPoints.erase(std::remove(_pathPoints.begin(), _pathPoints.end(), removed), _pathPoints.end());
}

void BotPathGenerator::RaiseToHill(WorldObject const* source, float x, float y, float& z)
{
    Unit const* unit = source->ToUnit();
    if (source->GetTransport() || (unit && unit->CanFly()))
    {
        return;
    }

    float const hill = source->GetMap()->GetGridHeight(x, y);
    if (hill <= z + std::max(source->GetCollisionHeight(), Z_OFFSET_FIND_HEIGHT))
    {
        return;
    }

    float const floor = source->GetMapHeight(x, y, z);
    if (floor <= INVALID_HEIGHT || hill - z < std::fabs(floor - z))
    {
        z = hill;
    }
}

bool BotPathGenerator::IsOnNavMesh(Map* map, G3D::Vector3 const& point, float range)
{
    dtNavMeshQuery const* navMeshQuery = map->GetMapCollisionData().GetMMapData().GetNavMeshQuery();
    if (!navMeshQuery)
    {
        return false;
    }

    dtQueryFilter filter;
    filter.setIncludeFlags(NAV_GROUND | NAV_WATER);
    filter.setExcludeFlags(NAV_MAGMA | NAV_SLIME | BOT_NAV_GROUND_STEEP);

    float const center[VERTEX_SIZE] = {point.y, point.z, point.x};
    float const extents[VERTEX_SIZE] = {range, range, range};
    float closestPoint[VERTEX_SIZE] = {0.0f, 0.0f, 0.0f};
    dtPolyRef polyRef = INVALID_POLYREF;
    return dtStatusSucceed(navMeshQuery->findNearestPoly(center, extents, &filter, &polyRef, closestPoint)) &&
           polyRef != INVALID_POLYREF;
}

void BotPathGenerator::UpdateFilter()
{
    // allow creatures to cheat and use different movement types if they are moved
    // forcefully into terrain they can't normally move in
    if (Unit const* _sourceUnit = _source->ToUnit())
    {
        if (_sourceUnit->IsInWater() || _sourceUnit->IsUnderWater())
        {
            uint16 includedFlags = _filter.getIncludeFlags();
            includedFlags |= GetNavTerrain(_source->GetPositionX(), _source->GetPositionY(), _source->GetPositionZ());

            _filter.setIncludeFlags(includedFlags);
        }

        /*if (Creature const* _sourceCreature = _source->ToCreature())
            if (_sourceCreature->IsInCombat() || _sourceCreature->IsInEvadeMode())
                _filter.setIncludeFlags(_filter.getIncludeFlags() | NAV_GROUND_STEEP);*/
    }
}

NavTerrain BotPathGenerator::GetNavTerrain(float x, float y, float z) const
{
    LiquidData const& liquidData =
        _source->GetMap()->GetLiquidData(_source->GetPhaseMask(), x, y, z, _source->GetCollisionHeight(), {});
    if (liquidData.Status == LIQUID_MAP_NO_WATER)
    {
        return NAV_GROUND;
    }

    // Each mark by itself: deep sea has two, ocean and dark water.
    if (liquidData.Flags & (MAP_LIQUID_TYPE_WATER | MAP_LIQUID_TYPE_OCEAN))
    {
        return NAV_WATER;
    }

    if (liquidData.Flags & MAP_LIQUID_TYPE_MAGMA)
    {
        return NAV_MAGMA;
    }

    if (liquidData.Flags & MAP_LIQUID_TYPE_SLIME)
    {
        return NAV_SLIME;
    }

    return NAV_GROUND;
}

bool BotPathGenerator::HaveTile(G3D::Vector3 const& p) const
{
    int tx = -1, ty = -1;
    float point[VERTEX_SIZE] = {p.y, p.z, p.x};

    _navMesh->calcTileLoc(point, &tx, &ty);

    /// Workaround
    /// For some reason, often the tx and ty variables wont get a valid value
    /// Use this check to prevent getting negative tile coords and crashing on getTileAt
    if (tx < 0 || ty < 0)
    {
        return false;
    }

    return (_navMesh->getTileAt(tx, ty, 0) != nullptr);
}

// No tile is made for flat ground or deep water, such as the open sea. Such a place is a hole in the navmesh, as in
// cmangos: a unit that flies goes on in a straight line, and one that swims in the water.
bool BotPathGenerator::HaveTileOrTerrain(G3D::Vector3 const& p) const
{
    return HaveTile(p) || _source->GetMap()->GetGridHeight(p.x, p.y) > INVALID_HEIGHT;
}

uint32 BotPathGenerator::FixupCorridor(dtPolyRef* path, uint32 npath, uint32 maxPath, dtPolyRef const* visited,
                                       uint32 nvisited)
{
    int32 furthestPath = -1;
    int32 furthestVisited = -1;

    // Find furthest common polygon.
    for (int32 i = npath - 1; i >= 0; --i)
    {
        bool found = false;
        for (int32 j = nvisited - 1; j >= 0; --j)
        {
            if (path[i] == visited[j])
            {
                furthestPath = i;
                furthestVisited = j;
                found = true;
            }
        }
        if (found)
        {
            break;
        }
    }

    // If no intersection found just return current path.
    if (furthestPath == -1 || furthestVisited == -1)
    {
        return npath;
    }

    // Concatenate paths.

    // Adjust beginning of the buffer to include the visited.
    uint32 req = nvisited - furthestVisited;
    uint32 orig = uint32(furthestPath + 1) < npath ? furthestPath + 1 : npath;
    uint32 size = npath > orig ? npath - orig : 0;
    if (req + size > maxPath)
    {
        size = maxPath - req;
    }

    if (size)
    {
        memmove(path + req, path + orig, size * sizeof(dtPolyRef));
    }

    // Store visited
    for (uint32 i = 0; i < req; ++i)
    {
        path[i] = visited[(nvisited - 1) - i];
    }

    return req + size;
}

bool BotPathGenerator::GetSteerTarget(float const* startPos, float const* endPos, float minTargetDist,
                                      dtPolyRef const* path, uint32 pathSize, float* steerPos,
                                      unsigned char& steerPosFlag, dtPolyRef& steerPosRef)
{
    // Find steer target.
    static const uint32 MAX_STEER_POINTS = 3;
    float steerPath[MAX_STEER_POINTS * VERTEX_SIZE];
    unsigned char steerPathFlags[MAX_STEER_POINTS];
    dtPolyRef steerPathPolys[MAX_STEER_POINTS];
    uint32 nsteerPath = 0;
    dtStatus dtResult = _navMeshQuery->findStraightPath(startPos, endPos, path, pathSize, steerPath, steerPathFlags,
                                                        steerPathPolys, (int*)&nsteerPath, MAX_STEER_POINTS);
    if (!nsteerPath || dtStatusFailed(dtResult))
    {
        return false;
    }

    // Find vertex far enough to steer to.
    uint32 ns = 0;
    while (ns < nsteerPath)
    {
        // Stop at Off-Mesh link or when point is further than slop away.
        if ((steerPathFlags[ns] & DT_STRAIGHTPATH_OFFMESH_CONNECTION) ||
            !InRangeYZX(&steerPath[ns * VERTEX_SIZE], startPos, minTargetDist, 1000.0f))
        {
            break;
        }

        ns++;
    }
    // Failed to find good point to steer to.
    if (ns >= nsteerPath)
    {
        return false;
    }

    dtVcopy(steerPos, &steerPath[ns * VERTEX_SIZE]);
    steerPos[1] = startPos[1];  // keep Z value
    steerPosFlag = steerPathFlags[ns];
    steerPosRef = steerPathPolys[ns];

    return true;
}

// A step of FindSmoothPath goes past a corner that is nearer than the step size. Next to a wall the point
// then slides along the wall, and the next step brings it back, until the path is full. The path searches
// of the core and of cmangos have the same circle, but they return no path when the path is full.
// Returns true when the point is already one of the last points, and cuts the path at that point.
bool BotPathGenerator::RemoveCircle(float const* point, float const* smoothPath, uint32& pathSize) const
{
    for (uint32 back = 1; back <= std::min(CIRCLE_CHECK_POINTS, pathSize); ++back)
    {
        float const* previous = &smoothPath[(pathSize - back) * VERTEX_SIZE];
        if (InRangeYZX(previous, point, CIRCLE_POINT_DISTANCE, CIRCLE_POINT_HEIGHT))
        {
            pathSize -= back - 1;
            return true;
        }
    }

    return false;
}

// Adds the rest of the path without steps along the surface: the exact corners of the poly path, and
// points between them at the step size. This path cannot run in a circle. Returns the new path size.
uint32 BotPathGenerator::AppendCornerPath(float const* startPos, float const* endPos, dtPolyRef const* polys,
                                          uint32 polyCount, float* smoothPath, uint32 pathSize,
                                          uint32 maxPathSize) const
{
    std::vector<float> corners(maxPathSize * VERTEX_SIZE);
    int cornerCount = 0;
    if (dtStatusFailed(_navMeshQuery->findStraightPath(startPos, endPos, polys, polyCount, corners.data(), nullptr,
                                                       nullptr, &cornerCount, maxPathSize)))
    {
        return pathSize;
    }

    float from[VERTEX_SIZE];
    dtVcopy(from, startPos);
    from[1] -= SMOOTH_PATH_HEIGHT_OFFSET;

    float height = from[1];
    uint32 currentPoly = 0;

    // The first corner is the start position.
    for (int corner = 1; corner < cornerCount; ++corner)
    {
        float const* to = &corners[corner * VERTEX_SIZE];
        float const distance = dtVdist2D(from, to);
        if (distance < SMOOTH_PATH_SLOP)
        {
            continue;
        }

        uint32 const steps = uint32(std::ceil(distance / SMOOTH_PATH_STEP_SIZE));
        for (uint32 step = 1; step <= steps; ++step)
        {
            if (pathSize >= maxPathSize)
            {
                return pathSize;
            }

            float* point = &smoothPath[pathSize * VERTEX_SIZE];
            dtVlerp(point, from, to, float(step) / float(steps));

            // A corner has its exact height. Between two corners the ground is not a straight line, so
            // take the height of the poly under the point.
            for (uint32 i = currentPoly; step < steps && i < polyCount; ++i)
            {
                float polyHeight = 0.0f;
                if (dtStatusSucceed(_navMeshQuery->getPolyHeight(polys[i], point, &polyHeight)) &&
                    std::fabs(polyHeight - height) < MAX_CORNER_PATH_HEIGHT_STEP)
                {
                    point[1] = polyHeight;
                    currentPoly = i;
                    break;
                }
            }

            height = point[1];
            point[1] += SMOOTH_PATH_HEIGHT_OFFSET;
            ++pathSize;
        }

        dtVcopy(from, to);
    }

    return pathSize;
}

dtStatus BotPathGenerator::FindSmoothPath(float const* startPos, float const* endPos, dtPolyRef const* polyPath,
                                          uint32 polyPathSize, float* smoothPath, int* smoothPathSize,
                                          uint32 maxSmoothPathSize)
{
    *smoothPathSize = 0;
    uint32 nsmoothPath = 0;

    // A long path has more polys than the buffer on the stack holds.
    uint32 const maxPolys = std::max<uint32>(_maxPoints * _pathScale, polyPathSize);
    dtPolyRef polysBuffer[STACK_PATH_SIZE];
    std::vector<dtPolyRef> largePolys;
    dtPolyRef* polys = polysBuffer;
    if (maxPolys > STACK_PATH_SIZE)
    {
        largePolys.resize(maxPolys);
        polys = largePolys.data();
    }

    memcpy(polys, polyPath, sizeof(dtPolyRef) * polyPathSize);
    uint32 npolys = polyPathSize;

    float iterPos[VERTEX_SIZE], targetPos[VERTEX_SIZE];

    if (polyPathSize > 1)
    {
        // Pick the closest points on poly border
        if (dtStatusFailed(_navMeshQuery->closestPointOnPolyBoundary(polys[0], startPos, iterPos)))
        {
            return DT_FAILURE;
        }

        if (dtStatusFailed(_navMeshQuery->closestPointOnPolyBoundary(polys[npolys - 1], endPos, targetPos)))
        {
            return DT_FAILURE;
        }
    }
    else
    {
        // Case where the path is on the same poly
        dtVcopy(iterPos, startPos);
        dtVcopy(targetPos, endPos);
    }

    dtVcopy(&smoothPath[nsmoothPath * VERTEX_SIZE], iterPos);
    nsmoothPath++;

    // Move towards target a small advancement at a time until target reached or
    // when ran out of memory to store the path.
    while (npolys && nsmoothPath < maxSmoothPathSize)
    {
        // Find location to steer towards.
        float steerPos[VERTEX_SIZE];
        unsigned char steerPosFlag;
        dtPolyRef steerPosRef = INVALID_POLYREF;

        if (!GetSteerTarget(iterPos, targetPos, SMOOTH_PATH_SLOP, polys, npolys, steerPos, steerPosFlag, steerPosRef))
        {
            // It looks at the next corners only. At the border of a tile, small polys can put all of them next to the
            // point, and the path would end there. Go on along the exact corners.
            if (!_slopeCheck)
            {
                nsmoothPath =
                    AppendCornerPath(iterPos, targetPos, polys, npolys, smoothPath, nsmoothPath, maxSmoothPathSize);
            }
            break;
        }

        bool endOfPath = (steerPosFlag & DT_STRAIGHTPATH_END) != 0;
        bool offMeshConnection = (steerPosFlag & DT_STRAIGHTPATH_OFFMESH_CONNECTION) != 0;

        // Find movement delta.
        float delta[VERTEX_SIZE];
        dtVsub(delta, steerPos, iterPos);
        float len = dtMathSqrtf(dtVdot(delta, delta));
        // If the steer target is end of path or off-mesh link, do not move past the location.
        if ((endOfPath || offMeshConnection) && len < SMOOTH_PATH_STEP_SIZE)
        {
            len = 1.0f;
        }
        else
        {
            len = SMOOTH_PATH_STEP_SIZE / len;
        }

        float moveTgt[VERTEX_SIZE];
        dtVmad(moveTgt, iterPos, delta, len);

        // Move
        float result[VERTEX_SIZE];
        const static uint32 MAX_VISIT_POLY = 16;
        dtPolyRef visited[MAX_VISIT_POLY];

        uint32 nvisited = 0;
        if (dtStatusFailed(_navMeshQuery->moveAlongSurface(polys[0], iterPos, moveTgt, &_filter, result, visited,
                                                           (int*)&nvisited, MAX_VISIT_POLY)))
        {
            return DT_FAILURE;
        }
        npolys = FixupCorridor(polys, npolys, maxPolys, visited, nvisited);

        if (dtStatusFailed(_navMeshQuery->getPolyHeight(polys[0], result, &result[1])))
        {
            LOG_DEBUG("maps",
                      "BotPathGenerator::FindSmoothPath: Cannot find height at position X: {} Y: {} Z: {} for {}",
                      result[2], result[0], result[1], _source->GetGUID().ToString());
        }
        result[1] += 0.5f;
        dtVcopy(iterPos, result);

        bool canCheckSlope = _slopeCheck && (GetPathType() & ~(PATHFIND_NOT_USING_PATH));

        if (canCheckSlope && !IsSwimmableSegment(iterPos, steerPos) && !IsWalkableClimb(iterPos, steerPos))
        {
            nsmoothPath--;
            *smoothPathSize = nsmoothPath;
            return DT_FAILURE | DT_SLOPE_TOO_STEEP;
        }

        // Handle end of path and off-mesh links when close enough.
        if (endOfPath && InRangeYZX(iterPos, steerPos, SMOOTH_PATH_SLOP, 1.0f))
        {
            // Reached end of path.
            dtVcopy(iterPos, targetPos);
            if (nsmoothPath < maxSmoothPathSize)
            {
                dtVcopy(&smoothPath[nsmoothPath * VERTEX_SIZE], iterPos);
                nsmoothPath++;
            }
            break;
        }
        else if (offMeshConnection && InRangeYZX(iterPos, steerPos, SMOOTH_PATH_SLOP, 1.0f))
        {
            // Advance the path up to and over the off-mesh connection.
            dtPolyRef prevRef = INVALID_POLYREF;
            dtPolyRef polyRef = polys[0];
            uint32 npos = 0;
            while (npos < npolys && polyRef != steerPosRef)
            {
                prevRef = polyRef;
                polyRef = polys[npos];
                npos++;
            }

            for (uint32 i = npos; i < npolys; ++i)
            {
                polys[i - npos] = polys[i];
            }

            npolys -= npos;

            // Handle the connection.
            float connectionStartPos[VERTEX_SIZE], connectionEndPos[VERTEX_SIZE];
            if (dtStatusSucceed(_navMesh->getOffMeshConnectionPolyEndPoints(prevRef, polyRef, connectionStartPos,
                                                                            connectionEndPos)))
            {
                if (nsmoothPath < maxSmoothPathSize)
                {
                    dtVcopy(&smoothPath[nsmoothPath * VERTEX_SIZE], connectionStartPos);
                    nsmoothPath++;
                }
                // Move position at the other side of the off-mesh link.
                dtVcopy(iterPos, connectionEndPos);
                if (dtStatusFailed(_navMeshQuery->getPolyHeight(polys[0], iterPos, &iterPos[1])))
                {
                    return DT_FAILURE;
                }
                iterPos[1] += 0.5f;
            }
        }
        // The slope check looks at each step along the surface, so a path with that check keeps its steps.
        else if (!_slopeCheck && RemoveCircle(iterPos, smoothPath, nsmoothPath))
        {
            nsmoothPath =
                AppendCornerPath(iterPos, targetPos, polys, npolys, smoothPath, nsmoothPath, maxSmoothPathSize);
            break;
        }

        // Store results.
        if (nsmoothPath < maxSmoothPathSize)
        {
            dtVcopy(&smoothPath[nsmoothPath * VERTEX_SIZE], iterPos);
            nsmoothPath++;
        }
    }

    *smoothPathSize = nsmoothPath;

    // this is most likely a loop
    return nsmoothPath < _maxPoints * _pathScale ? DT_SUCCESS : DT_FAILURE;
}

bool BotPathGenerator::IsWalkableClimb(float const* v1, float const* v2) const
{
    return IsWalkableClimb(v1[2], v1[0], v1[1], v2[2], v2[0], v2[1]);
}

bool BotPathGenerator::IsWalkableClimb(float x, float y, float z, float destX, float destY, float destZ) const
{
    return PathGenerator::IsWalkableClimb(x, y, z, destX, destY, destZ, _source->GetCollisionHeight());
}

bool BotPathGenerator::InRangeYZX(float const* v1, float const* v2, float r, float h) const
{
    const float dx = v2[0] - v1[0];
    const float dy = v2[1] - v1[1];  // elevation
    const float dz = v2[2] - v1[2];
    return (dx * dx + dz * dz) < r * r && fabsf(dy) < h;
}

bool BotPathGenerator::InRange(G3D::Vector3 const& p1, G3D::Vector3 const& p2, float r, float h) const
{
    G3D::Vector3 d = p1 - p2;
    return (d.x * d.x + d.y * d.y) < r * r && fabsf(d.z) < h;
}

float BotPathGenerator::Dist3DSqr(G3D::Vector3 const& p1, G3D::Vector3 const& p2) const
{
    return (p1 - p2).squaredLength();
}

void BotPathGenerator::AddFarFromPolyFlags(bool startFarFromPoly, bool endFarFromPoly)
{
    if (startFarFromPoly)
    {
        _type = PathType(_type | PATHFIND_FARFROMPOLY_START);
    }
    if (endFarFromPoly)
    {
        _type = PathType(_type | PATHFIND_FARFROMPOLY_END);
    }
}

bool BotPathGenerator::IsSwimmableSegment(float const* v1, float const* v2, bool checkSwim) const
{
    return IsSwimmableSegment(v1[2], v1[0], v1[1], v2[2], v2[0], v2[1], checkSwim);
}

// Only for very short segments: it does not work on a long path that changes between land and water.
bool BotPathGenerator::IsSwimmableSegment(float x, float y, float z, float destX, float destY, float destZ,
                                          bool checkSwim) const
{
    Creature const* _sourceCreature = _source->ToCreature();
    return _source->GetMap()->IsInWater(_source->GetPhaseMask(), x, y, z, _source->GetCollisionHeight()) &&
           _source->GetMap()->IsInWater(_source->GetPhaseMask(), destX, destY, destZ, _source->GetCollisionHeight()) &&
           (!checkSwim || !_sourceCreature || _sourceCreature->CanSwim());
}
