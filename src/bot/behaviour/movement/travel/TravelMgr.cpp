/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "TravelMgr.h"
#include "QuestLevelRules.h"
#include "AreaDefines.h"
#include "CellImpl.h"
#include "ChatHelper.h"
#include "Corpse.h"
#include "Creature.h"
#include "GameEventMgr.h"
#include "Log.h"
#include "Map.h"
#include "MapCollisionData.h"
#include "MapMgr.h"
#include "ModelIgnoreFlags.h"
#include "NewRpgHelpers.h"
#include "ObjectAccessor.h"
#include "BotPathGenerator.h"
#include "Playerbots.h"
#include "PlayerbotsDatabase.h"
#include "RaceMgr.h"
#include "ServerFacade.h"
#include "Transport.h"
#include "TransportMgr.h"
#include "TravelNode.h"
#include "VMapFactory.h"
#include "VMapMgr2.h"
#include "World.h"
#include "WorldConfig.h"
#include <algorithm>
#include <iomanip>
#include <numeric>
#include <tuple>
#include <utility>

// Navigation data

/// A capital city and its side.
struct Capital
{
    uint32 zoneId;
    TeamId team;
    char const* name;
};

static const std::vector<Capital> capitals = {
    {AREA_STORMWIND_CITY, TEAM_ALLIANCE, "Stormwind"}, {AREA_IRONFORGE, TEAM_ALLIANCE, "Ironforge"},
    {AREA_DARNASSUS, TEAM_ALLIANCE, "Darnassus"},      {AREA_THE_EXODAR, TEAM_ALLIANCE, "Exodar"},
    {AREA_ORGRIMMAR, TEAM_HORDE, "Orgrimmar"},         {AREA_UNDERCITY, TEAM_HORDE, "Undercity"},
    {AREA_THUNDER_BLUFF, TEAM_HORDE, "Thunder Bluff"}, {AREA_SILVERMOON_CITY, TEAM_HORDE, "Silvermoon"},
    {AREA_SHATTRATH_CITY, TEAM_NEUTRAL, "Shattrath"},  {AREA_DALARAN, TEAM_NEUTRAL, "Dalaran"}};

/// The capital in this zone, or nullptr.
static Capital const* FindCapitalByZone(uint32 zoneId)
{
    for (Capital const& capital : capitals)
    {
        if (capital.zoneId == zoneId)
        {
            return &capital;
        }
    }
    return nullptr;
}

WorldPosition::WorldPosition(std::string const str)
{
    std::vector<std::string> tokens = split(str, '|');
    if (tokens.size() == 5)
    {
        try
        {
            m_mapId = std::stoi(tokens[0]);
            m_positionX = std::stof(tokens[1]);
            m_positionY = std::stof(tokens[2]);
            m_positionZ = std::stof(tokens[3]);
            m_orientation = std::stof(tokens[4]);
        }
        catch (std::exception const&)
        {
            m_mapId = 0;
            m_positionX = 0.0f;
            m_positionY = 0.0f;
            m_positionZ = 0.0f;
            m_orientation = 0.0f;
        }
    }
}

WorldPosition::WorldPosition(uint32 mapId, Position const& pos)
    : WorldLocation(mapId, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation())
{
}

WorldPosition::WorldPosition(WorldObject const* wo)
{
    if (wo)
    {
        set(WorldLocation(wo->GetMapId(), wo->GetPositionX(), wo->GetPositionY(), wo->GetPositionZ(),
                          wo->GetOrientation()));
    }
}

WorldPosition::WorldPosition(std::vector<WorldPosition*> list, WorldPositionConst conType)
{
    uint32 size = list.size();
    if (!size)
    {
        return;
    }

    if (size == 1)
    {
        set(*list.front());
    }
    else if (conType == WP_RANDOM)
    {
        set(*list[urand(0, size - 1)]);
    }
    else if (conType == WP_CENTROID)
    {
        set(std::accumulate(list.begin(), list.end(), WorldLocation(list[0]->GetMapId(), 0, 0, 0, 0),
                            [size](WorldLocation i, WorldPosition* j)
                            {
                                i.m_positionX += j->GetPositionX() / size;
                                i.m_positionY += j->GetPositionY() / size;
                                i.m_positionZ += j->GetPositionZ() / size;
                                i.NormalizeOrientation(i.m_orientation += j->GetOrientation() / size);
                                return i;
                            }));
    }
    else if (conType == WP_MEAN_CENTROID)
    {
        WorldPosition pos = WorldPosition(list, WP_CENTROID);
        set(*pos.closestSq(list));
    }
}

WorldPosition::WorldPosition(std::vector<WorldPosition> list, WorldPositionConst conType)
{
    uint32 size = list.size();
    if (!size)
    {
        return;
    }

    if (size == 1)
    {
        set(list.front());
    }
    else if (conType == WP_RANDOM)
    {
        set(list[urand(0, size - 1)]);
    }
    else if (conType == WP_CENTROID)
    {
        set(std::accumulate(list.begin(), list.end(), WorldLocation(list[0].GetMapId(), 0, 0, 0, 0),
                            [size](WorldLocation i, WorldPosition& j)
                            {
                                i.m_positionX += j.GetPositionX() / size;
                                i.m_positionY += j.GetPositionY() / size;
                                i.m_positionZ += j.GetPositionZ() / size;
                                i.NormalizeOrientation(i.m_orientation += j.GetOrientation() / size);
                                return i;
                            }));
    }
    else if (conType == WP_MEAN_CENTROID)
    {
        WorldPosition pos = WorldPosition(list, WP_CENTROID);
        set(pos.closestSq(list));
    }
}

WorldPosition::WorldPosition(uint32 mapid, GridCoord grid)
    : WorldLocation(mapid, (int32(grid.x_coord) - CENTER_GRID_ID - 0.5) * SIZE_OF_GRIDS + CENTER_GRID_OFFSET,
                    (int32(grid.y_coord) - CENTER_GRID_ID - 0.5) * SIZE_OF_GRIDS + CENTER_GRID_OFFSET, 0, 0)
{
}

WorldPosition::WorldPosition(uint32 mapid, CellCoord cell)
    : WorldLocation(
          mapid, (int32(cell.x_coord) - CENTER_GRID_CELL_ID - 0.5) * SIZE_OF_GRID_CELL + CENTER_GRID_CELL_OFFSET,
          (int32(cell.y_coord) - CENTER_GRID_CELL_ID - 0.5) * SIZE_OF_GRID_CELL + CENTER_GRID_CELL_OFFSET, 0, 0)
{
}

WorldPosition::WorldPosition(uint32 mapid, mGridCoord grid)
    : WorldLocation(mapid, (32 - grid.first) * SIZE_OF_GRIDS, (32 - grid.second) * SIZE_OF_GRIDS, 0, 0)
{
}

void WorldPosition::set(WorldLocation const& pos)
{
    WorldRelocate(pos);
}

void WorldPosition::set(WorldPosition const& pos)
{
    WorldRelocate(pos.m_mapId, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
}

void WorldPosition::set(WorldObject const* pos)
{
    WorldRelocate(pos->GetMapId(), pos->GetPositionX(), pos->GetPositionY(), pos->GetPositionZ(),
                  pos->GetOrientation());
}

void WorldPosition::setX(float x)
{
    m_positionX = x;
}

void WorldPosition::setY(float y)
{
    m_positionY = y;
}

void WorldPosition::setZ(float z)
{
    m_positionZ = z;
}

// As cmangos: a position is set when it has coordinates. The map id must not count. The default map id
// of this core is MAPID_INVALID, not 0, so with the map id a default position was a set position, and a
// search with an empty position ("all maps") found nothing.
WorldPosition::operator bool() const
{
    return GetPositionX() != 0 || GetPositionY() != 0 || GetPositionZ() != 0;
}

/// Are the two places the same?
bool operator==(WorldPosition const& p1, WorldPosition const& p2)
{
    return p1.GetMapId() == p2.GetMapId() && p2.GetPositionX() == p1.GetPositionX() &&
           p2.GetPositionY() == p1.GetPositionY() && p2.GetPositionZ() == p1.GetPositionZ() &&
           p2.GetOrientation() == p1.GetOrientation();
}

/// Are the two places different?
bool operator!=(WorldPosition const& p1, WorldPosition const& p2)
{
    return !(p1 == p2);
}

WorldPosition& WorldPosition::operator+=(WorldPosition const& p1)
{
    m_positionX += p1.GetPositionX();
    m_positionY += p1.GetPositionY();
    m_positionZ += p1.GetPositionZ();
    return *this;
}

WorldPosition& WorldPosition::operator-=(WorldPosition const& p1)
{
    m_positionX -= p1.GetPositionX();
    m_positionY -= p1.GetPositionY();
    m_positionZ -= p1.GetPositionZ();
    return *this;
}

bool WorldPosition::isOverworld()
{
    return GetMapId() == 0 || GetMapId() == 1 || GetMapId() == 530 || GetMapId() == 571;
}

bool WorldPosition::isInWater()
{
    return getMap() ? getMap()->IsInWater(PHASEMASK_NORMAL, GetPositionX(), GetPositionY(), GetPositionZ(),
                                          DEFAULT_COLLISION_HEIGHT)
                    : false;
};

bool WorldPosition::isUnderWater()
{
    return getMap() ? getMap()->IsUnderWater(PHASEMASK_NORMAL, GetPositionX(), GetPositionY(), GetPositionZ(),
                                             DEFAULT_COLLISION_HEIGHT)
                    : false;
};

bool WorldPosition::IsSwimPlace()
{
    // The walking map has the surface about 0.6 yards too high. As in cmangos, less than 2 yards is no swimming.
    constexpr float ABOVE_SURFACE = 1.0f;
    constexpr float MIN_DEPTH = 2.0f;

    Map* map = getMap();
    if (!map)
    {
        return false;
    }

    LiquidData const liquid = map->GetLiquidData(PHASEMASK_NORMAL, GetPositionX(), GetPositionY(),
                                                 GetPositionZ() - ABOVE_SURFACE, DEFAULT_COLLISION_HEIGHT, {});
    return ((liquid.Status & MAP_LIQUID_STATUS_SWIMMING) && liquid.Level - liquid.DepthLevel > MIN_DEPTH) ||
           isInWater();
}

// cmangos WorldPosition::setAtWaterSurface puts the position this far above the liquid level.
constexpr float WATER_SURFACE_OFFSET = 0.5f;

// Lift an in-water position to just above the liquid surface. Route legs
// that fail on the lake/sea floor (no navmesh underwater) often succeed
// when planned from the surface instead.
bool WorldPosition::setAtWaterSurface()
{
    if (!isInWater() && !isUnderWater())
    {
        return false;
    }

    Map* map = getMap();
    if (!map)
    {
        return false;
    }

    // Read the liquid at this height. The water level of the terrain alone does not know the liquid
    // of a building or a cave above or below it.
    LiquidData const liquid = map->GetLiquidData(PHASEMASK_NORMAL, GetPositionX(), GetPositionY(), GetPositionZ(),
                                                 DEFAULT_COLLISION_HEIGHT, {});
    if (liquid.Status == LIQUID_MAP_NO_WATER || liquid.Level <= INVALID_HEIGHT)
    {
        return false;
    }

    setZ(liquid.Level + WATER_SURFACE_OFFSET);
    return true;
}

// Snap this position onto the nearest bot-walkable navmesh poly within
// maxRange (XY) / maxHeight (Z), excluding steep/water/magma/slime, and
// report whether one was found. Lets callers validate an approach point
// before pathing to it — an offset landing inside a tree, rock or ledge
// has no nearby walkable poly and is rejected instead of walked into.
// With water: also the surface where a bot can swim.
bool WorldPosition::ClosestCorrectPoint(float maxRange, float maxHeight, bool withWater)
{
    if (!std::isfinite(GetPositionX()) || !std::isfinite(GetPositionY()) || !std::isfinite(GetPositionZ()))
    {
        return false;
    }

    Map* map = getMap();
    if (!map)
    {
        return false;
    }

    dtNavMeshQuery const* query = map->GetMapCollisionData().GetMMapData().GetNavMeshQuery();
    if (!query)
    {
        return false;
    }

    dtQueryFilter filter;
    filter.setIncludeFlags(withWater ? NAV_GROUND | NAV_WATER : NAV_GROUND);
    filter.setExcludeFlags(BOT_NAV_GROUND_STEEP | NAV_MAGMA | NAV_SLIME | (withWater ? 0 : NAV_WATER));

    // Detour stores coordinates as {Y, Z, X}.
    float const point[VERTEX_SIZE] = {GetPositionY(), GetPositionZ(), GetPositionX()};
    float const extents[VERTEX_SIZE] = {maxRange, maxHeight, maxRange};
    float closest[VERTEX_SIZE] = {0.0f, 0.0f, 0.0f};
    dtPolyRef polyRef = INVALID_POLYREF;

    if (!dtStatusSucceed(query->findNearestPoly(point, extents, &filter, &polyRef, closest)) ||
        polyRef == INVALID_POLYREF)
    {
        return false;
    }

    setX(closest[2]);
    setY(closest[0]);
    setZ(closest[1]);
    return true;
}

bool WorldPosition::IsValid()
{
    return !(GetMapId() == MAPID_INVALID && GetPositionX() == 0 && GetPositionY() == 0 && GetPositionZ() == 0);
}

WorldPosition WorldPosition::offset(WorldPosition* center)
{
    return WorldPosition(GetMapId(), GetPositionX() + center->GetPositionX(), GetPositionY() + center->GetPositionY(),
                         GetPositionZ() + center->GetPositionZ(), GetOrientation());
}

float WorldPosition::size()
{
    return GetExactDist(0.0f, 0.0f, 0.0f);
}

float WorldPosition::distance(WorldPosition* center)
{
    if (GetMapId() == center->GetMapId())
    {
        return GetExactDist(center->GetPositionX(), center->GetPositionY(), center->GetPositionZ());
    }

    // this -> mapTransfer | mapTransfer -> center
    return TravelMgr::instance().mapTransDistance(*this, *center);
};

float WorldPosition::fDist(WorldPosition* center)
{
    if (GetMapId() == center->GetMapId())
    {
        return GetExactDist2d(center->GetPositionX(), center->GetPositionY());
    }

    // this -> mapTransfer | mapTransfer -> center
    return TravelMgr::instance().fastMapTransDistance(*this, *center);
};

float WorldPosition::projectOnSegment(WorldPosition p1, WorldPosition p2)
{
    if (p1.GetMapId() != p2.GetMapId() || p1.GetMapId() != GetMapId())
    {
        return 0.0f;
    }

    float dx = p2.GetPositionX() - p1.GetPositionX();
    float dy = p2.GetPositionY() - p1.GetPositionY();
    float dz = p2.GetPositionZ() - p1.GetPositionZ();

    float lenSq = dx * dx + dy * dy + dz * dz;
    if (lenSq == 0.0f)
    {
        return 0.0f;  // p1 and p2 are the same point
    }

    return ((GetPositionX() - p1.GetPositionX()) * dx + (GetPositionY() - p1.GetPositionY()) * dy +
            (GetPositionZ() - p1.GetPositionZ()) * dz) /
           lenSq;
}

float mapTransfer::fDist(WorldPosition start, WorldPosition end)
{
    return start.fDist(pointFrom) + portalLength + pointTo.fDist(end);
}

// Returns true if (on the x-y plane) the position is inside the three points.
bool WorldPosition::isInside(WorldPosition* p1, WorldPosition* p2, WorldPosition* p3)
{
    if (GetMapId() != p1->GetMapId() || GetMapId() != p2->GetMapId() || GetMapId() != p3->GetMapId())
    {
        return false;
    }

    float d1, d2, d3;
    bool has_neg, has_pos;

    d1 = mSign(p1, p2);
    d2 = mSign(p2, p3);
    d3 = mSign(p3, p1);

    has_neg = (d1 < 0) || (d2 < 0) || (d3 < 0);
    has_pos = (d1 > 0) || (d2 > 0) || (d3 > 0);

    return !(has_neg && has_pos);
}

MapEntry const* WorldPosition::getMapEntry()
{
    return sMapStore.LookupEntry(GetMapId());
};

uint32 WorldPosition::getInstanceId()
{
    if (Map* map = sMapMgr->FindBaseMap(GetMapId()))
    {
        return map->GetInstanceId();
    }

    return 0;
}

Map* WorldPosition::getMap()
{
    // No copy of a dungeon exists while the server makes the travel nodes. cmangos asks the terrain, without a map.
    if (sTravelNodeMap.IsGenerating())
    {
        return sMapMgr->FindBaseMap(GetMapId());
    }

    MapEntry const* mapEntry = getMapEntry();
    if (!mapEntry)
    {
        return nullptr;
    }

    return sMapMgr->FindMap(GetMapId(), mapEntry->Instanceable() ? getInstanceId() : 0);
}

float WorldPosition::getHeight()
{
    // The map of a position can be absent, for example an instance that is not created.
    Map* map = getMap();
    return map ? map->GetHeight(GetPositionX(), GetPositionY(), GetPositionZ()) : INVALID_HEIGHT;
}

std::string const WorldPosition::print()
{
    std::ostringstream out;
    out << GetMapId() << std::fixed << std::setprecision(2);
    out << ';' << GetPositionX();
    out << ';' << GetPositionY();
    out << ';' << GetPositionZ();
    out << ';' << GetOrientation();

    return out.str();
}

std::string const WorldPosition::to_string()
{
    std::stringstream out;
    out << GetMapId() << '|';
    out << GetPositionX() << '|';
    out << GetPositionY() << '|';
    out << GetPositionZ() << '|';
    out << GetOrientation();
    return out.str();
}

std::vector<std::string> WorldPosition::split(std::string const& s, char delimiter)
{
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(s);
    while (std::getline(tokenStream, token, delimiter))
    {
        tokens.push_back(token);
    }
    return tokens;
}

void WorldPosition::printWKT(std::vector<WorldPosition> points, std::ostringstream& out, uint32 dim, bool loop)
{
    switch (dim)
    {
        case 0:
            if (points.size() == 1)
            {
                out << "\"POINT(";
            }
            else
            {
                out << "\"MULTIPOINT(";
            }
            break;
        case 1:
            out << "\"LINESTRING(";
            break;
        case 2:
            out << "\"POLYGON((";
    }

    for (auto& p : points)
    {
        out << p.getDisplayX() << " " << p.getDisplayY() << (!loop && &p == &points.back() ? "" : ",");
    }

    if (loop)
    {
        out << points.front().getDisplayX() << " " << points.front().getDisplayY();
    }

    out << (dim == 2 ? "))\"," : ")\",");
}

WorldPosition WorldPosition::getDisplayLocation()
{
    WorldPosition pos = TravelNodeMap::instance().getMapOffset(GetMapId());
    return offset(const_cast<WorldPosition*>(&pos));
}

uint16 WorldPosition::getAreaId()
{
    return sMapMgr->GetAreaId(PHASEMASK_NORMAL, GetMapId(), GetPositionX(), GetPositionY(), GetPositionZ());
}

AreaTableEntry const* WorldPosition::getArea()
{
    uint16 areaId = getAreaId();
    if (!areaId)
    {
        return nullptr;
    }

    return sAreaTableStore.LookupEntry(areaId);
}

std::string const WorldPosition::getAreaName(bool fullName, bool zoneName)
{
    if (!isOverworld())
    {
        MapEntry const* map = sMapStore.LookupEntry(GetMapId());
        if (map)
        {
            return map->name[0];
        }
    }

    AreaTableEntry const* area = getArea();
    if (!area)
    {
        return "";
    }

    std::string areaName = area->area_name[0];

    if (fullName)
    {
        uint16 zoneId = area->zone;

        while (zoneId > 0)
        {
            AreaTableEntry const* parentArea = sAreaTableStore.LookupEntry(zoneId);
            if (!parentArea)
            {
                break;
            }

            std::string const subAreaName = parentArea->area_name[0];

            if (zoneName)
            {
                areaName = subAreaName;
            }
            else
            {
                areaName = subAreaName + " " + areaName;
            }

            zoneId = parentArea->zone;
        }
    }

    return areaName;
}

std::set<Transport*> WorldPosition::getTransports(uint32 entry)
{
    std::set<Transport*> transports;

    Map* map = getMap();
    if (!map)
    {
        return transports;
    }

    // AC keeps active transports per-map in _transports (the reference
    // used Map::m_transports). entry == 0 returns every transport on
    // this map.
    for (Transport* transport : map->GetAllTransports())
    {
        if (!entry || transport->GetEntry() == entry)
        {
            transports.insert(transport);
        }
    }

    return transports;
}

std::vector<GridCoord> WorldPosition::getGridCoord(WorldPosition secondPos)
{
    std::vector<GridCoord> retVec;

    int lx = std::min(getGridCoord().x_coord, secondPos.getGridCoord().x_coord);
    int ly = std::min(getGridCoord().y_coord, secondPos.getGridCoord().y_coord);
    int ux = std::max(getGridCoord().x_coord, secondPos.getGridCoord().x_coord);
    int uy = std::max(getGridCoord().y_coord, secondPos.getGridCoord().y_coord);

    int32 border = 1;

    lx = std::min(std::max(border, lx), MAX_NUMBER_OF_GRIDS - border);
    ly = std::min(std::max(border, ly), MAX_NUMBER_OF_GRIDS - border);
    ux = std::min(std::max(border, ux), MAX_NUMBER_OF_GRIDS - border);
    uy = std::min(std::max(border, uy), MAX_NUMBER_OF_GRIDS - border);

    for (int x = lx - border; x <= ux + border; x++)
    {
        for (int y = ly - border; y <= uy + border; y++)
        {
            retVec.push_back(GridCoord(x, y));
        }
    }

    return retVec;
}

std::vector<WorldPosition> WorldPosition::fromPointsArray(std::vector<G3D::Vector3> path)
{
    std::vector<WorldPosition> retVec;
    for (auto p : path)
    {
        retVec.push_back(WorldPosition(GetMapId(), p.x, p.y, p.z, GetOrientation()));
    }

    return retVec;
}

// A single pathfinding attempt from one position to another. Returns pathfinding status and path.
namespace
{
/// A path that is planned without a bot needs a source object for PathGenerator. Keep one creature for
/// each map and thread: every Creature::Create takes a GUID from the map, and the map has a fixed number.
/// The creature is never added to the map. It is not deleted, so it cannot outlive a pointer to it.
Creature* GetPathSource(Map* map, WorldPosition const& position)
{
    thread_local std::unordered_map<Map*, Creature*> sources;

    Creature*& source = sources[map];
    if (!source)
    {
        Creature* created = new Creature();
        if (!created->Create(map->GenerateLowGuid<HighGuid::Unit>(), map, PHASEMASK_NORMAL, 1 /*entry*/, 0,
                             position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), 0))
        {
            delete created;
            return nullptr;
        }

        source = created;
    }

    source->Relocate(position.GetPositionX(), position.GetPositionY(), position.GetPositionZ());
    return source;
}

/// Route planning uses the path rules of a bot for every source, so a planned route agrees with the path
/// that the bot gets when it moves. Water costs 10 in route planning, as in cmangos
/// (WorldPosition::getPathStepFrom), which also built the imported node graph.
void SetRoutePlanningFilter(BotPathGenerator& path)
{
    path.SetNavTerrainCost(NAV_WATER, 10.0f);
}

/// The links are made one time and then followed by all bots, so their search may take long. With the normal size a
/// link through a mine or over a mountain is missing.
void UseLargeSearchToGenerate(BotPathGenerator& path)
{
    if (sTravelNodeMap.IsGenerating())
    {
        path.SetTravelNodeGeneration();
    }
}

/// Whether `place` is one of these: the same search from there would follow again.
bool IsSamePlace(std::vector<WorldPosition> const& places, WorldPosition const& place)
{
    constexpr float SAME_PLACE = 1.0f;
    return std::any_of(places.begin(), places.end(),
                       [&](WorldPosition const& other) { return other.GetExactDist(&place) < SAME_PLACE; });
}
}  // namespace

std::vector<WorldPosition> WorldPosition::getPathStepFrom(WorldPosition startPos, Unit* bot)
{
    // PathGenerator uses the navmesh of the map of its source. A bot on another map cannot be the source.
    Unit* pathUnit = (bot && bot->GetMapId() == startPos.GetMapId()) ? bot : nullptr;

    if (!pathUnit)
    {
        // See TravelNodeMap::IsGenerating: without the bot only while generating.
        if (!sTravelNodeMap.IsGenerating())
        {
            return {};
        }

        Map* map = sMapMgr->FindBaseMap(startPos.GetMapId());
        if (!map)
        {
            return {};
        }

        pathUnit = GetPathSource(map, startPos);
        if (!pathUnit)
        {
            return {};
        }

        map->EnsureGridCreated(Acore::ComputeGridCoord(startPos.GetPositionX(), startPos.GetPositionY()));
        map->EnsureGridCreated(Acore::ComputeGridCoord(GetPositionX(), GetPositionY()));
    }

    BotPathGenerator path(pathUnit);
    SetRoutePlanningFilter(path);
    UseLargeSearchToGenerate(path);
    // cmangos plans without a unit and keeps the navmesh heights. The temporary source is not the unit
    // that walks, so its ground heights do not apply.
    path.SetIgnoreNormalization(pathUnit != bot);
    return getPathStepFrom(startPos, path);
}

// Pathfinder-reuse overload — caller owns the BotPathGenerator and any
// per-call configuration. Used by getPathFromPath to thread one
// BotPathGenerator through the whole 40-step chain instead of
// constructing a new one per step.
std::vector<WorldPosition> WorldPosition::getPathStepFrom(WorldPosition startPos, BotPathGenerator& path)
{
    // Explicit-start overload. Without this, the chain begins from the
    // unit's current position every step and never advances.
    path.CalculatePath(startPos.GetPositionX(), startPos.GetPositionY(), startPos.GetPositionZ(), GetPositionX(),
                       GetPositionY(), GetPositionZ(), false);

    Movement::PointsArray points = path.GetPath();
    PathType type = path.GetPathType();

    if (!(type & (PATHFIND_NORMAL | PATHFIND_INCOMPLETE)) || points.empty())
    {
        return {};
    }

    std::vector<WorldPosition> retvec = fromPointsArray(points);

    // Without a navmesh at one of the ends, the path is a straight line (PATHFIND_NOT_USING_PATH). That is only good
    // for a swimmer: down to an object under water, or up from it. On land it goes through walls and hills.
    if ((type & PATHFIND_NOT_USING_PATH) && !startPos.isInWater() && !retvec.back().isInWater())
    {
        return {};
    }

    // Underwater path-extension. When PATHFIND_INCOMPLETE ends within
    // 50y of dest and both endpoints are underwater with LOS, extend
    // by one 5y step (or straight to dest if <5y). Lets bots traverse
    // navmesh-poor water volumes.
    if (type & PATHFIND_INCOMPLETE)
    {
        WorldPosition end = *this;
        WorldPosition lastPoint = retvec.back();
        float dist = lastPoint.distance(&end);

        if (dist < 50.0f && lastPoint.isUnderWater() && end.isUnderWater())
        {
            Map* m = end.getMap();
            bool inLos = m && m->isInLineOfSight(lastPoint.GetPositionX(), lastPoint.GetPositionY(),
                                                 lastPoint.GetPositionZ() + 1.0f, end.GetPositionX(),
                                                 end.GetPositionY(), end.GetPositionZ() + 1.0f, PHASEMASK_NORMAL,
                                                 LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
            if (inLos)
            {
                if (dist < 5.0f)
                {
                    retvec.push_back(end);
                }
                else
                {
                    float dx = end.GetPositionX() - lastPoint.GetPositionX();
                    float dy = end.GetPositionY() - lastPoint.GetPositionY();
                    float dz = end.GetPositionZ() - lastPoint.GetPositionZ();
                    float scale = 5.0f / dist;
                    retvec.emplace_back(end.GetMapId(), lastPoint.GetPositionX() + dx * scale,
                                        lastPoint.GetPositionY() + dy * scale, lastPoint.GetPositionZ() + dz * scale);
                }
            }
        }
    }

    return retvec;
}

bool WorldPosition::cropPathTo(std::vector<WorldPosition>& path, float maxDistance)
{
    if (path.empty())
    {
        return false;
    }

    auto bestPos = std::min_element(path.begin(), path.end(), [this](WorldPosition i, WorldPosition j)
                                    { return this->sqDistance(i) < this->sqDistance(j); });

    bool insRange = this->sqDistance(*bestPos) <= maxDistance * maxDistance;

    if (bestPos == path.end())
    {
        return insRange;
    }

    path.erase(std::next(bestPos), path.end());

    return insRange;
}

// A sequential series of pathfinding attempts. Returns the complete path and if the patfinder eventually found a way to
// the destination.
std::vector<WorldPosition> WorldPosition::getPathFromPath(std::vector<WorldPosition> startPath, Unit* bot,
                                                          uint8 maxAttempt, bool mustArrive)
{
    if (!maxAttempt)
    {
        maxAttempt = sTravelNodeMap.IsGenerating() ? sPlayerbotAIConfig.PathSearchTravelNodeMaxSearches
                                                   : sPlayerbotAIConfig.GetPathSearch(GetMapId()).MaxSearches;
    }

    // We start at the end of the last path.
    WorldPosition currentPos = startPath.back();

    // No pathfinding across maps.
    if (GetMapId() != currentPos.GetMapId())
    {
        return {};
    }

    // PathGenerator uses the navmesh of the map of its source. A bot on another map cannot be the source.
    Unit* pathUnit = (bot && bot->GetMapId() == GetMapId()) ? bot : nullptr;
    if (!pathUnit)
    {
        // See TravelNodeMap::IsGenerating: without the bot only while generating.
        if (!sTravelNodeMap.IsGenerating())
        {
            return startPath;
        }

        Map* map = sMapMgr->FindBaseMap(GetMapId());
        if (!map)
        {
            return startPath;
        }

        pathUnit = GetPathSource(map, currentPos);
        if (!pathUnit)
        {
            return startPath;
        }

        map->EnsureGridCreated(Acore::ComputeGridCoord(currentPos.GetPositionX(), currentPos.GetPositionY()));
        map->EnsureGridCreated(Acore::ComputeGridCoord(GetPositionX(), GetPositionY()));
    }

    BotPathGenerator path(pathUnit);
    SetRoutePlanningFilter(path);
    UseLargeSearchToGenerate(path);
    // The links of the travel nodes are no plan: bots follow them.
    path.SetPlan(!sTravelNodeMap.IsGenerating());
    if (mustArrive)
    {
        path.SetMustArrive();
    }

    // As in getPathStepFrom: a temporary source keeps the navmesh heights.
    path.SetIgnoreNormalization(pathUnit != bot);

    // As in cmangos: each search goes on from the end of the last one.
    std::vector<WorldPosition> fullPath = startPath;
    for (uint32 i = 0; i < maxAttempt; ++i)
    {
        std::vector<WorldPosition> const step = getPathStepFrom(currentPos, path);
        if (step.empty() || currentPos.GetExactDist(&step.back()) < sPlayerbotAIConfig.TargetPosRecalcDistance)
        {
            break;
        }

        fullPath.insert(fullPath.end(), std::next(step.begin()), step.end());
        if (isPathTo(step))
        {
            break;
        }

        currentPos = step.back();
    }

    return fullPath;
}

bool WorldPosition::IsReachedBy(std::vector<WorldPosition> const& path, float maxDistance, Unit const* bot) const
{
    if (isPathTo(path, maxDistance))
    {
        return true;
    }

    if (!bot || bot->GetMapId() != GetMapId() || path.empty())
    {
        return false;
    }

    // A chest on a table, or a plant on a rock: the bot can use it from the end of the way, but not through a wall or a
    // floor. The thing itself is in the way as well, so only buildings count (as in FindSpotBeside).
    constexpr float EYE_HEIGHT = 2.0f;
    WorldPosition const& end = path.back();
    if (end.GetMapId() == GetMapId() && GetExactDist(&end) < INTERACTION_DISTANCE &&
        bot->GetMap()->isInLineOfSight(end.GetPositionX(), end.GetPositionY(), end.GetPositionZ() + EYE_HEIGHT,
                                       GetPositionX(), GetPositionY(), GetPositionZ() + EYE_HEIGHT, bot->GetPhaseMask(),
                                       LINEOFSIGHT_CHECK_VMAP, VMAP::ModelIgnoreFlags::M2))
    {
        return true;
    }

    if (!isPathTo(path, maxDistance, INTERACTION_DISTANCE))
    {
        return false;
    }

    // A bot swims below the surface, deeper on a mount (BotPathGenerator::SetWaterHeight).
    if (WorldPosition surface = path.back(); surface.setAtWaterSurface() && isPathTo({surface}, maxDistance))
    {
        return true;
    }

    // On another floor the navmesh has a place at the height of the goal, and the path does not end there.
    constexpr float MAX_BESIDE = 1.0f;
    G3D::Vector3 spot(GetPositionX(), GetPositionY(), GetPositionZ());
    if (!BotPathGenerator(bot).SnapToNavMesh(spot) || GetExactDist2d(spot.x, spot.y) > MAX_BESIDE ||
        GetExactDist(spot.x, spot.y, spot.z) > INTERACTION_DISTANCE)
    {
        return false;
    }

    return WorldPosition(GetMapId(), spot.x, spot.y, spot.z).isPathTo(path, maxDistance);
}

WorldPosition WorldPosition::GetSpotToUse(WorldPosition const& startPos, Unit const* bot) const
{
    if (!bot || bot->GetMapId() != GetMapId() || startPos.GetMapId() != GetMapId())
    {
        return *this;
    }

    G3D::Vector3 const start(startPos.GetPositionX(), startPos.GetPositionY(), startPos.GetPositionZ());
    G3D::Vector3 spot(GetPositionX(), GetPositionY(), GetPositionZ());
    if (!BotPathGenerator(bot).FindSpotBeside(start, spot))
    {
        return *this;
    }

    return WorldPosition(GetMapId(), spot.x, spot.y, spot.z, GetOrientation());
}

std::vector<WorldPosition> WorldPosition::GetPathOfLastTry(WorldPosition startPos, Unit* bot)
{
    constexpr uint32 MAX_SEARCHES = 12;
    // As in getFullPath: a goal can be a few yards beside the navmesh.
    constexpr float ARRIVE_DISTANCE = 10.0f;
    if (!bot || bot->GetMapId() != GetMapId() || startPos.GetMapId() != GetMapId())
    {
        return {};
    }

    BotPathGenerator path(bot);
    path.SetLastTry();
    SetRoutePlanningFilter(path);

    // A roof or a closed room: no walk goes in. Under water the bot can dive there.
    if (!isInWater() && path.FindPocket(G3D::Vector3(GetPositionX(), GetPositionY(), GetPositionZ())) &&
        !path.IsInPocket(G3D::Vector3(startPos.GetPositionX(), startPos.GetPositionY(), startPos.GetPositionZ())))
    {
        return {};
    }

    std::vector<WorldPosition> fullPath = {startPos};
    std::vector<WorldPosition> searchedFrom;
    for (uint32 i = 0; i < MAX_SEARCHES; ++i)
    {
        searchedFrom.push_back(fullPath.back());
        std::vector<WorldPosition> const step = getPathStepFrom(fullPath.back(), path);
        if (step.size() < 2)
        {
            return {};
        }

        fullPath.insert(fullPath.end(), std::next(step.begin()), step.end());
        if (IsReachedBy(step, ARRIVE_DISTANCE, bot))
        {
            // The next moves know this way by its end (ResolveMovePath). Do not walk up to a goal in the air.
            if (isPathTo(step, ARRIVE_DISTANCE))
            {
                fullPath.push_back(*this);
            }

            return fullPath;
        }

        if (IsSamePlace(searchedFrom, fullPath.back()))
        {
            return {};
        }
    }

    return {};
}

bool WorldPosition::GetReachableRandomPointOnGround(Player* bot, float radius, bool randomRange)
{
    radius *= randomRange ? rand_norm() : 1.f;
    float angle = rand_norm() * static_cast<float>(2 * M_PI);
    setX(GetPositionX() + radius * cosf(angle));
    setY(GetPositionY() + radius * sinf(angle));

    float x = GetPositionX();
    float y = GetPositionY();
    float z = GetPositionZ();
    bool canReach = getMap()->CanReachPositionAndGetValidCoords(bot, x, y, z);
    setX(x);
    setY(y);
    setZ(z);

    return canReach;
}

uint32 WorldPosition::getUnitsAggro(GuidVector& units, Player* bot)
{
    // A player attacks from much further away than a creature (EnemyPlayerValue).
    constexpr float PLAYER_RANGE = 60.0f;
    units.erase(std::remove_if(units.begin(), units.end(),
                               [this, bot](ObjectGuid guid)
                               {
                                   Unit* unit = ObjectAccessor::GetUnit(*bot, guid);
                                   // A yellow creature lets a bot alone.
                                   if (!unit || !unit->IsHostileTo(bot))
                                   {
                                       return true;
                                   }

                                   float const range = unit->IsPlayer()
                                                           ? PLAYER_RANGE
                                                           : ServerFacade::instance().GetAttackDistance(unit, bot);
                                   return sqDistance(WorldPosition(unit)) > range * range;
                               }),
                units.end());

    return units.size();
}

void FindPointCreatureData::operator()(CreatureData const& creatureData)
{
    if (!entry || creatureData.id == entry)
    {
        if ((!point || creatureData.mapid == point.GetMapId()) &&
            (!radius || point.sqDistance(WorldPosition(creatureData.mapid, creatureData.posX, creatureData.posY,
                                                       creatureData.posZ)) < radius * radius))
        {
            data.push_back(&creatureData);
        }
    }
}

void FindPointGameObjectData::operator()(GameObjectData const& gameobjectData)
{
    if (!entry || gameobjectData.id == entry)
    {
        if ((!point || gameobjectData.mapid == point.GetMapId()) &&
            (!radius || point.sqDistance(WorldPosition(gameobjectData.mapid, gameobjectData.posX, gameobjectData.posY,
                                                       gameobjectData.posZ)) < radius * radius))
        {
            data.push_back(&gameobjectData);
        }
    }
}

std::vector<CreatureData const*> WorldPosition::getCreaturesNear(float radius, uint32 entry)
{
    FindPointCreatureData worker(*this, radius, entry);
    for (auto const& itr : sObjectMgr->GetAllCreatureData())
    {
        worker(itr.second);
    }

    return worker.GetResult();
}

std::vector<GameObjectData const*> WorldPosition::getGameObjectsNear(float radius, uint32 entry)
{
    FindPointGameObjectData worker(*this, radius, entry);
    for (auto const& itr : sObjectMgr->GetAllGOData())
    {
        worker(itr.second);
    }

    return worker.GetResult();
}

CreatureTemplate const* GuidPosition::GetCreatureTemplate()
{
    return IsCreature() ? sObjectMgr->GetCreatureTemplate(GetEntry()) : nullptr;
}

GameObjectTemplate const* GuidPosition::GetGameObjectTemplate()
{
    return IsGameObject() ? sObjectMgr->GetGameObjectTemplate(GetEntry()) : nullptr;
}

WorldObject* GuidPosition::GetWorldObject()
{
    if (!*this)
    {
        return nullptr;
    }

    switch (GetHigh())
    {
        case HighGuid::Player:
            return GetPlayer();
        case HighGuid::Transport:
        case HighGuid::Mo_Transport:
        case HighGuid::GameObject:
            return GetGameObject();
        case HighGuid::Vehicle:
        case HighGuid::Unit:
            return GetCreature();
        case HighGuid::Pet:
            return getMap()->GetPet(*this);
        case HighGuid::DynamicObject:
            return getMap()->GetDynamicObject(*this);
        case HighGuid::Corpse:
            return getMap()->GetCorpse(*this);
        default:
            return nullptr;
    }

    return nullptr;
}

GameObject* GuidPosition::GetGameObject()
{
    if (!*this)
    {
        return nullptr;
    }

    if (loadedFromDB)
    {
        return ObjectAccessor::GetSpawnedGameObjectByDBGUID(GetMapId(), GetCounter());
    }

    return getMap()->GetGameObject(*this);  // fallback
}

Unit* GuidPosition::GetUnit()
{
    if (!*this)
    {
        return nullptr;
    }

    if (IsPlayer())
    {
        return GetPlayer();
    }

    if (IsPet())
    {
        return getMap()->GetPet(*this);
    }

    return GetCreature();
}

Creature* GuidPosition::GetCreature()
{
    if (!*this)
    {
        return nullptr;
    }

    if (loadedFromDB)
    {
        return ObjectAccessor::GetSpawnedCreatureByDBGUID(GetMapId(), GetCounter());
    }

    return getMap()->GetCreature(*this);  // fallback
}

Player* GuidPosition::GetPlayer()
{
    if (!*this)
    {
        return nullptr;
    }

    if (IsPlayer())
    {
        return ObjectAccessor::FindPlayer(*this);
    }

    return nullptr;
}

bool GuidPosition::HasNpcFlag(NPCFlags flag)
{
    return IsCreature() && GetCreatureTemplate()->npcflag & flag;
}

GuidPosition::GuidPosition(WorldObject* wo) : ObjectGuid(wo->GetGUID()), WorldPosition(wo), loadedFromDB(false) {}

GuidPosition::GuidPosition(CreatureData const& creData)
    : ObjectGuid(HighGuid::Unit, creData.id, creData.spawnId),
      WorldPosition(creData.mapid, creData.posX, creData.posY, creData.posZ, creData.orientation)
{
    loadedFromDB = true;
}

GuidPosition::GuidPosition(GameObjectData const& goData)
    : ObjectGuid(HighGuid::GameObject, goData.id, goData.spawnId),
      WorldPosition(goData.mapid, goData.posX, goData.posY, goData.posZ, goData.orientation)
{
    loadedFromDB = true;
}

// Selects a random WorldPosition from a list. Use a distance weighted distribution.
std::vector<WorldPosition*> TravelMgr::getNextPoint(WorldPosition* center, std::vector<WorldPosition*> points,
                                                    uint32 /*amount*/)
{
    std::vector<WorldPosition*> retVec;

    if (points.size() < 2)
    {
        if (points.size() == 1)
        {
            retVec.push_back(points[0]);
        }

        return retVec;
    }

    retVec = points;

    std::vector<uint32> weights;

    // List of weights based on distance (Gausian curve that starts at 100 and lower to 1 at 1000 distance)
    // std::transform(retVec.begin(), retVec.end(), std::back_inserter(weights), [center](WorldPosition point) { return
    // 1 + 1000 * exp(-1 * pow(point.distance(center) / 400.0, 2)); });

    // List of weights based on distance (Twice the distance = half the weight). Caps out at 200.0000 range.
    std::transform(retVec.begin(), retVec.end(), std::back_inserter(weights), [center](WorldPosition* point)
                   { return static_cast<uint32>(200000.f / (1.f + point->distance(center))); });

    Acore::Containers::RandomShuffle(retVec);

    std::vector<float> dists;

    // Total sum of all those weights.

    return retVec;
}

std::vector<WorldPosition> TravelMgr::getNextPoint(WorldPosition center, std::vector<WorldPosition> points,
                                                   uint32 amount)
{
    std::vector<WorldPosition> retVec;

    if (points.size() == 1)
    {
        retVec.push_back(points[0]);
        return retVec;
    }

    // List of weights based on distance (Gausian curve that starts at 100 and lower to 1 at 1000 distance)
    std::vector<uint32> weights;

    std::transform(points.begin(), points.end(), std::back_inserter(weights), [center](WorldPosition point)
                   { return 1 + 1000 * static_cast<uint32>(exp(-1.f * pow(point.distance(center) / 400.f, 2.f))); });

    // Total sum of all those weights.
    uint32 sum = std::accumulate(weights.begin(), weights.end(), 0);

    // Pick a random number in that range.
    uint32 rnd = urand(0, sum);

    // Pick a random point based on weights.
    for (uint32 nr = 0; nr < amount; nr++)
    {
        for (unsigned i = 0; i < points.size(); ++i)
        {
            if (rnd < weights[i] &&
                (retVec.empty() || std::find(retVec.begin(), retVec.end(), points[i]) == retVec.end()))
            {
                retVec.push_back(points[i]);
                break;
            }
            else
            {
                rnd -= weights[i];
            }
        }
    }

    // Peiru: Crash failsafe - if the retVec is still empty but points exist, return first point
    if (retVec.empty() && points.size() > 0)
    {
        retVec.push_back(points[0]);
    }

    if (!retVec.empty())
    {
        return retVec;
    }

    assert(!"No valid point found.");

    return retVec;
}

void TravelMgr::addMapTransfer(WorldPosition start, WorldPosition end, float portalDistance, bool makeShortcuts)
{
    uint32 sMap = start.GetMapId();
    uint32 eMap = end.GetMapId();

    if (sMap == eMap)
    {
        return;
    }

    // Calculate shortcuts.
    if (makeShortcuts)
    {
        // Added after the loop: a new entry can move all others of this table.
        std::vector<std::tuple<WorldPosition, WorldPosition, float>> shortcuts;
        for (auto& mapTransfers : mapTransfersMap)
        {
            uint32 sMapt = mapTransfers.first.first;
            uint32 eMapt = mapTransfers.first.second;

            for (auto& mapTransfer : mapTransfers.second)
            {
                if (eMapt == sMap && sMapt != eMap)  // [S1 >MT> E1 -> S2] >THIS> E2
                {
                    float newDistToEnd = mapTransDistance(*mapTransfer.getPointFrom(), start) + portalDistance;
                    if (mapTransDistance(*mapTransfer.getPointFrom(), end) > newDistToEnd)
                    {
                        shortcuts.emplace_back(*mapTransfer.getPointFrom(), end, newDistToEnd);
                    }
                }

                if (sMapt == eMap && eMapt != sMap)  // S1 >THIS> [E1 -> S2 >MT> E2]
                {
                    float newDistToEnd = portalDistance + mapTransDistance(end, *mapTransfer.getPointTo());
                    if (mapTransDistance(start, *mapTransfer.getPointTo()) > newDistToEnd)
                    {
                        shortcuts.emplace_back(start, *mapTransfer.getPointTo(), newDistToEnd);
                    }
                }
            }
        }

        for (auto const& [from, to, distance] : shortcuts)
        {
            if (mapTransDistance(from, to) > distance)
            {
                addMapTransfer(from, to, distance, false);
            }
        }
    }

    // Add actual transfer.
    auto mapTransfers = mapTransfersMap.find(std::make_pair(start.GetMapId(), end.GetMapId()));

    if (mapTransfers == mapTransfersMap.end())
    {
        mapTransfersMap.insert({{sMap, eMap}, {mapTransfer(start, end, portalDistance)}});
    }
    else
    {
        mapTransfers->second.push_back(mapTransfer(start, end, portalDistance));
    }
};

void TravelMgr::loadMapTransfers()
{
    mapTransfersMap.clear();
    for (auto& node : TravelNodeMap::instance().getNodes())
    {
        for (auto& link : *node->getLinks())
        {
            addMapTransfer(*node->getPosition(), *link.first->getPosition(), link.second->getDistance());
        }
    }
}

float TravelMgr::mapTransDistance(WorldPosition start, WorldPosition end)
{
    uint32 sMap = start.GetMapId();
    uint32 eMap = end.GetMapId();

    if (sMap == eMap)
    {
        return start.distance(end);
    }

    float minDist = 200000;

    auto mapTransfers = mapTransfersMap.find({sMap, eMap});
    if (mapTransfers == mapTransfersMap.end())
    {
        return minDist;
    }

    for (auto& mapTrans : mapTransfers->second)
    {
        float dist = mapTrans.distance(start, end);

        if (dist < minDist)
        {
            minDist = dist;
        }
    }

    return minDist;
}

float TravelMgr::fastMapTransDistance(WorldPosition start, WorldPosition end)
{
    uint32 sMap = start.GetMapId();
    uint32 eMap = end.GetMapId();

    if (sMap == eMap)
    {
        return start.fDist(end);
    }

    float minDist = 200000;

    auto mapTransfers = mapTransfersMap.find({sMap, eMap});

    if (mapTransfers == mapTransfersMap.end())
    {
        return minDist;
    }

    for (auto& mapTrans : mapTransfers->second)
    {
        float dist = mapTrans.fDist(start, end);

        if (dist < minDist)
        {
            minDist = dist;
        }
    }

    return minDist;
}

void TravelMgr::Init()
{
    // The levels of the zones are settings. A reload of the settings must not load the rest a second time.
    if (sPlayerbotAIConfig.Enabled)
    {
        PrepareZone2LevelBracket();
    }

    if (std::exchange(_isLoaded, true))
    {
        return;
    }

    if (sPlayerbotAIConfig.Enabled)
    {
        PrepareAreas();
        PrepareDestinationCache();
        PrepareCityPlaces();
        PrepareVendorPlaces();
        PrepareFishingSpots();

        // The RPG code also sends a bot without a quest to a quest giver (GetQuestGivers).
        PrepareQuestGiverTeleportIndex();
    }
    sTravelNodeMap.Init();
}

namespace
{
/// The phases that a spell gives in the area where it works, or 0.
uint32 GetPhaseOf(SpellArea const& spellArea)
{
    SpellInfo const* spellInfo = spellArea.autocast ? sSpellMgr->GetSpellInfo(spellArea.spellId) : nullptr;
    if (!spellInfo)
    {
        return 0;
    }

    uint32 phaseMask = 0;
    for (SpellEffectInfo const& effect : spellInfo->Effects)
    {
        if (effect.ApplyAuraName == SPELL_AURA_PHASE)
        {
            phaseMask |= effect.MiscValue;
        }
    }

    return phaseMask;
}

/// Has this area more than one phase?
bool HasPhases(uint32 areaId)
{
    SpellAreaForAreaMapBounds const bounds = sSpellMgr->GetSpellAreaForAreaMapBounds(areaId);
    return std::any_of(bounds.first, bounds.second, [](auto const& entry) { return GetPhaseOf(*entry.second) != 0; });
}
}  // namespace

// The core gives a player the phase when it comes into the zone or the area (Player::UpdateZoneDependentAuras and
// UpdateAreaDependentAuras). This asks for the same before the bot goes there.
bool TravelMgr::IsThere(Player const* bot, NpcPhase const& phase)
{
    uint32 phaseMask = 0;
    for (uint32 const areaId : {phase.zoneId, phase.areaId})
    {
        SpellAreaForAreaMapBounds const bounds = sSpellMgr->GetSpellAreaForAreaMapBounds(areaId);
        for (auto itr = bounds.first; itr != bounds.second; ++itr)
        {
            if (uint32 const spellPhase = GetPhaseOf(*itr->second);
                spellPhase && itr->second->IsFitToRequirements(bot, phase.zoneId, phase.areaId))
            {
                phaseMask |= spellPhase;
            }
        }
    }

    return (phaseMask ? phaseMask : uint32(PHASEMASK_NORMAL)) & phase.phaseMask;
}

bool TravelMgr::IsInNoFlyZone(WorldPosition const& pos) const
{
    // At every height: a bot that flies over the creatures comes down between them, and finds no way out again.
    return std::any_of(noFlyZones.begin(), noFlyZones.end(), [&pos](NoFlyZone const& zone)
                       { return zone.pos.GetMapId() == pos.GetMapId() && zone.pos.GetExactDist2d(&pos) < zone.range; });
}

bool TravelMgr::IsFlightMasterThere(Player const* bot, uint32 taxiNodeId) const
{
    if (enemyTaxiNodes[bot->GetTeamId()].contains(taxiNodeId))
    {
        return false;
    }

    auto const itr = hiddenFlightMasters.find(taxiNodeId);
    return itr == hiddenFlightMasters.end() ||
           std::any_of(itr->second.begin(), itr->second.end(),
                       [bot](NpcPhase const& phase) { return IsThere(bot, phase); });
}

TravelMgr::FlightMasterInfo const* TravelMgr::GetNearestFlightMasterInfo(Player* bot) const
{
    auto const& flightMasterCache =
        (bot->GetTeamId() == TEAM_ALLIANCE) ? allianceFlightMasterCache : hordeFlightMasterCache;

    FlightMasterInfo const* nearest = nullptr;
    float nearestDistance = std::numeric_limits<float>::max();

    for (auto const& [dbGuid, info] : flightMasterCache)
    {
        if (info.pos.GetMapId() != bot->GetMapId())
        {
            continue;
        }

        float distance = bot->GetExactDist2dSq(info.pos);
        if (distance < nearestDistance && IsThere(bot, info.phase))
        {
            nearestDistance = distance;
            nearest = &info;
        }
    }

    return nearest;
}

std::vector<uint32> TravelMgr::GetFlightNodesInZone(Player const* bot, uint32 zoneId, uint32 excludeNode) const
{
    auto const& cache = (bot->GetTeamId() == TEAM_ALLIANCE) ? allianceFlightMasterCache : hordeFlightMasterCache;
    std::unordered_set<uint32> seen;
    std::vector<uint32> result;
    for (auto const& [entry, info] : cache)
    {
        if (info.zoneId != zoneId || info.taxiNodeId == 0 || info.taxiNodeId == excludeNode ||
            !IsThere(bot, info.phase))
        {
            continue;
        }
        if (seen.insert(info.taxiNodeId).second)
        {
            result.push_back(info.taxiNodeId);
        }
    }
    return result;
}

std::vector<std::vector<uint32>> TravelMgr::GetOptimalFlightDestinations(Player* bot)
{
    std::vector<std::vector<uint32>> validDestinations;

    FlightMasterInfo const* nearestFlightMaster = GetNearestFlightMasterInfo(bot);
    if (!nearestFlightMaster)
    {
        return validDestinations;
    }

    uint32 fromNode = nearestFlightMaster->taxiNodeId;
    if (!fromNode)
    {
        return validDestinations;
    }

    TaxiNodesEntry const* startNode = sTaxiNodesStore.LookupEntry(fromNode);
    if (!startNode)
    {
        return validDestinations;
    }

    uint32 botLevel = bot->GetLevel();

    // Bots already in a capital shouldn't have another capital picked as a
    // flight destination — that just shuffles them between cities.
    bool botInCapital = false;
    if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(bot->GetZoneId()))
    {
        botInCapital = (area->flags & AREA_FLAG_CAPITAL) != 0;
    }

    std::vector<uint32> candidateZones;
    constexpr uint32 CITY_LEVEL_MIN = 10;
    constexpr int32 CITY_CHANCE = 25;
    if (botLevel >= CITY_LEVEL_MIN && !botInCapital && roll_chance_i(CITY_CHANCE))
    {
        TeamId botTeam = bot->GetTeamId();
        for (Capital const& capital : capitals)
        {
            if (capital.team != TEAM_NEUTRAL && capital.team != botTeam)
            {
                continue;
            }
            candidateZones.push_back(capital.zoneId);
        }
    }
    if (candidateZones.empty())
    {
        for (auto const& [zoneId, bracket] : zone2LevelBracket)
        {
            if (botLevel < bracket.low || botLevel > bracket.high)
            {
                continue;
            }
            if (GetFlightNodesInZone(bot, zoneId, fromNode).empty())
            {
                continue;
            }
            candidateZones.push_back(zoneId);
        }
    }

    if (candidateZones.empty())
    {
        return validDestinations;
    }

    while (!candidateZones.empty())
    {
        uint32 zoneIndex = urand(0, candidateZones.size() - 1);
        uint32 pickedZone = candidateZones[zoneIndex];

        std::vector<uint32> usableNodes = GetFlightNodesInZone(bot, pickedZone, fromNode);

        if (!usableNodes.empty())
        {
            uint32 pickedNode = usableNodes[urand(0, usableNodes.size() - 1)];
            std::vector<uint32> path = sTravelNodeMap.FindTaxiPath(fromNode, pickedNode);
            if (!path.empty())
            {
                validDestinations.push_back(std::move(path));
                return validDestinations;
            }
        }

        candidateZones.erase(candidateZones.begin() + zoneIndex);
    }

    return validDestinations;
}

const std::vector<WorldLocation> TravelMgr::GetTeleportLocations(Player* bot)
{
    return GetTeleportLocations(bot, bot->GetLevel());
}

const std::vector<WorldLocation> TravelMgr::GetTeleportLocations(Player* bot, uint32 level)
{
    std::map<uint8, std::vector<InnInfo>> const& cache =
        bot->GetTeamId() == TEAM_ALLIANCE ? allianceHubsPerLevelCache : hordeHubsPerLevelCache;

    std::vector<WorldLocation> locs;
    // Called from map threads: find() must not insert.
    if (auto const itr = cache.find(static_cast<uint8>(level)); itr != cache.end())
    {
        for (InnInfo const& hub : itr->second)
        {
            if (IsThere(bot, hub.phase))
            {
                locs.push_back(hub.loc);
            }
        }
    }

    return locs;
}

const std::vector<WorldLocation> TravelMgr::GetTravelHubs(Player* bot)
{
    return GetTeleportLocations(bot);
}

TravelMgr::InnInfo const* TravelMgr::GetNearestInn(Player const* bot, WorldLocation const& pos) const
{
    InnInfo const* nearest = nullptr;
    float minDistance = 0.0f;
    for (InnInfo const& inn : GetInns(bot->GetTeamId()))
    {
        if (inn.loc.GetMapId() != pos.GetMapId())
        {
            continue;
        }

        float const distance = pos.GetExactDistSq(inn.loc);
        if ((nearest && distance >= minDistance) || !IsThere(bot, inn.phase))
        {
            continue;
        }

        minDistance = distance;
        nearest = &inn;
    }

    return nearest;
}

std::vector<TravelMgr::QuestGiverPlace> TravelMgr::GetValidQuestGivers(Player* bot)
{
    std::vector<QuestGiverPlace> out;

    uint32 level = std::min<uint32>(bot->GetLevel(), sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL));
    auto levelIt = questGiverTeleportIndex.find(level);
    if (levelIt == questGiverTeleportIndex.end())
    {
        return out;
    }

    auto teamIt = levelIt->second.find(bot->GetTeamId());
    if (teamIt == levelIt->second.end())
    {
        return out;
    }

    int32 botLevel = (int32)bot->GetLevel();
    uint32 raceMask = bot->getRaceMask();
    uint32 classMask = bot->getClassMask();
    int32 lowLevelDiff = sWorld->getIntConfig(CONFIG_QUEST_LOW_LEVEL_HIDE_DIFF);

    for (auto const& cand : teamIt->second)
    {
        int32 effQuestLevel = (cand.questLevel > 0) ? cand.questLevel : (int32)botLevel;
        if (botLevel + QUEST_MAX_LEVELS_ABOVE_BOT < effQuestLevel)
        {
            continue;
        }
        // A negative hide-diff disables the low-level filter (core convention).
        if (lowLevelDiff >= 0 && botLevel > effQuestLevel + lowLevelDiff && !cand.requiredClasses)
        {
            continue;
        }
        if (cand.allowableRaces && !(cand.allowableRaces & raceMask))
        {
            continue;
        }
        // As in cmangos, not one that the bot cannot see.
        if (cand.loc.GetMapId() == bot->GetMapId() && !(cand.phaseMask & bot->GetPhaseMask()))
        {
            continue;
        }
        if (cand.requiredClasses && !(cand.requiredClasses & classMask))
        {
            continue;
        }

        auto const* quest = sObjectMgr->GetQuestTemplate(cand.questId);
        if (!quest)
        {
            continue;
        }
        if (bot->GetQuestStatus(cand.questId) != QUEST_STATUS_NONE)
        {
            continue;
        }
        if (PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot); botAI && botAI->IsQuestBlocked(cand.questId))
        {
            continue;
        }
        if (!bot->CanTakeQuest(quest, false) || !bot->CanAddQuest(quest, false))
        {
            continue;
        }
        if (NewRpgHelpers::IsRepeatQuest(bot, quest))
        {
            continue;
        }
        // Also no escort and no vehicle, which the bot would not accept.
        if (!NewRpgHelpers::IsQuestCapableDoing(bot, quest))
        {
            continue;
        }

        // The team bucket only guarantees the right side: neutral and friendly spawns are both
        // valid, hostile ones are skipped.
        CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(cand.giverEntry);
        if (creatureTemplate)
        {
            FactionTemplateEntry const* factionEntry = sFactionTemplateStore.LookupEntry(creatureTemplate->faction);
            if (factionEntry &&
                Unit::GetFactionReactionTo(bot->GetFactionTemplateEntry(), factionEntry) <= REP_UNFRIENDLY)
            {
                continue;
            }
        }

        out.push_back({cand.loc, cand.areaId});
    }

    return out;
}

void TravelMgr::PrepareZone2LevelBracket()
{
    // Classic WoW - starter zones
    zone2LevelBracket[AREA_DUN_MOROGH] = {5, 12};
    zone2LevelBracket[AREA_ELWYNN_FOREST] = {5, 12};
    zone2LevelBracket[AREA_DUROTAR] = {5, 12};
    zone2LevelBracket[AREA_TIRISFAL_GLADES] = {5, 12};
    zone2LevelBracket[AREA_TELDRASSIL] = {5, 12};
    zone2LevelBracket[AREA_MULGORE] = {5, 12};
    zone2LevelBracket[AREA_EVERSONG_WOODS] = {5, 12};
    zone2LevelBracket[AREA_AZUREMYST_ISLE] = {5, 12};

    // Classic WoW - low level zones
    zone2LevelBracket[AREA_THE_BARRENS] = {10, 25};
    zone2LevelBracket[AREA_LOCH_MODAN] = {10, 20};
    zone2LevelBracket[AREA_WESTFALL] = {10, 21};
    zone2LevelBracket[AREA_SILVERPINE_FOREST] = {10, 23};
    zone2LevelBracket[AREA_DARKSHORE] = {10, 21};
    zone2LevelBracket[AREA_GHOSTLANDS] = {10, 22};
    zone2LevelBracket[AREA_BLOODMYST_ISLE] = {10, 21};

    // Classic WoW - mid-level zones
    zone2LevelBracket[AREA_DUSKWOOD] = {19, 33};
    zone2LevelBracket[AREA_WETLANDS] = {21, 30};
    zone2LevelBracket[AREA_REDRIDGE_MOUNTAINS] = {16, 28};
    zone2LevelBracket[AREA_HILLSBRAD_FOOTHILLS] = {20, 34};
    zone2LevelBracket[AREA_ASHENVALE] = {18, 33};
    zone2LevelBracket[AREA_THOUSAND_NEEDLES] = {24, 36};
    zone2LevelBracket[AREA_STONETALON_MOUNTAINS] = {16, 29};

    // Classic WoW - 30-52 zones
    zone2LevelBracket[AREA_BADLANDS] = {36, 46};
    zone2LevelBracket[AREA_SWAMP_OF_SORROWS] = {36, 46};
    zone2LevelBracket[AREA_DUSTWALLOW_MARSH] = {35, 46};
    zone2LevelBracket[AREA_AZSHARA] = {45, 52};
    zone2LevelBracket[AREA_STRANGLETHORN_VALE] = {32, 47};
    zone2LevelBracket[AREA_ARATHI_HIGHLANDS] = {30, 42};
    zone2LevelBracket[AREA_THE_HINTERLANDS] = {42, 51};
    zone2LevelBracket[AREA_SEARING_GORGE] = {45, 51};
    zone2LevelBracket[AREA_FERALAS] = {40, 52};
    zone2LevelBracket[AREA_DESOLACE] = {30, 41};
    zone2LevelBracket[AREA_TANARIS] = {41, 52};

    // Classic WoW - top level zones
    zone2LevelBracket[AREA_BLASTED_LANDS] = {52, 57};
    zone2LevelBracket[AREA_WESTERN_PLAGUELANDS] = {50, 60};
    zone2LevelBracket[AREA_BURNING_STEPPES] = {51, 60};
    zone2LevelBracket[AREA_EASTERN_PLAGUELANDS] = {54, 62};
    zone2LevelBracket[361] = {47, 57};  // Felwood (no AREA_ define)
    zone2LevelBracket[490] = {49, 56};  // Un'Goro Crater (no AREA_ define)
    zone2LevelBracket[AREA_WINTERSPRING] = {54, 61};
    zone2LevelBracket[AREA_SILITHUS] = {54, 63};

    // The Burning Crusade zones
    zone2LevelBracket[AREA_HELLFIRE_PENINSULA] = {58, 66};
    zone2LevelBracket[AREA_NAGRAND] = {64, 70};
    zone2LevelBracket[AREA_TEROKKAR_FOREST] = {62, 73};
    zone2LevelBracket[AREA_SHADOWMOON_VALLEY] = {66, 73};
    zone2LevelBracket[AREA_ZANGARMARSH] = {60, 67};
    zone2LevelBracket[AREA_BLADES_EDGE_MOUNTAINS] = {64, 73};
    zone2LevelBracket[AREA_NETHERSTORM] = {67, 73};
    zone2LevelBracket[AREA_ISLE_OF_QUEL_DANAS] = {68, 73};

    // Wrath of the Lich King zones
    zone2LevelBracket[AREA_DRAGONBLIGHT] = {71, 77};
    zone2LevelBracket[AREA_ZUL_DRAK] = {74, 80};
    zone2LevelBracket[AREA_THE_STORM_PEAKS] = {77, 80};
    zone2LevelBracket[210] = {77, 80};  // Icecrown Glacier (no AREA_ define)
    zone2LevelBracket[AREA_GRIZZLY_HILLS] = {72, 78};
    zone2LevelBracket[AREA_HOWLING_FJORD] = {68, 74};
    zone2LevelBracket[AREA_CRYSTALSONG_FOREST] = {77, 80};
    zone2LevelBracket[AREA_BOREAN_TUNDRA] = {68, 75};
    zone2LevelBracket[AREA_SHOLAZAR_BASIN] = {75, 80};
    zone2LevelBracket[AREA_WINTERGRASP] = {79, 80};

    // Override with values from config
    for (auto const& [zoneId, bracketPair] : sPlayerbotAIConfig.ZoneBrackets)
    {
        zone2LevelBracket[zoneId] = {bracketPair.first, bracketPair.second};
    }
}

void TravelMgr::PrepareAreas()
{
    creatureAreas.clear();
    objectAreas.clear();
    creaturesOfArea.clear();
    areaLevels.clear();

    // The creatures that are no friend of a side give the level of an area without an own one.
    std::unordered_map<uint32, std::pair<int32, int32>> creatureLevels;
    FactionTemplateEntry const* human = sFactionTemplateStore.LookupEntry(1);
    FactionTemplateEntry const* orc = sFactionTemplateStore.LookupEntry(2);
    auto const isFriend = [](FactionTemplateEntry const* side, FactionTemplateEntry const* faction)
    { return side && faction && Unit::GetFactionReactionTo(side, faction) > REP_NEUTRAL; };
    auto const getArea = [](SpawnData const& spawn) -> uint32
    {
        Map* map = IsContinent(spawn.mapid) ? sMapMgr->FindMap(spawn.mapid, 0) : nullptr;
        return map ? map->GetAreaId(PHASEMASK_NORMAL, spawn.posX, spawn.posY, spawn.posZ) : 0;
    };

    for (auto const& [spawnId, spawn] : sObjectMgr->GetAllCreatureData())
    {
        uint32 const areaId = getArea(spawn);
        CreatureTemplate const* creature = areaId ? sObjectMgr->GetCreatureTemplate(spawn.id) : nullptr;
        if (!creature)
        {
            continue;
        }

        creatureAreas[spawnId] = areaId;
        creaturesOfArea[areaId].push_back(spawnId);
        FactionTemplateEntry const* faction = sFactionTemplateStore.LookupEntry(creature->faction);
        if (isFriend(human, faction) || isFriend(orc, faction))
        {
            continue;
        }

        creatureLevels[areaId].first += creature->maxlevel;
        ++creatureLevels[areaId].second;
    }

    for (auto const& [spawnId, spawn] : sObjectMgr->GetAllGOData())
    {
        if (uint32 const areaId = getArea(spawn))
        {
            objectAreas[spawnId] = areaId;
        }
    }

    // TravelMgr::GetAreaLevel of cmangos: the own level, else the mean of its parts, else that of its creatures, else
    // that of its zone.
    std::unordered_map<uint32, std::vector<uint32>> parts;
    for (AreaTableEntry const* area : sAreaTableStore)
    {
        if (area->zone)
        {
            parts[area->zone].push_back(area->ID);
        }
    }

    std::unordered_map<uint32, int32> ownLevels;
    for (AreaTableEntry const* area : sAreaTableStore)
    {
        auto const creatures = creatureLevels.find(area->ID);
        if (area->area_level > 0)
        {
            ownLevels[area->ID] = area->area_level;
        }
        else if (area->zone && creatures != creatureLevels.end())
        {
            ownLevels[area->ID] = std::max(1, creatures->second.first / creatures->second.second);
        }
    }

    for (AreaTableEntry const* area : sAreaTableStore)
    {
        if (area->zone || ownLevels.contains(area->ID))
        {
            continue;
        }

        int32 sum = 0;
        int32 count = 0;
        for (uint32 const part : parts[area->ID])
        {
            if (auto const level = ownLevels.find(part); level != ownLevels.end())
            {
                sum += level->second;
                ++count;
            }
        }

        auto const creatures = creatureLevels.find(area->ID);
        if (count)
        {
            areaLevels[area->ID] = std::max(1, sum / count);
        }
        else if (creatures != creatureLevels.end())
        {
            areaLevels[area->ID] = std::max(1, creatures->second.first / creatures->second.second);
        }
    }

    exploreAreas.clear();
    for (auto const& [areaId, spawns] : creaturesOfArea)
    {
        if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId); area && area->exploreFlag)
        {
            exploreAreas.push_back(areaId);
        }
    }

    areaLevels.insert(ownLevels.begin(), ownLevels.end());
    for (AreaTableEntry const* area : sAreaTableStore)
    {
        if (auto const zone = areaLevels.find(area->zone);
            area->zone && !areaLevels.contains(area->ID) && zone != areaLevels.end())
        {
            int32 const level = zone->second;
            areaLevels[area->ID] = level;
        }
    }

    LOG_INFO("playerbots", ">> Prepared the areas of {} creatures and {} objects, and the levels of {} areas.",
             creatureAreas.size(), objectAreas.size(), areaLevels.size());
}

int32 TravelMgr::GetAreaLevel(uint32 areaId) const
{
    auto const itr = areaLevels.find(areaId);
    return itr == areaLevels.end() ? 0 : itr->second;
}

uint32 TravelMgr::GetSpawnArea(ObjectGuid::LowType spawnId, bool isCreature) const
{
    auto const& areas = isCreature ? creatureAreas : objectAreas;
    auto const itr = areas.find(spawnId);
    return itr == areas.end() ? 0 : itr->second;
}

std::vector<uint32> TravelMgr::FindAreas(std::string const& name) const
{
    std::vector<uint32> same;
    std::vector<uint32> similar;
    for (AreaTableEntry const* area : sAreaTableStore)
    {
        if (name.empty() || !creaturesOfArea.contains(area->ID))
        {
            continue;
        }

        // Only the language of the client files is there.
        for (char const* areaName : area->area_name)
        {
            if (!areaName || !*areaName)
            {
                continue;
            }

            if (StringEqualI(areaName, name))
            {
                same.push_back(area->ID);
            }
            else if (StringContainsStringI(areaName, name))
            {
                similar.push_back(area->ID);
            }

            break;
        }
    }

    return same.empty() ? similar : same;
}

std::vector<uint32> TravelMgr::FindCreatures(std::string const& name)
{
    std::vector<uint32> same;
    std::vector<uint32> similar;
    for (auto const& [entry, creature] : *sObjectMgr->GetCreatureTemplates())
    {
        if (StringEqualI(creature.Name, name))
        {
            same.push_back(entry);
        }
        else if (same.empty() && StringContainsStringI(creature.Name, name))
        {
            similar.push_back(entry);
        }
    }

    return same.empty() ? similar : same;
}

std::vector<WorldPosition> TravelMgr::GetPlacesOf(std::vector<uint32> const& creatures)
{
    std::vector<WorldPosition> places;
    if (creatures.empty())
    {
        return places;
    }

    std::unordered_set<uint32> const entries(creatures.begin(), creatures.end());
    for (auto const& [spawnId, spawn] : sObjectMgr->GetAllCreatureData())
    {
        if (MapEntry const* map = entries.contains(spawn.id) ? sMapStore.LookupEntry(spawn.mapid) : nullptr;
            map && map->IsContinent())
        {
            places.emplace_back(spawn.mapid, spawn.posX, spawn.posY, spawn.posZ);
        }
    }

    return places;
}

std::vector<WorldPosition> TravelMgr::GetCreaturePlaces(uint32 areaId) const
{
    std::vector<WorldPosition> places;
    auto const itr = creaturesOfArea.find(areaId);
    if (itr == creaturesOfArea.end())
    {
        return places;
    }

    for (ObjectGuid::LowType const spawnId : itr->second)
    {
        if (CreatureData const* spawn = sObjectMgr->GetCreatureData(spawnId))
        {
            places.emplace_back(spawn->mapid, spawn->posX, spawn->posY, spawn->posZ);
        }
    }

    return places;
}

WorldPosition TravelMgr::GetRandomCreaturePlace(uint32 areaId) const
{
    auto const itr = creaturesOfArea.find(areaId);
    if (itr == creaturesOfArea.end() || itr->second.empty())
    {
        return WorldPosition();
    }

    CreatureData const* spawn = sObjectMgr->GetCreatureData(itr->second[urand(0, itr->second.size() - 1)]);
    return spawn ? WorldPosition(spawn->mapid, spawn->posX, spawn->posY, spawn->posZ) : WorldPosition();
}

/// From cmangos (TravelDestinationPurpose::Boss), without those that belong to the Alliance or the Horde.
static bool IsBoss(CreatureTemplate const* creature)
{
    FactionTemplateEntry const* faction = sFactionTemplateStore.LookupEntry(creature->faction);
    return faction && !(faction->ourMask & (FACTION_MASK_ALLIANCE | FACTION_MASK_HORDE)) && !creature->npcflag &&
           creature->lootid &&
           (creature->rank == CREATURE_ELITE_ELITE || creature->rank == CREATURE_ELITE_RAREELITE ||
            creature->rank == CREATURE_ELITE_WORLDBOSS || creature->rank == CREATURE_ELITE_RARE);
}

/// Where a bot arrives at an innkeeper or a flight master. In the inn of Valgarde the floor in front of the innkeeper
/// is a hall below it, and the walking map has no way out of there: then it is the place of the innkeeper itself.
static WorldPosition GetPlaceInFront(Map const* map, CreatureData const& npc)
{
    constexpr float DISTANCE = 5.0f;
    constexpr float FLOOR_DIFFERENCE_MAX = 2.0f;
    float const x = npc.posX + std::cos(npc.orientation) * DISTANCE;
    float const y = npc.posY + std::sin(npc.orientation) * DISTANCE;
    float const z = npc.posZ + 0.5f;
    float const floor = map->GetHeight(npc.phaseMask, x, y, z + 0.5f);
    float const orientation = npc.orientation + float(M_PI);
    if (floor > INVALID_HEIGHT && std::fabs(floor - npc.posZ) > FLOOR_DIFFERENCE_MAX)
    {
        return WorldPosition(npc.mapid, npc.posX, npc.posY, z, orientation);
    }

    return WorldPosition(npc.mapid, x, y, z, orientation);
}

void TravelMgr::PrepareDestinationCache()
{
    uint32 maxLevel = sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
    uint32 flightMastersCount = 0;
    uint32 innkeepersCount = 0;
    uint32 auctioneerCount = 0;

    LOG_INFO("playerbots", "Preparing destination caches for {} levels...", maxLevel);
    // Temporary map to group creatures by entry and area
    std::map<std::tuple<uint16, int32, int32, int32>, std::vector<CreatureData>> tempLocsCache;
    std::map<uint32, std::map<uint32, std::vector<WorldLocation>>> tempCreatureCache;
    std::map<uint32, std::vector<BossPlace>> bossPlaces;
    for (auto const& [guid, creatureData] : sObjectMgr->GetAllCreatureData())
    {
        CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(creatureData.id);
        if (!creatureTemplate)
        {
            continue;
        }

        uint16 mapId = creatureData.mapid;
        if (!IsContinent(mapId))
        {
            continue;
        }

        float x = creatureData.posX;
        float y = creatureData.posY;
        float z = creatureData.posZ;
        float orient = creatureData.orientation;
        uint32 templateEntry = creatureData.id;

        if (auto const zone = sPlayerbotAIConfig.NoFlyZoneCreatures.find(templateEntry);
            zone != sPlayerbotAIConfig.NoFlyZoneCreatures.end())
        {
            noFlyZones.push_back({WorldPosition(mapId, x, y, z), zone->second});
        }

        Map* map = sMapMgr->FindMap(mapId, 0);
        if (!map)
        {
            continue;
        }

        AreaTableEntry const* area = sAreaTableStore.LookupEntry(GetSpawnArea(guid, /*isCreature*/ true));
        if (!area)
        {
            continue;
        }

        uint32 areaId = area->zone ? area->zone : area->ID;

        if (IsBoss(creatureTemplate))
        {
            bossPlaces[templateEntry].push_back({templateEntry, WorldLocation(mapId, x, y, z), area->ID});
        }

        // CREATURES
        if (creatureTemplate->npcflag == 0 && creatureTemplate->lootid != 0 &&
            creatureTemplate->maxlevel - creatureTemplate->minlevel < 3 && creatureTemplate->Entry != 32820 &&
            creatureTemplate->Entry != 24196 && creatureTemplate->Entry != 30627 && creatureTemplate->Entry != 30617 &&
            creatureData.spawntimesecs < 1000 && creatureTemplate->faction != 11 && creatureTemplate->faction != 71 &&
            creatureTemplate->faction != 79 && creatureTemplate->faction != 85 && creatureTemplate->faction != 188 &&
            creatureTemplate->faction != 1575 && (creatureTemplate->unit_flags & 256) == 0 &&
            (creatureTemplate->unit_flags & 4096) == 0 && creatureTemplate->rank == 0)
        {
            int32 const roundX = static_cast<int32>(std::round(x / 50.0f));
            int32 const roundY = static_cast<int32>(std::round(y / 50.0f));
            int32 const roundZ = static_cast<int32>(std::round(z / 50.0f));
            tempLocsCache[std::make_tuple(mapId, roundX, roundY, roundZ)].push_back(creatureData);
            tempCreatureCache[templateEntry][areaId].push_back(WorldLocation(mapId, x, y, z));
        }
        // FLIGHT MASTERS
        // Entry 29480 is Grimwing (Storm Peaks) — has FLIGHTMASTER flag but
        // isn't a real usable flight master; skip it.
        else if ((creatureTemplate->npcflag & UNIT_NPC_FLAG_FLIGHTMASTER ||
                  creatureTemplate->npcflag & UNIT_NPC_FLAG_INNKEEPER) &&
                 creatureTemplate->Entry != 29480)
        {
            FactionTemplateEntry const* factionEntry = sFactionTemplateStore.LookupEntry(creatureTemplate->faction);
            if (!factionEntry)
            {
                continue;
            }

            bool forHorde = !(factionEntry->hostileMask & 4);
            bool forAlliance = !(factionEntry->hostileMask & 2);
            NpcPhase const phase = {areaId, area->ID, creatureData.phaseMask};

            if (creatureTemplate->npcflag & UNIT_NPC_FLAG_FLIGHTMASTER)
            {
                WorldPosition pos(mapId, x, y, z, orient);
                if (forHorde)
                {
                    FlightMasterInfo info;
                    info.pos = pos;
                    info.zoneId = areaId;
                    info.taxiNodeId = sObjectMgr->GetNearestTaxiNode(x, y, z, mapId, TEAM_HORDE);
                    info.templateEntry = templateEntry;
                    info.dbGuid = guid;
                    info.phase = phase;
                    hordeFlightMasterCache[guid] = info;
                }

                if (forAlliance)
                {
                    FlightMasterInfo info;
                    info.pos = pos;
                    info.zoneId = areaId;
                    info.taxiNodeId = sObjectMgr->GetNearestTaxiNode(x, y, z, mapId, TEAM_ALLIANCE);
                    info.templateEntry = templateEntry;
                    info.dbGuid = guid;
                    info.phase = phase;
                    allianceFlightMasterCache[guid] = info;
                }
                flightMastersCount++;

                // Zones that have flight masters but no innkeepers — use flight master as hub
                static const std::set<uint32> zonesWithoutInnkeeper = {AREA_BLASTED_LANDS,
                                                                       AREA_AZSHARA,
                                                                       AREA_WESTERN_PLAGUELANDS,
                                                                       AREA_BURNING_STEPPES,
                                                                       AREA_SEARING_GORGE,
                                                                       361,  // Felwood (47-57)
                                                                       490,  // Un'Goro Crater (49-56)
                                                                       AREA_CRYSTALSONG_FOREST,
                                                                       AREA_WINTERGRASP};
                if (zonesWithoutInnkeeper.count(areaId))
                {
                    LevelBracket bracket = zone2LevelBracket[areaId];
                    WorldPosition const loc = GetPlaceInFront(map, creatureData);
                    for (uint32 i = bracket.low; i <= bracket.high; i++)
                    {
                        if (forHorde)
                        {
                            hordeHubsPerLevelCache[i].push_back({loc, areaId, phase});
                        }
                        if (forAlliance)
                        {
                            allianceHubsPerLevelCache[i].push_back({loc, areaId, phase});
                        }
                    }
                }
            }
            else if (creatureTemplate->npcflag & UNIT_NPC_FLAG_INNKEEPER)
            {
                WorldPosition const loc = GetPlaceInFront(map, creatureData);

                // A city has no level bracket, but a bot can have its home there.
                if (forHorde)
                {
                    hordeInnCache.push_back({loc, areaId, phase});
                }
                if (forAlliance)
                {
                    allianceInnCache.push_back({loc, areaId, phase});
                }

                if (zone2LevelBracket.find(areaId) == zone2LevelBracket.end())
                {
                    continue;
                }

                LevelBracket bracket = zone2LevelBracket[areaId];
                for (uint32 i = bracket.low; i <= bracket.high; i++)
                {
                    if (forHorde)
                    {
                        hordeHubsPerLevelCache[i].push_back({loc, areaId, phase});
                    }

                    if (forAlliance)
                    {
                        allianceHubsPerLevelCache[i].push_back({loc, areaId, phase});
                    }
                    innkeepersCount++;
                }
            }
        }
        // === AUCTIONEERS ===
        else if (creatureTemplate->npcflag & UNIT_NPC_FLAG_AUCTIONEER)
        {
            FactionTemplateEntry const* factionEntry = sFactionTemplateStore.LookupEntry(creatureTemplate->faction);
            if (!factionEntry)
            {
                continue;
            }

            bool forHorde = !(factionEntry->hostileMask & 4);
            bool forAlliance = !(factionEntry->hostileMask & 2);

            if (!forHorde && !forAlliance)
            {
                continue;
            }

            NpcLocation aLoc;
            aLoc.loc = WorldLocation(mapId, x + cos(orient) * 3.0f, y + sin(orient) * 3.0f, z + 0.5f, orient + M_PI);
            aLoc.entry = templateEntry;

            if (forHorde)
            {
                hordeAuctioneerCache[mapId][areaId].push_back(aLoc);
            }

            if (forAlliance)
            {
                allianceAuctioneerCache[mapId][areaId].push_back(aLoc);
            }

            auctioneerCount++;
        }
    }

    // The client has a mount for both sides at Zabra'jin and Orebor Harborage, and a bot with the taxi cheat knows
    // every flight point.
    for (TeamId const team : {TEAM_ALLIANCE, TEAM_HORDE})
    {
        auto const& own = team == TEAM_ALLIANCE ? allianceFlightMasterCache : hordeFlightMasterCache;
        auto const& other = team == TEAM_ALLIANCE ? hordeFlightMasterCache : allianceFlightMasterCache;
        enemyTaxiNodes[team].clear();
        for (auto const& [guid, info] : other)
        {
            if (!own.contains(guid))
            {
                enemyTaxiNodes[team].insert(info.taxiNodeId);
            }
        }

        // One friendly flight master is enough. The other side can have another node for the same one.
        for (auto const& [guid, info] : own)
        {
            enemyTaxiNodes[team].erase(info.taxiNodeId);
            if (auto const itr = other.find(guid); itr != other.end())
            {
                enemyTaxiNodes[team].erase(itr->second.taxiNodeId);
            }
        }
    }

    hiddenFlightMasters.clear();
    for (auto const* cache : {&allianceFlightMasterCache, &hordeFlightMasterCache})
    {
        for (auto const& [guid, info] : *cache)
        {
            hiddenFlightMasters[info.taxiNodeId].push_back(info.phase);
        }
    }

    // Only a few areas have phases, so the search for a route finds most taxi nodes not in here.
    auto const canHide = [](NpcPhase const& phase) { return HasPhases(phase.zoneId) || HasPhases(phase.areaId); };
    std::erase_if(hiddenFlightMasters, [&canHide](auto const& node)
                  { return std::none_of(node.second.begin(), node.second.end(), canHide); });

    bosses.clear();
    for (auto const& [entry, places] : bossPlaces)
    {
        if (places.size() == 1 || sObjectMgr->GetCreatureTemplate(entry)->rank != CREATURE_ELITE_ELITE)
        {
            bosses.insert(bosses.end(), places.begin(), places.end());
        }
    }

    // Process temporary caches
    for (auto const& [gridTuple, creatureDataList] : tempLocsCache)
    {
        if (creatureDataList.size() >= 2)
        {
            CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(creatureDataList[0].id);
            uint32 level = (creatureTemplate->minlevel + creatureTemplate->maxlevel + 1) / 2;

            std::vector<WorldPosition> spawns;
            spawns.reserve(creatureDataList.size());
            for (CreatureData const& creatureData : creatureDataList)
            {
                spawns.emplace_back(std::get<0>(gridTuple), creatureData.posX, creatureData.posY, creatureData.posZ);
            }

            // A real spawn, not the grid key * 50, which can be up to 25 yd in the air or underground.
            WorldLocation const loc = WorldPosition(spawns, WP_MEAN_CENTROID);
            for (int32 l = int32(level) - int32(sPlayerbotAIConfig.GrindMaxLevelsAbove);
                 l <= int32(level) + int32(sPlayerbotAIConfig.GrindMaxLevelsBelow); l++)
            {
                if (l < 1 || l > int32(maxLevel))
                {
                    continue;
                }

                locsPerLevelCache[(uint8)l].push_back(loc);
            }
        }
    }
    for (auto const& [entry, areaMap] : tempCreatureCache)
    {
        for (auto const& [area, locList] : areaMap)
        {
            if (locList.size() > 3)
            {
                continue;
            }

            float totalX = 0, totalY = 0, totalZ = 0;
            for (auto const& loc : locList)
            {
                totalX += loc.GetPositionX();
                totalY += loc.GetPositionY();
                totalZ += loc.GetPositionZ();
            }
            float avgX = totalX / locList.size();
            float avgY = totalY / locList.size();
            float avgZ = totalZ / locList.size();
            creatureSpawnsByTemplate[entry].push_back(WorldLocation(locList[0].GetMapId(), avgX, avgY, avgZ, 0));
        }
    }
    // Add travel hubs based on player start locations
    for (uint32 i = 1; i < sRaceMgr->GetMaxRaces(); i++)
    {
        for (uint32 j = 1; j < MAX_CLASSES; j++)
        {
            PlayerInfo const* info = sObjectMgr->GetPlayerInfo(i, j);

            if (!info)
            {
                continue;
            }

            WorldPosition pos(info->mapId, info->positionX, info->positionY, info->positionZ, info->orientation);

            for (int32 l = 1; l <= 5; l++)
            {
                if ((1 << (i - 1)) & sRaceMgr->GetAllianceRaceMask())
                {
                    allianceHubsPerLevelCache[(uint8)l].push_back({pos, 0, {}});
                }
                else
                {
                    hordeHubsPerLevelCache[(uint8)l].push_back({pos, 0, {}});
                }
            }
            break;
        }
    }

    for (uint32 level = 1; level <= maxLevel; ++level)
    {
        uint8 const key = static_cast<uint8>(level);
        locsPerLevelCache.try_emplace(key);
        allianceHubsPerLevelCache.try_emplace(key);
        hordeHubsPerLevelCache.try_emplace(key);
    }

    LOG_INFO("playerbots", ">> {} flight masters, {} innkeepers, {} auctioneers collected.", flightMastersCount,
             innkeepersCount, auctioneerCount);
}

// The list is from cmangos (FISH_LOCATION).
void TravelMgr::PrepareFishingSpots()
{
    fishingSpots.clear();

    QueryResult result =
        PlayerbotsDatabase.Query("SELECT map_id, zone_id, area_id, x, y, z, o FROM playerbots_fishing_spot");
    if (!result)
    {
        LOG_WARN("playerbots", "No fishing spots: the table playerbots_fishing_spot is empty.");
        return;
    }

    uint32 count = 0;
    do
    {
        Field* fields = result->Fetch();
        uint32 const mapId = fields[0].Get<uint16>();
        uint32 const zoneId = fields[1].Get<uint32>();
        uint32 const areaId = fields[2].Get<uint32>();
        AreaTableEntry const* zone = sAreaTableStore.LookupEntry(zoneId);
        AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId);
        if (!zone || !area)
        {
            continue;
        }

        FishingSpot spot;
        spot.pos = WorldPosition(mapId, fields[3].Get<float>(), fields[4].Get<float>(), fields[5].Get<float>(),
                                 fields[6].Get<float>());
        auto const bracket = zone2LevelBracket.find(zoneId);
        spot.level = bracket != zone2LevelBracket.end() ? bracket->second.low : std::max(area->area_level, 0);
        spot.skill = sObjectMgr->GetFishingBaseSkillLevel(areaId);
        if (!spot.skill)
        {
            spot.skill = sObjectMgr->GetFishingBaseSkillLevel(zoneId);
        }
        // There is no fish in this zone.
        if (!spot.skill)
        {
            continue;
        }

        spot.team = area->team ? area->team : zone->team;
        fishingSpots[mapId].push_back(spot);
        ++count;
    } while (result->NextRow());

    LOG_INFO("playerbots", ">> Loaded {} fishing spots.", count);
}

WorldPosition TravelMgr::GetFishingSpot(Player* bot, float range, WorldPosition const& without) const
{
    // cmangos GatherTravelDestination::IsPossible
    constexpr int32 SKILL_BONUS = 5;
    constexpr float SAME_SPOT_RANGE = 5.0f;

    auto const spots = fishingSpots.find(bot->GetMapId());
    if (spots == fishingSpots.end())
    {
        return {};
    }

    int32 const skill = bot->GetSkillValue(SKILL_FISHING);
    uint32 const enemy = bot->GetTeamId() == TEAM_ALLIANCE ? AREATEAM_HORDE : AREATEAM_ALLY;
    bool const hasWithout = without != WorldPosition();
    std::vector<WorldPosition const*> found;
    for (FishingSpot const& spot : spots->second)
    {
        if (bot->GetExactDist2d(&spot.pos) <= range && spot.level <= bot->GetLevel() &&
            spot.skill <= skill + SKILL_BONUS && spot.team != enemy &&
            (!hasWithout || spot.pos.GetExactDist2d(&without) > SAME_SPOT_RANGE))
        {
            found.push_back(&spot.pos);
        }
    }

    return found.empty() ? WorldPosition() : *found[urand(0, found.size() - 1)];
}

void TravelMgr::PrepareCityPlaces()
{
    cityPlaces = {};

    // In Dalaran each side has a quarter where the other one is thrown out.
    auto const add = [this](auto const& data, CityPlaceType type, uint32 factionTemplate, uint32 focusId = 0)
    {
        Map* map = sMapMgr->FindMap(data.mapid, 0);
        if (!map)
        {
            return;
        }

        WorldPosition const pos(data.mapid, data.posX, data.posY, data.posZ, data.orientation);
        uint32 zoneId = 0;
        uint32 areaId = 0;
        map->GetZoneAndAreaId(PHASEMASK_NORMAL, zoneId, areaId, data.posX, data.posY, data.posZ);
        Capital const* capital = FindCapitalByZone(zoneId);
        if (!capital)
        {
            return;
        }

        FactionTemplateEntry const* faction = sFactionTemplateStore.LookupEntry(factionTemplate);
        for (TeamId const team : {TEAM_ALLIANCE, TEAM_HORDE})
        {
            uint32 const enemyArea = team == TEAM_ALLIANCE ? AREA_SUNREAVERS_SANCTUARY : AREA_THE_SILVER_ENCLAVE;
            uint32 const ownMask = team == TEAM_ALLIANCE ? FACTION_MASK_ALLIANCE : FACTION_MASK_HORDE;
            if ((capital->team == team || capital->team == TEAM_NEUTRAL) && areaId != enemyArea &&
                (!faction || !(faction->hostileMask & ownMask)))
            {
                cityPlaces[team][capital->zoneId].push_back({type, pos, focusId});
            }
        }
    };

    auto const sellsTabards = [](uint32 entry)
    {
        constexpr uint32 GUILD_TABARD = 5976;
        VendorItemData const* sold = sObjectMgr->GetNpcVendorItemList(entry);
        return sold && std::any_of(sold->m_items.begin(), sold->m_items.end(),
                                   [](VendorItem const* item) { return item->item == GUILD_TABARD; });
    };

    std::unordered_set<ObjectGuid::LowType> const eventSpawns = GetEventCreatureSpawns();
    for (auto const& [guid, data] : sObjectMgr->GetAllCreatureData())
    {
        CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(data.id);
        if (!creature || !creature->npcflag || eventSpawns.contains(guid))
        {
            continue;
        }

        constexpr uint32 OTHER =
            UNIT_NPC_FLAG_TRAINER | UNIT_NPC_FLAG_BATTLEMASTER | UNIT_NPC_FLAG_INNKEEPER | UNIT_NPC_FLAG_STABLEMASTER;
        if (creature->npcflag & UNIT_NPC_FLAG_BANKER)
        {
            add(data, CityPlaceType::Bank, creature->faction);
        }
        else if (creature->npcflag & UNIT_NPC_FLAG_AUCTIONEER)
        {
            add(data, CityPlaceType::Auctioneer, creature->faction);
        }
        else if (creature->npcflag & UNIT_NPC_FLAG_TABARDDESIGNER)
        {
            add(data, CityPlaceType::GuildMaster, creature->faction);
        }
        else if (sellsTabards(data.id))
        {
            add(data, CityPlaceType::TabardVendor, creature->faction);
        }
        else if (creature->npcflag & OTHER)
        {
            add(data, CityPlaceType::Other, creature->faction);
        }
    }

    for (auto const& [guid, data] : sObjectMgr->GetAllGOData())
    {
        GameObjectTemplate const* object = sObjectMgr->GetGameObjectTemplate(data.id);
        if (!object)
        {
            continue;
        }

        if (object->type == GAMEOBJECT_TYPE_MAILBOX || object->type == GAMEOBJECT_TYPE_GUILD_BANK)
        {
            add(data, object->type == GAMEOBJECT_TYPE_MAILBOX ? CityPlaceType::Mailbox : CityPlaceType::GuildVault, 0);
        }
        else if (object->type == GAMEOBJECT_TYPE_SPELL_FOCUS)
        {
            add(data, CityPlaceType::Workplace, 0, object->spellFocus.focusId);
        }
    }

    for (TeamId const team : {TEAM_ALLIANCE, TEAM_HORDE})
    {
        for (auto const& [zoneId, places] : cityPlaces[team])
        {
            std::array<uint32, 8> count{};
            for (CityPlace const& place : places)
            {
                ++count[size_t(place.type)];
            }

            LOG_DEBUG("playerbots",
                      "City {} for team {}: {} bankers, {} mailboxes, {} auctioneers, {} guild vaults, {} "
                      "guild masters, {} tabard vendors, {} places to work, {} others",
                      zoneId, uint32(team), count[0], count[1], count[2], count[3], count[4], count[5], count[6],
                      count[7]);
        }
    }
}

void TravelMgr::PrepareVendorPlaces()
{
    vendorPlaces = {};

    std::unordered_set<ObjectGuid::LowType> const eventSpawns = GetEventCreatureSpawns();
    for (auto const& [guid, data] : sObjectMgr->GetAllCreatureData())
    {
        CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(data.id);
        // Without an area it is on a map where no bot goes. A vendor that walks around is not at its place.
        uint32 const areaId = GetSpawnArea(guid, /*isCreature*/ true);
        if (!creature || !(creature->npcflag & (UNIT_NPC_FLAG_VENDOR | UNIT_NPC_FLAG_REPAIR)) || !areaId ||
            !(data.phaseMask & PHASEMASK_NORMAL) || data.movementType == WAYPOINT_MOTION_TYPE ||
            eventSpawns.contains(guid))
        {
            continue;
        }

        FactionTemplateEntry const* faction = sFactionTemplateStore.LookupEntry(creature->faction);
        for (TeamId const team : {TEAM_ALLIANCE, TEAM_HORDE})
        {
            // In Dalaran each side has a quarter where the other one is thrown out.
            uint32 const enemyArea = team == TEAM_ALLIANCE ? AREA_SUNREAVERS_SANCTUARY : AREA_THE_SILVER_ENCLAVE;
            uint32 const ownMask =
                FACTION_MASK_PLAYER | (team == TEAM_ALLIANCE ? FACTION_MASK_ALLIANCE : FACTION_MASK_HORDE);
            if (areaId == enemyArea || !faction || (faction->hostileMask & ownMask))
            {
                continue;
            }

            vendorPlaces[team][data.mapid].push_back(
                {WorldPosition(data.mapid, data.posX, data.posY, data.posZ, data.orientation), areaId,
                 (creature->npcflag & UNIT_NPC_FLAG_VENDOR) != 0, (creature->npcflag & UNIT_NPC_FLAG_REPAIR) != 0});
        }
    }
}

namespace
{
/// Spawns tagged for a positive game event sit in the upper half of these lists.
std::unordered_set<ObjectGuid::LowType> GetEventSpawns(auto const& eventGuids)
{
    std::unordered_set<ObjectGuid::LowType> eventSpawns;
    for (size_t i = sGameEventMgr->GetEventMap().size(); i < eventGuids.size(); ++i)
    {
        eventSpawns.insert(eventGuids[i].begin(), eventGuids[i].end());
    }

    return eventSpawns;
}
}  // namespace

std::unordered_set<ObjectGuid::LowType> TravelMgr::GetEventCreatureSpawns()
{
    return GetEventSpawns(sGameEventMgr->GameEventCreatureGuids);
}

std::unordered_set<ObjectGuid::LowType> TravelMgr::GetEventObjectSpawns()
{
    return GetEventSpawns(sGameEventMgr->GameEventGameobjectGuids);
}

void TravelMgr::PrepareQuestGiverTeleportIndex()
{
    questGiverTeleportIndex.clear();

    uint32 maxLevel = sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
    int32 const window = QUEST_MAX_LEVELS_ABOVE_BOT;
    uint32 candidateCount = 0;

    // Event givers (e.g. the AQ War Effort givers): `creature_queststarter` and `CanTakeQuest` ignore
    // event state, so without this they would be indexed all year.
    std::unordered_set<ObjectGuid::LowType> const eventSpawns = GetEventCreatureSpawns();

    auto const addGiver =
        [&](SpawnData const& spawn, uint32 creatureEntry, Quest const* quest, bool forAlliance, bool forHorde)
    {
        // Static worth/capable parts are baked out; level and core checks run at call time.
        // The quests of an event are only for a bot that meets the NPC: this list is made once, at the start.
        if (!quest || NewRpgHelpers::IsHandOverQuest(quest) || quest->IsSeasonal() ||
            (quest->GetType() != 0 && !quest->IsPVPQuest()) || quest->GetSuggestedPlayers() >= 2)
        {
            return;
        }

        QuestGiverTeleportCandidate cand;
        cand.questId = quest->GetQuestId();
        cand.giverEntry = creatureEntry;
        cand.phaseMask = spawn.phaseMask;
        cand.areaId = GetSpawnArea(spawn.spawnId, spawn.type == SPAWN_TYPE_CREATURE);

        // ~5y in front of the spawn, facing it (same offset idiom as the other hubs).
        float o = spawn.orientation;
        cand.loc = WorldLocation(spawn.mapid, spawn.posX + cos(o) * 5.0f, spawn.posY + sin(o) * 5.0f, spawn.posZ + 0.5f,
                                 o + M_PI);

        int32 qLevel = quest->GetQuestLevel();
        cand.questLevel = (qLevel > 0) ? (uint16)qLevel : 0;
        cand.allowableRaces = quest->GetAllowableRaces();
        cand.requiredClasses = quest->GetRequiredClasses();

        // Unknown quest levels span to maxLevel and are pruned at call time by CanTakeQuest. A class quest is never too
        // easy.
        uint32 lo = quest->GetMinLevel() > 0 ? quest->GetMinLevel() : 1;
        int32 hi = qLevel > 0 && !cand.requiredClasses ? qLevel + window : int32(maxLevel);
        for (uint32 level = lo; level <= maxLevel && (int32)level <= hi; ++level)
        {
            if (forAlliance)
            {
                questGiverTeleportIndex[level][TEAM_ALLIANCE].push_back(cand);
                ++candidateCount;
            }
            if (forHorde)
            {
                questGiverTeleportIndex[level][TEAM_HORDE].push_back(cand);
                ++candidateCount;
            }
        }
    };

    for (auto const& [guid, creData] : sObjectMgr->GetAllCreatureData())
    {
        if (eventSpawns.count(guid) || !IsContinent(creData.mapid))
        {
            continue;
        }

        CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(creData.id);
        if (!creatureTemplate)
        {
            continue;
        }

        auto const& relations = sObjectMgr->GetCreatureQuestRelationBounds(creData.id);
        if (relations.first == relations.second)
        {
            continue;
        }

        // Team filter from the giver's hostileMask (same idiom as PrepareDestinationCache).
        FactionTemplateEntry const* factionEntry = sFactionTemplateStore.LookupEntry(creatureTemplate->faction);
        if (!factionEntry)
        {
            continue;  // invalid faction template - skip defensively
        }
        bool forAlliance = !(factionEntry->hostileMask & 2);
        bool forHorde = !(factionEntry->hostileMask & 4);
        if (!forAlliance && !forHorde)
        {
            continue;
        }

        for (auto it = relations.first; it != relations.second; ++it)
        {
            addGiver(creData, creData.id, sObjectMgr->GetQuestTemplate(it->second), forAlliance, forHorde);
        }
    }

    // As in cmangos also objects, such as a poster.
    for (auto const& [guid, goData] : sObjectMgr->GetAllGOData())
    {
        if (!IsContinent(goData.mapid))
        {
            continue;
        }

        auto const& relations = sObjectMgr->GetGOQuestRelationBounds(goData.id);
        for (auto it = relations.first; it != relations.second; ++it)
        {
            addGiver(goData, 0, sObjectMgr->GetQuestTemplate(it->second), true, true);
        }
    }

    LOG_INFO("playerbots", ">> Prepared quest-giver teleport index: {} candidates across {} levels.", candidateCount,
             questGiverTeleportIndex.size());
}
