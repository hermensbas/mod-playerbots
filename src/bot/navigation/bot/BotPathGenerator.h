/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BOTPATHGENERATOR_H
#define PLAYERBOTS_BOTPATHGENERATOR_H

#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include "MapDefines.h"
#include "MoveSplineInitArgs.h"
#include "NavMarks.h"
#include "PathGenerator.h"
#include <G3D/Vector3.h>
#include <algorithm>
#include <unordered_set>
#include <vector>

class Map;
class WorldGround;
class WorldObject;

/// The path search for a unit that no client steers (a bot or a SelfBot): the search of the core's
/// PathGenerator with the rules of the cmangos PathFinder. Nobody steers such a unit, so its path must be
/// valid on its own: no straight line where the navmesh has no path, a partial path ends on the navmesh, a
/// larger search, and no steep ground, lava or slime.
///
/// The core asks for the path of a bot through WorldObjectScript::CanCalculatePath (see CalculateFor), so
/// a PathGenerator with a bot as source gives the same path. Use this class directly to set its own
/// options, or to plan for a bot through another source.
class BotPathGenerator
{
public:
    /// `owner`: who will walk.
    explicit BotPathGenerator(WorldObject const* owner);

    /// Calculate the path of a bot or a SelfBot and set it in the generator of the core.
    /// Returns false for every other source, and when there is no path to set.
    static bool CalculateFor(WorldObject const* source, PathGenerator& path, bool forceDest);

    /// Calculate the path from owner to given destination
    /// return: true if new path was calculated, false otherwise (no change needed)
    bool CalculatePath(float destX, float destY, float destZ, bool forceDest = false);
    /// Searches the way between two places.
    /// @return false when a place is wrong
    bool CalculatePath(float x, float y, float z, float destX, float destY, float destZ, bool forceDest);

    // option setters - use optional

    /// when set, it skips paths with too high slopes (doesn't work with StraightPath enabled)
    void SetSlopeCheck(bool checkSlope) { _slopeCheck = checkSlope; }
    /// Only straight lines from corner to corner, and no smooth way.
    void SetUseStraightPath(bool useStraightPath) { _useStraightPath = useStraightPath; }
    /// How many points the way may have.
    void SetPointPathLimit(uint32 points) { _pointPathLimit = std::min(points, _maxPoints); }
    /// Looks only along a straight line, and does not search.
    void SetUseRaycast(bool useRaycast) { _useRaycast = useRaycast; }
    /// Set the Detour cost of a terrain type. It stays until it is set again.
    void SetNavTerrainCost(NavTerrain terrain, float cost) { _filter.setAreaCost(static_cast<uint8>(terrain), cost); }
    /// The largest search, and less cost for the ground near creatures. For a bot that would give up its trip
    /// otherwise: it takes many times as long.
    void SetLastTry();
    /// The search for the links of the travel nodes, with its own size (BotPathGenerator.Search.TravelNode.MaxNodes).
    void SetTravelNodeGeneration();
    /// For the plan of a journey: it goes far, so the search goes more straight to the goal.
    void SetPlan(bool isPlan) { _isPlan = isPlan; }
    /// For the last walk of a journey: when the search runs out of nodes, it goes on with less cost for the ground near
    /// creatures. In a mine or a camp nearly all ground is near one, and the goal is among them.
    void SetMustArrive();
    /// Keep the heights of the navmesh in the path. By default each point moves to the height where
    /// the source can stand (ground or water surface). A route that is planned for another unit
    /// through a temporary source keeps the navmesh heights.
    void SetIgnoreNormalization(bool ignore) { _ignoreNormalization = ignore; }

    /// The height of a player at this place in the water.
    void SetWaterHeight(G3D::Vector3& point, float ground) const;
    /// Whether a bot can walk on from here: the navmesh is not farther than `range`.
    static bool IsOnNavMesh(Map* map, G3D::Vector3 const& point, float range);
    /// Move `point` to the place where a search for it ends: the nearest one on the navmesh. False without one.
    bool SnapToNavMesh(G3D::Vector3& point) const;

    /// For the choice of a place: one inside a hill counts as the place on top of it, unless a floor below it is
    /// nearer (a cave), as in the cmangos core (TerrainInfo::GetHeightStatic). Our core only finds ground up to the
    /// head of the unit. The bot must see the place, or it can be the hill above its cave.
    static void RaiseToHill(WorldObject const* source, float x, float y, float& z);

    /// Whether `point` is on a small piece of the navmesh without a link to the rest (a roof, a ledge). No walk
    /// goes in or out. In the water that must be true for the surface as well, because a bot can dive from there.
    bool FindPocket(G3D::Vector3 const& point);
    /// Whether another point is on the same piece.
    [[nodiscard]] bool IsInPocket(G3D::Vector3 const& point) const;
    /// For a goal on a thing (the lid of a cauldron, a grave stone): no walk goes up there, but a bot can use it
    /// from the ground. Moves `goal` to the nearest spot beside it. False when that is not needed, or without one.
    bool FindSpotBeside(G3D::Vector3 const& start, G3D::Vector3& goal);
    /// For a bot that stands on such a thing (a rock, a fence, a tent): the nearest ground beside it that is between
    /// `minDrop` and `maxDrop` yards lower. False when the bot is not on a thing, or without such ground.
    bool FindGroundBelow(G3D::Vector3 const& start, float minDrop, float maxDrop, G3D::Vector3& ground);
    // From this near a swimmer goes to a place under water in a straight line.
    static constexpr float MAX_DIVE_DISTANCE = 100.0f;

    /// Does a straight line enter ground where nobody may walk? The walking maps leave such ground out, but a jump and
    /// a dive do not ask them. From inside such ground every way is free, as in the core.
    static bool EntersImpassable(Map const* map, G3D::Vector3 const& from, G3D::Vector3 const& to);

    /// The point on the sea floor when `point` is under water and a little below the ground, otherwise `point`.
    static G3D::Vector3 RaiseToSeaFloor(WorldObject const* source, G3D::Vector3 const& point);

    /// Free the search data of a map that is destroyed.
    static void ForgetMap(Map const* map);
    /// The same for the search of the travel nodes, on all maps, when the generation is done.
    static void EndTravelNodeGeneration();

    // result getters
    /// Where the way begins.
    [[nodiscard]] G3D::Vector3 const& GetStartPosition() const { return _startPosition; }
    /// The end of the way that was asked for.
    [[nodiscard]] G3D::Vector3 const& GetEndPosition() const { return _endPosition; }
    /// Where the way really ends.
    [[nodiscard]] G3D::Vector3 const& GetActualEndPosition() const { return _actualEndPosition; }

    /// The points of the way.
    [[nodiscard]] Movement::PointsArray const& GetPath() const { return _pathPoints; }

    /// What kind of way it is: complete, a part, or none.
    [[nodiscard]] PathType GetPathType() const { return _type; }

    /// Forgets the way.
    void Clear()
    {
        _polyLength = 0;
        _pathPoints.clear();
    }

private:
    // The core stops a path at 74 polys and 74 points (296 yards). A bot travels far, so it gets twice the points,
    // as in cmangos (Playerbots.BotPathGenerator.Search.World.MaxYards). The poly search takes half of this number: a
    // longer poly path needs more points than there are.
    uint32 _maxPoints;

    std::vector<dtPolyRef> _pathPolyRefs;  // detour polygon references, _maxPoints * _pathScale
    uint32 _polyLength;                    // number of polygons in the path

    Movement::PointsArray _pathPoints;  // our actual (x,y,z) path to the target
    PathType _type;                     // tells what kind of path this is

    bool _useStraightPath;      // type of path will be generated (do not use it for movement paths)
    bool _forceDestination;     // when set, we will always arrive at given point
    bool _slopeCheck;           // when set, it skips paths with too high slopes (doesn't work with _useStraightPath)
    uint32 _pointPathLimit;     // limit point path size; not more than _maxPoints
    uint32 _pathScale;          // multiplier of the path limits for a long dungeon path
    bool _useRaycast;           // use raycast if true for a straight line path
    bool _ignoreNormalization;  // keep the navmesh heights (see SetIgnoreNormalization)

    G3D::Vector3 _startPosition;      // {x, y, z} of current location
    G3D::Vector3 _endPosition;        // {x, y, z} of the destination
    G3D::Vector3 _actualEndPosition;  // {x, y, z} of the closest possible point to given destination

    WorldObject const* const _source;     // the object that is moving
    dtNavMesh const* _navMesh;            // the nav mesh
    dtNavMeshQuery const* _navMeshQuery;  // the nav mesh query used to find the path

    dtQueryFilter _filter;  // use single filter for all movements, update it when needed

    std::unordered_set<dtPolyRef> _pocket;  // the polys of the last FindPocket, empty when it found none
    bool _canLowerCost = false;
    bool _isPlan = false;
    bool _isWayFound = false;  // the search got to the end, also when the way is too long for one path

    // The query of a map for bots, or nullptr when it cannot be made.
    enum class SearchKind : uint8
    {
        Normal,
        LastTry,
        TravelNodeGeneration
    };
    /// A search object with more memory, one for each map and kind of search.
    static dtNavMeshQuery const* GetNavMeshQuery(Map const* map, dtNavMesh const* navMesh, SearchKind kind);
    /// The ground of this map that is no pocket.
    static WorldGround& GetWorldGround(Map const* map);
    /// Searches once more with a larger search.
    void UseLargeSearch(SearchKind kind);

    /// Where the way begins.
    void SetStartPosition(G3D::Vector3 const& point) { _startPosition = point; }
    /// Where the way should end.
    void SetEndPosition(G3D::Vector3 const& point)
    {
        _actualEndPosition = point;
        _endPosition = point;
    }
    /// Where the way really ends.
    void SetActualEndPosition(G3D::Vector3 const& point) { _actualEndPosition = point; }
    /// Puts the points on the ground or on the water.
    void NormalizePath();
    /// Allows more points for a longer way.
    void ApplyPathScale(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos);
    /// Takes points away that lie on a straight line.
    void RemoveStraightLinePoints();
    /// How many areas of the navmesh the way may have.
    [[nodiscard]] uint32 GetPolyPathLimit() const { return _maxPoints / 2 * _pathScale; }
    /// How many points the way may have.
    [[nodiscard]] uint32 GetPointPathLimit() const
    {
        return _pathScale > 1 ? _maxPoints * _pathScale : _pointPathLimit;
    }

    /// Is the step between these points low enough to walk?
    [[nodiscard]] bool IsWalkableClimb(float const* v1, float const* v2) const;
    /// Is the step between these points low enough to walk?
    [[nodiscard]] bool IsWalkableClimb(float x, float y, float z, float destX, float destY, float destZ) const;
    /// Is there water between these points? `checkSwim`: only when the unit can swim.
    [[nodiscard]] bool IsSwimmableSegment(float const* v1, float const* v2, bool checkSwim = true) const;
    /// Is there water between these points? `checkSwim`: only when the unit can swim.
    [[nodiscard]] bool IsSwimmableSegment(float x, float y, float z, float destX, float destY, float destZ,
                                          bool checkSwim = true) const;

    /// Are two points near each other: `r` to the side and `h` up or down?
    [[nodiscard]] bool InRange(G3D::Vector3 const& p1, G3D::Vector3 const& p2, float r, float h) const;
    /// The distance between two points, times itself.
    [[nodiscard]] float Dist3DSqr(G3D::Vector3 const& p1, G3D::Vector3 const& p2) const;
    /// Are two points of the navmesh near each other: `r` to the side and `h` up or down?
    bool InRangeYZX(float const* v1, float const* v2, float r, float h) const;

    /// The area of the way that is nearest to this point.
    dtPolyRef GetPathPolyByPosition(dtPolyRef const* polyPath, uint32 polyPathSize, float const* Point,
                                    float* Distance = nullptr) const;
    /// The area of the navmesh nearest to this point, or none.
    dtPolyRef GetPolyByLocation(float const* Point, float* Distance) const;
    /// The area of the navmesh nearest to this point, or none.
    dtPolyRef GetPolyByLocation(G3D::Vector3 const& point) const;
    /// Is this area water?
    [[nodiscard]] bool IsWater(dtPolyRef poly) const;
    /// Lifts a point that lies below its area.
    void RaiseOutOfGround(dtPolyRef poly, float* point) const;
    /// Is the bot in a small part of the navmesh without a way out? `maxPolys`: how large it may be.
    bool FindPocket(G3D::Vector3 const& point, size_t maxPolys);
    /// Collects all areas that can be reached from here.
    /// @return false when there are too many
    bool FloodPocket(std::vector<dtPolyRef> open, size_t maxPolys);

    /// What a search found, to compare it with another one.
    struct Result
    {
        Movement::PointsArray points;
        G3D::Vector3 end;
        PathType type;
        bool isWayFound;
    };

    /// Gives the way away, and forgets it.
    Result TakeResult();
    /// Takes a way back that somebody else had.
    void PutBack(Result&& result);
    /// Lifts a point below the sea floor onto it.
    static G3D::Vector3 RaiseToSeaFloor(WorldObject const* source, G3D::Vector3 const& point, float maxDepth);
    /// Is there a navmesh at this place?
    [[nodiscard]] bool HaveTile(G3D::Vector3 const& p) const;
    /// Is there a navmesh or ground at this place?
    [[nodiscard]] bool HaveTileOrTerrain(G3D::Vector3 const& p) const;

    /// The search of Detour, with the prices of a bot.
    dtStatus FindPolys(dtPolyRef startPoly, dtPolyRef endPoly, float const* startPoint, float const* endPoint);
    /// Searches the areas of the way.
    void BuildPolyPath(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos);
    /// Tries a way that begins on the surface, for a unit deep under water.
    void BuildPathFromWaterSurface(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos);
    /// Tries a way that ends with a dive.
    void BuildPathWithDive(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos);
    /// Tries a straight way through the open sea, where there is no navmesh.
    void BuildPathFromOpenSea(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos);
    /// Adds points for swimming to the end.
    void AppendSwimPath(G3D::Vector3 const& endPos);
    /// The same prices, but all lower, so that the search goes more to the goal.
    [[nodiscard]] dtQueryFilter MakeSearchFilter() const;
    /// Makes points out of the areas of the way.
    void BuildPointPath(float const* startPoint, float const* endPoint);
    /// Takes these points as the way, and puts them on the ground. `isShaped`: they are as they should be.
    void TakePoints(float const* points, uint32 count, bool isShaped);
    /// Makes the points of the way, room for `maxPoints` of them. `isShaped`: they need no more work.
    /// @return how many points there are
    uint32 FindPoints(float const* startPoint, float const* endPoint, float* points, uint32 maxPoints, dtStatus& result,
                      bool& isShaped);
    /// Makes a straight line.
    void BuildShortcut();

    /// Ground, water, lava or slime at this place.
    [[nodiscard]] NavTerrain GetNavTerrain(float x, float y, float z) const;
    /// Says where this unit may walk.
    void CreateFilter();
    /// Also allows the kind of water, lava or slime in which the unit already is.
    void UpdateFilter();

    // smooth path aux functions
    /// Joins the areas of the way with those that the last step went through.
    /// @return how many areas the way has now
    uint32 FixupCorridor(dtPolyRef* path, uint32 npath, uint32 maxPath, dtPolyRef const* visited, uint32 nvisited);
    /// The next corner of the way to walk to.
    /// @return false when there is none
    bool GetSteerTarget(float const* startPos, float const* endPos, float minTargetDist, dtPolyRef const* path,
                        uint32 pathSize, float* steerPos, unsigned char& steerPosFlag, dtPolyRef& steerPosRef);
    /// Makes many small steps along the areas, each one on the ground.
    dtStatus FindSmoothPath(float const* startPos, float const* endPos, dtPolyRef const* polyPath, uint32 polyPathSize,
                            float* smoothPath, int* smoothPathSize, uint32 smoothPathMaxSize);
    /// Cuts a circle out, when the way comes back to a point.
    /// @return true when it did
    bool RemoveCircle(float const* point, float const* smoothPath, uint32& pathSize) const;
    /// Goes on from corner to corner when the small steps do not work.
    uint32 AppendCornerPath(float const* startPos, float const* endPos, dtPolyRef const* polys, uint32 polyCount,
                            float* smoothPath, uint32 pathSize, uint32 maxPathSize) const;

    /// Marks a way that begins or ends beside the navmesh.
    void AddFarFromPolyFlags(bool startFarFromPoly, bool endFarFromPoly);
};

#endif
