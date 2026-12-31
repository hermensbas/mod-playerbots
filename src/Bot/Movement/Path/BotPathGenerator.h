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
#include "PathGenerator.h"
#include <G3D/Vector3.h>
#include <algorithm>
#include <unordered_set>
#include <vector>

class Map;
class WorldObject;

// Ground of 50 to 60 degrees. The map generator gives a steep poly this flag next to NAV_GROUND. Map data
// without the flag works too: a bot then also walks on steep ground.
constexpr uint16 BOT_NAV_GROUND_STEEP = NAV_UNUSED1;

// Detour areas that BotPathGenerator::MarkNavArea writes on walkable polys near mobs. Only the filter of
// BotPathGenerator gives them a cost, so a bot goes around mobs; the core ignores them.
enum NavArea : uint8
{
    NAV_AREA_MOB_PROXIMITY = 12,
    NAV_AREA_MOB_AGGRO     = 13
};

// The path search for a unit that no client steers (a bot or a SelfBot): the search of the core's
// PathGenerator with the rules of the cmangos PathFinder. Nobody steers such a unit, so its path must be
// valid on its own: no straight line where the navmesh has no path, a partial path ends on the navmesh, a
// larger search, and no steep ground, lava or slime.
//
// The core asks for the path of a bot through WorldObjectScript::CanCalculatePath (see CalculateFor), so
// a PathGenerator with a bot as source gives the same path. Use this class directly to set its own
// options, or to plan for a bot through another source.
class BotPathGenerator
{
    public:
        explicit BotPathGenerator(WorldObject const* owner);

        // Calculate the path of a bot or a SelfBot and set it in the generator of the core.
        // Returns false for every other source, and when there is no path to set.
        static bool CalculateFor(WorldObject const* source, PathGenerator& path, bool forceDest);

        // Calculate the path from owner to given destination
        // return: true if new path was calculated, false otherwise (no change needed)
        bool CalculatePath(float destX, float destY, float destZ, bool forceDest = false);
        bool CalculatePath(float x, float y, float z, float destX, float destY, float destZ, bool forceDest);

        // option setters - use optional

        // when set, it skips paths with too high slopes (doesn't work with StraightPath enabled)
        void SetSlopeCheck(bool checkSlope) { _slopeCheck = checkSlope; }
        void SetUseStraightPath(bool useStraightPath) { _useStraightPath = useStraightPath; }
        void SetPointPathLimit(uint32 points) { _pointPathLimit = std::min(points, _maxPoints); }
        void SetUseRaycast(bool useRaycast) { _useRaycast = useRaycast; }
        // Set the Detour cost of a terrain type. It stays until it is set again.
        void SetNavTerrainCost(NavTerrain terrain, float cost) { _filter.setAreaCost(static_cast<uint8>(terrain), cost); }
        // The largest search, and less cost for the ground near creatures. For a bot that would give up its trip
        // otherwise: it takes many times as long.
        void SetLastTry();
        // The search for the links of the travel nodes, with its own size (PathSearch.TravelNode.MaxNodes).
        void SetTravelNodeGeneration();
        // Keep the heights of the navmesh in the path. By default each point moves to the height where
        // the source can stand (ground or water surface). A route that is planned for another unit
        // through a temporary source keeps the navmesh heights.
        void SetIgnoreNormalization(bool ignore) { _ignoreNormalization = ignore; }

        // Mark the walkable navmesh polys within `range` of (x, y, z) on `map` with `area`. A mark only
        // replaces a lower area value, so marks never get weaker.
        // The marks stay on the map's navmesh for the whole uptime: tiles do not unload at runtime.
        static void MarkNavArea(Map* map, float x, float y, float z, NavArea area, float range);

        // The height of a player at this place in the water.
        void SetWaterHeight(G3D::Vector3& point, float ground) const;
        // Whether a bot can walk on from here: the navmesh is not farther than `range`.
        static bool IsOnNavMesh(Map* map, G3D::Vector3 const& point, float range);
        // Move `point` to the place where a search for it ends: the nearest one on the navmesh. False without one.
        bool SnapToNavMesh(G3D::Vector3& point) const;

        // For the choice of a place: one inside a hill counts as the place on top of it, unless a floor below it is
        // nearer (a cave), as in the cmangos core (TerrainInfo::GetHeightStatic). Our core only finds ground up to the
        // head of the unit. The bot must see the place, or it can be the hill above its cave.
        static void RaiseToHill(WorldObject const* source, float x, float y, float& z);

        // Whether `point` is on a small piece of the navmesh without a link to the rest (a roof, a ledge). No walk
        // goes in or out. In the water that must be true for the surface as well, because a bot can dive from there.
        bool FindPocket(G3D::Vector3 const& point);
        // Whether another point is on the same piece.
        [[nodiscard]] bool IsInPocket(G3D::Vector3 const& point) const;
        // For a goal on a thing (the lid of a cauldron, a grave stone): no walk goes up there, but a bot can use it
        // from the ground. Moves `goal` to the nearest spot beside it. False when that is not needed, or without one.
        bool FindSpotBeside(G3D::Vector3 const& start, G3D::Vector3& goal);
        // From this near a swimmer goes to a place under water in a straight line.
        static constexpr float MAX_DIVE_DISTANCE = 100.0f;

        // The point on the sea floor when `point` is under water and a little below the ground, otherwise `point`.
        static G3D::Vector3 RaiseToSeaFloor(WorldObject const* source, G3D::Vector3 const& point);

        // Free the search data of a map that is destroyed.
        static void ForgetMap(Map const* map);
        // The same for the search of the travel nodes, on all maps, when the generation is done.
        static void EndTravelNodeGeneration();

        // result getters
        [[nodiscard]] G3D::Vector3 const& GetStartPosition() const { return _startPosition; }
        [[nodiscard]] G3D::Vector3 const& GetEndPosition() const { return _endPosition; }
        [[nodiscard]] G3D::Vector3 const& GetActualEndPosition() const { return _actualEndPosition; }

        [[nodiscard]] Movement::PointsArray const& GetPath() const { return _pathPoints; }

        [[nodiscard]] PathType GetPathType() const { return _type; }

        void Clear()
        {
            _polyLength = 0;
            _pathPoints.clear();
        }

    private:
        // The core stops a path at 74 polys and 74 points (296 yards). A bot travels far, so it gets twice the points,
        // as in cmangos (Playerbots.PathSearch.Bot.MaxYards). The poly search takes half of this number: a longer poly
        // path needs more points than there are.
        uint32 _maxPoints;

        std::vector<dtPolyRef> _pathPolyRefs;       // detour polygon references, _maxPoints * _pathScale
        uint32 _polyLength;                         // number of polygons in the path

        Movement::PointsArray _pathPoints;  // our actual (x,y,z) path to the target
        PathType _type;                     // tells what kind of path this is

        bool _useStraightPath;  // type of path will be generated (do not use it for movement paths)
        bool _forceDestination; // when set, we will always arrive at given point
        bool _slopeCheck;       // when set, it skips paths with too high slopes (doesn't work with _useStraightPath)
        uint32 _pointPathLimit; // limit point path size; not more than _maxPoints
        uint32 _pathScale;      // multiplier of the path limits for a long dungeon path
        bool _useRaycast;       // use raycast if true for a straight line path
        bool _ignoreNormalization;   // keep the navmesh heights (see SetIgnoreNormalization)

        G3D::Vector3 _startPosition;        // {x, y, z} of current location
        G3D::Vector3 _endPosition;          // {x, y, z} of the destination
        G3D::Vector3 _actualEndPosition;    // {x, y, z} of the closest possible point to given destination

        WorldObject const* const _source;       // the object that is moving
        dtNavMesh const* _navMesh;              // the nav mesh
        dtNavMeshQuery const* _navMeshQuery;    // the nav mesh query used to find the path

        dtQueryFilter _filter;  // use single filter for all movements, update it when needed

        std::unordered_set<dtPolyRef> _pocket;  // the polys of the last FindPocket, empty when it found none
        bool _isLastTry = false;
        bool _isWayFound = false;  // the search got to the end, also when the way is too long for one path

        // The query of a map for bots, or nullptr when it cannot be made.
        enum class SearchKind : uint8
        {
            Normal,
            LastTry,
            TravelNodeGeneration
        };
        static dtNavMeshQuery const* GetNavMeshQuery(Map const* map, dtNavMesh const* navMesh, SearchKind kind);
        void UseLargeSearch(SearchKind kind);

        void SetStartPosition(G3D::Vector3 const& point) { _startPosition = point; }
        void SetEndPosition(G3D::Vector3 const& point) { _actualEndPosition = point; _endPosition = point; }
        void SetActualEndPosition(G3D::Vector3 const& point) { _actualEndPosition = point; }
        void NormalizePath();
        void ApplyPathScale(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos);
        void RemoveStraightLinePoints();
        [[nodiscard]] uint32 GetPolyPathLimit() const { return _maxPoints / 2 * _pathScale; }
        [[nodiscard]] uint32 GetPointPathLimit() const
        {
            return _pathScale > 1 ? _maxPoints * _pathScale : _pointPathLimit;
        }

        [[nodiscard]] bool IsWalkableClimb(float const* v1, float const* v2) const;
        [[nodiscard]] bool IsWalkableClimb(float x, float y, float z, float destX, float destY, float destZ) const;
        [[nodiscard]] bool IsSwimmableSegment(float const* v1, float const* v2, bool checkSwim = true) const;
        [[nodiscard]] bool IsSwimmableSegment(float x, float y, float z, float destX, float destY, float destZ, bool checkSwim = true) const;

        [[nodiscard]] bool InRange(G3D::Vector3 const& p1, G3D::Vector3 const& p2, float r, float h) const;
        [[nodiscard]] float Dist3DSqr(G3D::Vector3 const& p1, G3D::Vector3 const& p2) const;
        bool InRangeYZX(float const* v1, float const* v2, float r, float h) const;

        dtPolyRef GetPathPolyByPosition(dtPolyRef const* polyPath, uint32 polyPathSize, float const* Point, float* Distance = nullptr) const;
        dtPolyRef GetPolyByLocation(float const* Point, float* Distance) const;
        dtPolyRef GetPolyByLocation(G3D::Vector3 const& point) const;
        [[nodiscard]] bool IsWater(dtPolyRef poly) const;
        void RaiseOutOfGround(dtPolyRef poly, float* point) const;
        bool FindPocket(G3D::Vector3 const& point, size_t maxPolys);
        bool FloodPocket(std::vector<dtPolyRef> open, size_t maxPolys);

        // What a search found, to compare it with another one.
        struct Result
        {
            Movement::PointsArray points;
            G3D::Vector3 end;
            PathType type;
            bool isWayFound;
        };

        Result TakeResult();
        void PutBack(Result&& result);
        static G3D::Vector3 RaiseToSeaFloor(WorldObject const* source, G3D::Vector3 const& point, float maxDepth);
        [[nodiscard]] bool HaveTile(G3D::Vector3 const& p) const;
        [[nodiscard]] bool HaveTileOrTerrain(G3D::Vector3 const& p) const;

        void BuildPolyPath(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos);
        void BuildPathFromWaterSurface(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos);
        void BuildPathWithDive(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos);
        void BuildPathFromOpenSea(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos);
        void AppendSwimPath(G3D::Vector3 const& endPos);
        void BuildPointPath(float const* startPoint, float const* endPoint);
        void BuildShortcut();

        [[nodiscard]] NavTerrain GetNavTerrain(float x, float y, float z) const;
        void CreateFilter();
        void UpdateFilter();

        // smooth path aux functions
        uint32 FixupCorridor(dtPolyRef* path, uint32 npath, uint32 maxPath, dtPolyRef const* visited, uint32 nvisited);
        bool GetSteerTarget(float const* startPos, float const* endPos, float minTargetDist, dtPolyRef const* path, uint32 pathSize, float* steerPos,
                            unsigned char& steerPosFlag, dtPolyRef& steerPosRef);
        dtStatus FindSmoothPath(float const* startPos, float const* endPos,
                              dtPolyRef const* polyPath, uint32 polyPathSize,
                              float* smoothPath, int* smoothPathSize, uint32 smoothPathMaxSize);
        bool RemoveCircle(float const* point, float const* smoothPath, uint32& pathSize) const;
        uint32 AppendCornerPath(float const* startPos, float const* endPos, dtPolyRef const* polys, uint32 polyCount,
                                float* smoothPath, uint32 pathSize, uint32 maxPathSize) const;

        void AddFarFromPolyFlags(bool startFarFromPoly, bool endFarFromPoly);
};

#endif
