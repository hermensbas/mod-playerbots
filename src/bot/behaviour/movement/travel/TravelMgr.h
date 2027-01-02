/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TRAVELMGR_H
#define PLAYERBOTS_TRAVELMGR_H

#include "AiObject.h"
#include "CreatureData.h"
#include "GameObject.h"
#include "GridDefines.h"
#include "PlayerbotAIConfig.h"
#include <array>
#include <boost/functional/hash.hpp>
#include <cmath>
#include <map>
#include <random>
#include <unordered_set>

class Creature;
class GuidPosition;
class BotPathGenerator;
class ObjectGuid;
class Quest;
class Player;
class PlayerbotAI;

struct QuestStatusData;

namespace G3D
{
class Vector2;
class Vector3;
class Vector4;
}  // namespace G3D

// Constructor types for WorldPosition
enum WorldPositionConst
{
    WP_RANDOM = 0,
    WP_CENTROID = 1,
    WP_MEAN_CENTROID = 2,
    WP_CLOSEST = 3
};

typedef std::pair<int32, int32> mGridCoord;

/// Extension of WorldLocation with distance functions.
class WorldPosition : public WorldLocation
{
public:
    // Constructors
    /// Nowhere: `IsValid` says no.
    WorldPosition() : WorldLocation() {};
    /// From a place of the core.
    WorldPosition(WorldLocation const& loc) : WorldLocation(loc) {}
    /// A copy.
    WorldPosition(WorldPosition const& pos) : WorldLocation(pos), visitors(pos.visitors) {}
    /// From a text, as `to_string` makes it.
    WorldPosition(std::string const str);
    /// From a map and coordinates.
    WorldPosition(uint32 mapid, float x, float y, float z = 0.f, float orientation = 0.f)
        : WorldLocation(mapid, x, y, z, orientation)
    {
    }
    /// From a map and a place.
    WorldPosition(uint32 mapId, Position const& pos);
    /// Where this one is.
    WorldPosition(WorldObject const* wo);
    /// Out of several places: the first, the last or their middle.
    WorldPosition(std::vector<WorldPosition*> list, WorldPositionConst conType);
    /// Out of several places: the first, the last or their middle.
    WorldPosition(std::vector<WorldPosition> list, WorldPositionConst conType);
    /// The middle of a grid.
    WorldPosition(uint32 mapid, GridCoord grid);
    /// The middle of a cell.
    WorldPosition(uint32 mapid, CellCoord cell);
    /// The middle of a tile of the navmesh.
    WorldPosition(uint32 mapid, mGridCoord grid);

    // Setters
    /// Takes another place.
    void set(WorldLocation const& pos);
    /// Where this one is.
    void set(WorldObject const* wo);
    /// Takes another place.
    void set(WorldPosition const& pos);
    /// Changes one coordinate.
    void setX(float x);
    /// Changes one coordinate.
    void setY(float y);
    /// Changes one coordinate.
    void setZ(float z);

    // Getters
    /// Is any coordinate set?
    operator bool() const;
    /// Are the two places the same?
    friend bool operator==(WorldPosition const& p1, WorldPosition const& p2);
    /// Are the two places different?
    friend bool operator!=(WorldPosition const& p1, WorldPosition const& p2);

    /// A copy.
    WorldPosition& operator=(WorldPosition const&) = default;
    /// Adds the coordinates.
    WorldPosition& operator+=(WorldPosition const& p1);
    /// Takes the coordinates off.
    WorldPosition& operator-=(WorldPosition const& p1);

    /// The place as text, with ";" between the numbers.
    std::string const print();

    /// The place as text, with a line between the numbers.
    std::string const to_string();
    /// Cuts a text into parts.
    std::vector<std::string> split(std::string const& s, char delimiter);

    /// Writes places for a program that draws maps. `dim`: 0 = points, 1 = a line, 2 = an area.
    void printWKT(std::vector<WorldPosition> points, std::ostringstream& out, uint32 dim = 0, bool loop = false);
    /// Writes the place for a program that draws maps.
    void printWKT(std::ostringstream& out) { printWKT({*this}, out); }

    /// How many bots go here now.
    uint32 getVisitors() { return visitors; }

    /// Is it on a continent?
    bool isOverworld();
    /// Is it in water?
    bool isInWater();
    /// Is it under water?
    bool isUnderWater();
    /// Water that is too deep to walk through, also right above its surface: there the points of a path are.
    bool IsSwimPlace();
    /// Goes up to the surface.
    /// @return false when there is no water
    bool setAtWaterSurface();
    /// Moves to the nearest place on the navmesh.
    /// @return false when there is none near enough
    bool ClosestCorrectPoint(float maxRange, float maxHeight, bool withWater = false);
    /// Is it a real place?
    bool IsValid();

    /// This place, moved by another one.
    WorldPosition offset(WorldPosition* center);
    /// How far it is from the middle of the map.
    float size();

    /// Slow distance function using possible map transfers.
    float distance(WorldPosition* center);
    /// The distance to another place, also on another map.
    float distance(WorldPosition center) { return distance(&center); }

    /// About how far it is to another place. Faster than `distance`.
    float fDist(WorldPosition* center);
    /// About how far it is to another place. Faster than `distance`.
    float fDist(WorldPosition center) { return fDist(&center); }

    /// Projects this point onto segment p1->p2; returns the parametric position
    /// (0 = at p1, 1 = at p2). Returns 0 if the points span different maps or p1 == p2.
    float projectOnSegment(WorldPosition p1, WorldPosition p2);

    /// The one in the list that is nearest to this place.
    template <class T>
    std::pair<T, WorldPosition> closest(std::vector<std::pair<T, WorldPosition>> list)
    {
        return *std::min_element(list.begin(), list.end(),
                                 [this](std::pair<T, WorldPosition> i, std::pair<T, WorldPosition> j)
                                 { return this->distance(i.second) < this->distance(j.second); });
    }

    /// The one in the list that is nearest to this place.
    template <class T>
    std::pair<T, WorldPosition> closest(std::vector<T> list)
    {
        return closest(GetPosList(list));
    }

    /// Returns the closest point from the list.
    WorldPosition* closest(std::vector<WorldPosition*> list)
    {
        return *std::min_element(list.begin(), list.end(), [this](WorldPosition* i, WorldPosition* j)
                                 { return this->distance(i) < this->distance(j); });
    }

    /// The place in the list that is nearest.
    WorldPosition closest(std::vector<WorldPosition> list)
    {
        return *std::min_element(list.begin(), list.end(), [this](WorldPosition i, WorldPosition j)
                                 { return this->distance(i) < this->distance(j); });
    }

    /// Quick square distance in 2d plane.
    float sqDistance2d(WorldPosition center) { return GetExactDist2dSq(center.GetPositionX(), center.GetPositionY()); }

    /// Quick square distance calculation without map check. Used for getting the minimum distant points.
    float sqDistance(WorldPosition center)
    {
        return (GetPositionX() - center.GetPositionX()) * (GetPositionX() - center.GetPositionX()) +
               (GetPositionY() - center.GetPositionY()) * (GetPositionY() - center.GetPositionY()) +
               (GetPositionZ() - center.GetPositionZ()) * (GetPositionZ() - center.GetPositionZ());
    }

    /// The distance without the height, times itself.
    float sqDistance2d(WorldPosition* center)
    {
        return GetExactDist2dSq(center->GetPositionX(), center->GetPositionY());
    }

    /// The distance, times itself.
    float sqDistance(WorldPosition* center)
    {
        return (GetPositionX() - center->GetPositionX()) * (GetPositionX() - center->GetPositionX()) +
               (GetPositionY() - center->GetPositionY()) * (GetPositionY() - center->GetPositionY()) +
               (GetPositionZ() - center->GetPositionZ()) * (GetPositionZ() - center->GetPositionZ());
    }

    /// Returns the closest point of the list. Fast but only works for the same map.
    WorldPosition* closestSq(std::vector<WorldPosition*> list)
    {
        return *std::min_element(list.begin(), list.end(), [this](WorldPosition* i, WorldPosition* j)
                                 { return this->sqDistance(i) < this->sqDistance(j); });
    }

    /// The place in the list that is nearest. Faster than `closest`, and only on one map.
    WorldPosition closestSq(std::vector<WorldPosition> list)
    {
        return *std::min_element(list.begin(), list.end(), [this](WorldPosition i, WorldPosition j)
                                 { return this->sqDistance(i) < this->sqDistance(j); });
    }

    /// The direction to another place.
    float getAngleTo(WorldPosition endPos)
    {
        float ang = atan2(endPos.GetPositionY() - GetPositionY(), endPos.GetPositionX() - GetPositionX());
        return (ang >= 0) ? ang : 2 * static_cast<float>(M_PI) + ang;
    }

    /// The angle between two directions, seen from here.
    float getAngleBetween(WorldPosition dir1, WorldPosition dir2) { return abs(getAngleTo(dir1) - getAngleTo(dir2)); }

    /// On which side of a line this place is.
    float mSign(WorldPosition* p1, WorldPosition* p2)
    {
        return (GetPositionX() - p2->GetPositionX()) * (p1->GetPositionY() - p2->GetPositionY()) -
               (p1->GetPositionX() - p2->GetPositionX()) * (GetPositionY() - p2->GetPositionY());
    }

    /// Is it inside of this triangle?
    bool isInside(WorldPosition* p1, WorldPosition* p2, WorldPosition* p3);

    // Map functions. Player independent.
    /// What the game knows about its map, or nullptr.
    MapEntry const* getMapEntry();
    /// The number of the copy of its map.
    uint32 getInstanceId();
    /// Its map, or nullptr when there is none now.
    Map* getMap();
    /// How high the ground is here.
    float getHeight();  // remove const - whipowill

    /// The ships and lifts on its map. `entry`: only this one.
    std::set<Transport*> getTransports(uint32 entry = 0);

    /// Its cell.
    CellCoord getCellCoord() { return Acore::ComputeCellCoord(GetPositionX(), GetPositionY()); }
    /// Its grid.
    GridCoord getGridCoord()
    {
        CellCoord cellCoord = getCellCoord();
        Cell cell(cellCoord);
        return GridCoord(cell.GridX(), cell.GridY());
    }
    /// All grids between two places.
    std::vector<GridCoord> getGridCoord(WorldPosition secondPos);

    // Display functions
    /// Where it is on a picture of the whole world.
    WorldPosition getDisplayLocation();
    /// Where it is on a picture of the whole world.
    float getDisplayX() { return getDisplayLocation().GetPositionY() * -1.0; }

    /// Where it is on a picture of the whole world.
    float getDisplayY() { return getDisplayLocation().GetPositionX(); }

    /// The number of its area.
    uint16 getAreaId();
    /// Its area, or nullptr.
    AreaTableEntry const* getArea();
    /// The name of its area. `fullName`: with the areas around it. `zoneName`: only the zone.
    std::string const getAreaName(bool fullName = true, bool zoneName = false);

    /// Makes places out of points.
    std::vector<WorldPosition> fromPointsArray(std::vector<G3D::Vector3> path);

    // Pathfinding
    /// One search for a way to here. Empty when there is none.
    std::vector<WorldPosition> getPathStepFrom(WorldPosition startPos, Unit* bot);
    /// One search for a way to here.
    std::vector<WorldPosition> getPathStepFrom(WorldPosition startPos, BotPathGenerator& pathfinder);
    /// Goes on with a way to here, with several searches. `maxAttempt`: how many, 0 = as in the settings. `mustArrive`:
    /// for the last walk of a journey (BotPathGenerator::SetMustArrive).
    std::vector<WorldPosition> getPathFromPath(std::vector<WorldPosition> startPath, Unit* bot, uint8 maxAttempt = 0,
                                               bool mustArrive = false);
    /// The way to here with the largest searches, for a bot that would give up its trip otherwise. Empty when it does
    /// not arrive. Too slow for anything else.
    std::vector<WorldPosition> GetPathOfLastTry(WorldPosition startPos, Unit* bot);

    /// The way from there to here.
    std::vector<WorldPosition> getPathFrom(WorldPosition startPos, Unit* bot)
    {
        return getPathFromPath({startPos}, bot);
    }

    /// The way from here to there.
    std::vector<WorldPosition> getPathTo(WorldPosition endPos, Unit* bot) { return endPos.getPathFrom(*this, bot); }

    /// The path "reaches" this position when its last point is on
    /// the same map, within maxDistance horizontally, and within
    /// maxZDistance vertically. 3D Euclidean distance would falsely
    /// accept paths that end the right horizontal distance from us
    /// but on a roof/floor below. maxDistance == 0 falls back to
    /// targetPosRecalcDistance (0.1y).
    bool isPathTo(std::vector<WorldPosition> const& path, float const maxDistance = 0.0f,
                  float const maxZDistance = 2.0f) const
    {
        if (path.empty())
        {
            return false;
        }
        WorldPosition const& back = path.back();
        if (back.GetMapId() != GetMapId())
        {
            return false;
        }
        float const realMax = maxDistance > 0.0f ? maxDistance : sPlayerbotAIConfig.TargetPosRecalcDistance;
        if (GetExactDist2dSq(&back) >= realMax * realMax)
        {
            return false;
        }
        return std::fabs(back.GetPositionZ() - GetPositionZ()) < maxZDistance;
    }
    /// Cuts a way off where it is nearest to here.
    /// @return true when that is near enough
    bool cropPathTo(std::vector<WorldPosition>& path, float maxDistance = sPlayerbotAIConfig.TargetPosRecalcDistance);
    /// isPathTo for a goal of a bot. A path ends on the ground, or in the water as deep as the bot swims, but a
    /// creature or an object can be a few yards above or below it. Then the surface of the water counts, or the place
    /// on the navmesh right there, when the bot can reach the goal from it.
    bool IsReachedBy(std::vector<WorldPosition> const& path, float maxDistance, Unit const* bot) const;

    /// Where a bot goes to use what is here: right here, or beside it when it is on a thing that no walk goes up to
    /// (BotPathGenerator::FindSpotBeside).
    WorldPosition GetSpotToUse(WorldPosition const& startPos, Unit const* bot) const;

    /// Is there a way from here to there?
    bool canPathTo(WorldPosition endPos, Unit* bot) { return endPos.isPathTo(getPathTo(endPos, bot)); }

    /// How long a way is.
    float getPathLength(std::vector<WorldPosition> points)
    {
        float dist = 0.f;
        for (auto& p : points)
        {
            if (&p == &points.front())
            {
                dist = 0.f;
            }
            else
            {
                dist += std::prev(&p, 1)->distance(p);
            }
        }

        return dist;
    }

    /// Moves to a random place near by that the bot can reach.
    /// @return false when it cannot
    bool GetReachableRandomPointOnGround(Player* bot, float radius, bool randomRange = true);

    /// How many of these creatures would attack the bot here. Takes the others off the list.
    uint32 getUnitsAggro(GuidVector& units, Player* bot);

    // Creatures
    /// The creatures of the database within this range. `entry`: only this one, 0 = all.
    std::vector<CreatureData const*> getCreaturesNear(float radius = 0, uint32 entry = 0);

    // GameObjects
    /// The objects of the database within this range. `entry`: only this one, 0 = all.
    std::vector<GameObjectData const*> getGameObjectsNear(float radius = 0, uint32 entry = 0);

private:
    uint32 visitors = 0;
};

/// Writes a place into a packet.
inline ByteBuffer& operator<<(ByteBuffer& b, WorldPosition& guidP)
{
    b << guidP.GetMapId();
    b << guidP.GetPositionX();
    b << guidP.GetPositionY();
    b << guidP.GetPositionZ();
    b << guidP.GetOrientation();
    b << guidP.getVisitors();
    return b;
}

/// Reads a place out of a packet.
inline ByteBuffer& operator>>(ByteBuffer& b, [[maybe_unused]] WorldPosition& g)
{
    uint32 mapid;
    float coord_x;
    float coord_y;
    float coord_z;
    float orientation;
    uint32 visitors = 0;
    b >> mapid;
    b >> coord_x;
    b >> coord_y;
    b >> coord_z;
    b >> orientation;
    b >> visitors;

    return b;
}

/// Finds the creatures of one kind around a place, in the data of the core.
class FindPointCreatureData
{
public:
    /// Around which place, how far, and which creature. 0 = all.
    FindPointCreatureData(WorldPosition point1 = WorldPosition(), float radius1 = 0, uint32 entry1 = 0)
    {
        point = point1;
        radius = radius1;
        entry = entry1;
    }

    /// Keeps the creature when it fits.
    void operator()(CreatureData const& dataPair);
    /// What it found.
    std::vector<CreatureData const*> GetResult() const { return data; };

private:
    WorldPosition point;
    float radius;
    uint32 entry;

    std::vector<CreatureData const*> data;
};

/// Finds the objects of one kind around a place, in the data of the core.
class FindPointGameObjectData
{
public:
    /// Around which place, how far, and which object. 0 = all.
    FindPointGameObjectData(WorldPosition point1 = WorldPosition(), float radius1 = 0, uint32 entry1 = 0)
    {
        point = point1;
        radius = radius1;
        entry = entry1;
    }

    /// Keeps the object when it fits.
    void operator()(GameObjectData const& dataPair);
    /// What it found.
    std::vector<GameObjectData const*> GetResult() const { return data; };

private:
    WorldPosition point;
    float radius;
    uint32 entry;

    std::vector<GameObjectData const*> data;
};

/// A creature or an object together with its place.
class GuidPosition : public ObjectGuid, public WorldPosition
{
public:
    /// Nobody and nowhere.
    GuidPosition() : ObjectGuid(), WorldPosition(), loadedFromDB(false) {}
    /// One that is in the world now.
    GuidPosition(WorldObject* wo);
    /// A creature from the database.
    GuidPosition(CreatureData const& creData);
    /// An object from the database.
    GuidPosition(GameObjectData const& goData);
    /// What kind of creature it is, or nullptr.
    CreatureTemplate const* GetCreatureTemplate();
    /// What kind of object it is, or nullptr.
    GameObjectTemplate const* GetGameObjectTemplate();

    /// The one itself, or nullptr when it is not in the world now.
    WorldObject* GetWorldObject();
    /// The object, or nullptr when it is not in the world now.
    GameObject* GetGameObject();
    /// The unit, or nullptr when it is not in the world now.
    Unit* GetUnit();
    /// The creature, or nullptr when it is not in the world now.
    Creature* GetCreature();
    /// The player, or nullptr when it is not in the world now.
    Player* GetPlayer();

    /// Has this creature such a service?
    bool HasNpcFlag(NPCFlags flag);

    /// Is there anybody?
    operator bool() const { return !IsEmpty(); }
    /// Is it the same one?
    bool operator==(ObjectGuid const& guid) const { return GetRawValue() == guid.GetRawValue(); }
    /// Is it another one?
    bool operator!=(ObjectGuid const& guid) const { return GetRawValue() != guid.GetRawValue(); }
    /// The order in lists.
    bool operator<(ObjectGuid const& guid) const { return GetRawValue() < guid.GetRawValue(); }

private:
    bool loadedFromDB;
};

/// A list with the place of each one.
template <class T>
std::vector<std::pair<T, WorldPosition>> GetPosList(std::vector<T> oList)
{
    std::vector<std::pair<T, WorldPosition>> retList;
    for (auto& obj : oList)
    {
        retList.push_back(std::make_pair(obj, WorldPosition(obj)));
    }

    return retList;
};

/// A way from one map to another, and how long it is.
class mapTransfer
{
public:
    /// `portalLength1`: how long the way between the two maps is.
    mapTransfer(WorldPosition pointFrom1, WorldPosition pointTo1, float portalLength1 = 0.1f)
        : pointFrom(pointFrom1), pointTo(pointTo1), portalLength(portalLength1)
    {
    }

    /// Does it begin on the map of this place?
    bool isFrom(WorldPosition point) { return point.GetMapId() == pointFrom.GetMapId(); }

    /// Does it end on the map of this place?
    bool isTo(WorldPosition point) { return point.GetMapId() == pointTo.GetMapId(); }

    /// Where it begins.
    WorldPosition* getPointFrom() { return &pointFrom; }

    /// Where it ends.
    WorldPosition* getPointTo() { return &pointTo; }

    /// Does it begin or end on the map of this place?
    bool isUseful(WorldPosition point) { return isFrom(point) || isTo(point); }

    /// How far this place is from its nearer end.
    float distance(WorldPosition point)
    {
        return isUseful(point) ? (isFrom(point) ? point.distance(pointFrom) : point.distance(pointTo)) : 200000;
    }

    /// Does it go from the one map to the other?
    bool isUseful(WorldPosition start, WorldPosition end) { return isFrom(start) && isTo(end); }

    /// How long the whole way is.
    float distance(WorldPosition start, WorldPosition end)
    {
        return (isUseful(start, end) ? (start.distance(pointFrom) + portalLength + pointTo.distance(end)) : 200000);
    }

    /// About how long the whole way is.
    float fDist(WorldPosition start, WorldPosition end);

private:
    WorldPosition pointFrom;
    WorldPosition pointTo;
    float portalLength = 0.1f;
};

/// A destination for a bot to travel to and do something.
/// General container for all travel destinations.
class TravelMgr
{
public:
    /// An NPC and its place.
    struct NpcLocation
    {
        WorldLocation loc;
        uint32 entry;
    };

    /// A rare, a world boss, or an elite of which there is only one.
    struct BossPlace
    {
        uint32 entry;
        WorldLocation loc;
        uint32 areaId;
    };

    /// An inn or a flight master can be hidden until the bot has done a quest, such as those of the Shadow Vault.
    struct NpcPhase
    {
        uint32 zoneId = 0;
        uint32 areaId = 0;
        uint32 phaseMask = PHASEMASK_NORMAL;
    };

    /// A flight master: its place, its flight point, and who can see it.
    struct FlightMasterInfo
    {
        WorldPosition pos;
        uint32 zoneId;         // resolved once at cache load
        uint32 taxiNodeId;     // DBC taxi node nearest to this flight master
        uint32 templateEntry;  // creature template ID (for ObjectGuid construction)
        uint32 dbGuid;         // DB spawn GUID (for ObjectGuid construction)
        NpcPhase phase;
    };

    /// The only one, for the whole server.
    static TravelMgr& instance()
    {
        static TravelMgr instance;

        return instance;
    }

    // Navigation
    /// Collects all places. The levels of the zones again after a reload of the settings.
    void Init();

    /// Near a creature that shoots everybody off a flying mount (Playerbots.NoFlyZone).
    bool IsInNoFlyZone(WorldPosition const& pos) const;
    /// Does the NPC exist for the bot? The quests of the bot decide it.
    static bool IsThere(Player const* bot, NpcPhase const& phase);
    /// Can the bot take off and land at this taxi node?
    bool IsFlightMasterThere(Player const* bot, uint32 taxiNodeId) const;
    /// The nearest flight master of its side, or nullptr.
    FlightMasterInfo const* GetNearestFlightMasterInfo(Player* bot) const;
    /// Flights to other zones for its level, each as a list of flight points.
    std::vector<std::vector<uint32>> GetOptimalFlightDestinations(Player* bot);
    /// The start zones of the blood elves and draenei are on the map of Outland.
    static bool IsContinent(uint32 mapId) { return mapId == 0 || mapId == 1 || mapId == 530 || mapId == 571; }
    /// Places with creatures of its level.
    const std::vector<WorldLocation> GetTeleportLocations(Player* bot);
    /// Places with creatures of this level.
    const std::vector<WorldLocation> GetTeleportLocations(Player* bot, uint32 level);
    /// Places with creatures of its level.
    const std::vector<WorldLocation> GetTravelHubs(Player* bot);
    // Where a bot spends its time in a city. The position is that of the NPC or the mailbox.
    enum class CityPlaceType : uint8
    {
        Bank,
        Mailbox,
        Auctioneer,
        GuildVault,
        GuildMaster,
        TabardVendor,
        // A forge, an anvil or a fire (`focusId`)
        Workplace,
        // Trainers, battlemasters, innkeepers and stables
        Other
    };
    /// A place in a city where bots like to be.
    struct CityPlace
    {
        CityPlaceType type;
        WorldPosition pos;
        uint32 focusId{0};
    };
    using CityPlaces = std::unordered_map<uint32, std::vector<CityPlace>>;
    /// By zone, for the cities that this side may enter.
    CityPlaces const& GetCityPlaces(TeamId team) const { return cityPlaces[team]; }
    /// An NPC to sell to or to repair at.
    struct VendorPlace
    {
        WorldPosition pos;
        uint32 areaId;
        bool sells;
        bool repairs;
    };
    // By map, for the NPCs that are not hostile to this side.
    using VendorPlaces = std::unordered_map<uint32, std::vector<VendorPlace>>;
    /// The vendors of one side.
    VendorPlaces const& GetVendorPlaces(TeamId team) const { return vendorPlaces[team]; }
    /// A random place at the water to fish, that is good for the level, the side and the skill of the bot. The
    /// orientation is the direction of the water. `without`: not this place.
    WorldPosition GetFishingSpot(Player* bot, float range, WorldPosition const& without = WorldPosition()) const;
    /// An inn of the side of a bot, with the spot in front of the innkeeper.
    struct InnInfo
    {
        WorldLocation loc;
        uint32 zoneId;
        NpcPhase phase;
    };

    /// Not every inn is there for each bot: ask IsThere.
    std::vector<InnInfo> const& GetInns(TeamId team) const
    {
        return team == TEAM_ALLIANCE ? allianceInnCache : hordeInnCache;
    }

    /// The closest inn for the bot on the map of the position, or nullptr.
    InnInfo const* GetNearestInn(Player const* bot, WorldLocation const& pos) const;
    /// Returns the world locations of quest givers the bot can accept a quest from right now
    /// (level/faction valid, no unmet prereq, not in progress, quest-log + item room).
    /// Backed by a startup-built per-(level, team) index; empty when there is no valid giver.
    struct QuestGiverPlace
    {
        WorldLocation loc;
        uint32 areaId;
    };
    /// Quest givers with something for the bot now.
    std::vector<QuestGiverPlace> GetValidQuestGivers(Player* bot);
    /// The flight points of its side in this zone. `excludeNode`: not this one.
    std::vector<uint32> GetFlightNodesInZone(Player const* bot, uint32 zoneId, uint32 excludeNode = 0) const;
    /// Places with creatures of this level.
    std::vector<WorldLocation> const& GetLocsPerLevelCache(uint8 level) const
    {
        // Called from map threads: find() must not insert. A game master can give a level above the maximum.
        static std::vector<WorldLocation> const none;
        auto const itr = locsPerLevelCache.find(level);
        return itr != locsPerLevelCache.end() ? itr->second : none;
    }
    /// The bosses of all dungeons, and where they stand.
    std::vector<BossPlace> const& GetBosses() const { return bosses; }

    /// One or more random places of the list. The nearer, the more likely.
    std::vector<WorldPosition*> getNextPoint(WorldPosition* center, std::vector<WorldPosition*> points,
                                             uint32 amount = 1);
    /// One or more random places of the list. The nearer, the more likely.
    std::vector<WorldPosition> getNextPoint(WorldPosition center, std::vector<WorldPosition> points, uint32 amount = 1);
    /// Adds a way between two maps. `makeShortcuts`: also all ways that go over it.
    void addMapTransfer(WorldPosition start, WorldPosition end, float portalDistance = 0.1f, bool makeShortcuts = true);
    /// Takes the ways between maps from the travel nodes.
    void loadMapTransfers();
    /// How long the way between two maps is.
    float mapTransDistance(WorldPosition start, WorldPosition end);
    /// About how long the way between two maps is.
    float fastMapTransDistance(WorldPosition start, WorldPosition end);

    std::unordered_map<std::pair<uint32, uint32>, std::vector<mapTransfer>, boost::hash<std::pair<uint32, uint32>>>
        mapTransfersMap;

    /// The creature spawns that exist only while a game event runs.
    static std::unordered_set<ObjectGuid::LowType> GetEventCreatureSpawns();
    /// Objects that are only there during an event of the calendar.
    static std::unordered_set<ObjectGuid::LowType> GetEventObjectSpawns();
    /// The level of an area for a bot (GetAreaLevel of cmangos), or 0 when nothing gives one.
    int32 GetAreaLevel(uint32 areaId) const;
    /// The area of a creature or gameobject spawn, or 0. It is read at the start: the map of another continent belongs
    /// to another thread.
    uint32 GetSpawnArea(ObjectGuid::LowType spawnId, bool isCreature) const;
    /// The areas with this name in any case, or else all areas with it in their name. Only those with creatures.
    std::vector<uint32> FindAreas(std::string const& name) const;
    /// Kinds of creatures: those with this name, or else those with a longer one.
    static std::vector<uint32> FindCreatures(std::string const& name);
    /// Where one of them stands, outside of dungeons.
    static std::vector<WorldPosition> GetPlacesOf(std::vector<uint32> const& creatures);
    /// Where the creatures of an area live.
    std::vector<WorldPosition> GetCreaturePlaces(uint32 areaId) const;
    /// The place of a random creature in this area.
    WorldPosition GetRandomCreaturePlace(uint32 areaId) const;
    /// The areas that a player can discover and where creatures live.
    std::vector<uint32> const& GetExploreAreas() const { return exploreAreas; }

private:
    /// Begins empty.
    TravelMgr() = default;
    /// Nothing to clean up.
    ~TravelMgr() = default;

    /// It cannot be copied.
    TravelMgr(TravelMgr const&) = delete;
    /// It cannot be assigned.
    TravelMgr& operator=(TravelMgr const&) = delete;

    /// It cannot be moved.
    TravelMgr(TravelMgr&&) = delete;
    /// It cannot be moved.
    TravelMgr& operator=(TravelMgr&&) = delete;

    // Navigation initialization
    /// Reads which levels fit to which zone.
    void PrepareZone2LevelBracket();
    /// The areas of all spawns, and the levels of the areas.
    void PrepareAreas();
    /// Collects flight masters, inns and places for each level. Once, at the start.
    void PrepareDestinationCache();
    /// Collects what there is to do in the cities. Once, at the start.
    void PrepareCityPlaces();
    /// Collects the vendors of both sides. Once, at the start.
    void PrepareVendorPlaces();
    /// Reads the places to fish from the database.
    void PrepareFishingSpots();
    /// Collects the quest givers for each level. Once, at the start.
    void PrepareQuestGiverTeleportIndex();

    /// A place where bots can fish.
    struct FishingSpot
    {
        WorldPosition pos;
        uint32 level;
        // The fishing skill without which most fish get away.
        int32 skill;
        // AreaTeams
        uint32 team;
    };

    /// The lowest and the highest level of a zone.
    struct LevelBracket
    {
        uint32 low;
        uint32 high;
    };

    /// One (quest, giver-spawn) pair a bot might accept. Static fields are pre-extracted so
    /// GetValidQuestGivers can early-exit on level/race/class without touching the Quest.
    struct QuestGiverTeleportCandidate
    {
        uint32 questId;
        uint32 giverEntry;  // creature entry (used for the fine faction-reaction check at call time), 0: object
        WorldLocation loc;  // precomputed: ~5y in front of the giver spawn
        uint16 questLevel;  // 0 = unknown (falls back to bot level), mirrors Player::GetQuestLevel
        uint32 phaseMask;
        uint32 areaId;
        uint32 allowableRaces;   // 0 = all; Quest::GetAllowableRaces bitmask
        uint32 requiredClasses;  // 0 = all; Quest::GetRequiredClasses bitmask
    };

    std::unordered_map<ObjectGuid::LowType, uint32> creatureAreas;
    std::unordered_map<ObjectGuid::LowType, uint32> objectAreas;
    std::unordered_map<uint32, std::vector<ObjectGuid::LowType>> creaturesOfArea;
    std::vector<uint32> exploreAreas;
    std::unordered_map<uint32, int32> areaLevels;

    // Navigation caches
    std::map<uint32, FlightMasterInfo> allianceFlightMasterCache;
    std::map<uint32, FlightMasterInfo> hordeFlightMasterCache;
    /// A place where bots do not fly, because a creature shoots them down.
    struct NoFlyZone
    {
        WorldPosition pos;
        float range;
    };

    std::vector<NoFlyZone> noFlyZones;
    // By taxi node: all its flight masters, when a quest can hide one of them
    std::unordered_map<uint32, std::vector<NpcPhase>> hiddenFlightMasters;
    // By TeamId: the taxi nodes with only flight masters of the other side.
    std::array<std::unordered_set<uint32>, 2> enemyTaxiNodes;
    std::map<uint8, std::vector<InnInfo>> allianceHubsPerLevelCache;
    std::map<uint8, std::vector<InnInfo>> hordeHubsPerLevelCache;
    std::vector<InnInfo> allianceInnCache;
    std::vector<InnInfo> hordeInnCache;
    std::unordered_map<uint16, std::unordered_map<uint32, std::vector<NpcLocation>>> hordeAuctioneerCache;
    std::unordered_map<uint16, std::unordered_map<uint32, std::vector<NpcLocation>>> allianceAuctioneerCache;
    std::array<CityPlaces, PVP_TEAMS_COUNT> cityPlaces;
    std::array<VendorPlaces, PVP_TEAMS_COUNT> vendorPlaces;
    // By map
    std::unordered_map<uint32, std::vector<FishingSpot>> fishingSpots;
    std::map<uint8, std::vector<WorldLocation>> locsPerLevelCache;
    std::vector<BossPlace> bosses;
    std::unordered_map<uint32, std::vector<WorldLocation>> creatureSpawnsByTemplate;
    std::map<uint32, LevelBracket> zone2LevelBracket;
    // Quest-giver teleport index, built once at startup by PrepareQuestGiverTeleportIndex.
    // Keyed by (level -> team -> candidates) so the hot path is an O(1) bucket lookup.
    std::map<uint32, std::map<TeamId, std::vector<QuestGiverTeleportCandidate>>> questGiverTeleportIndex;
    bool _isLoaded = false;
};

#define sTravelMgr TravelMgr::instance()

#endif
