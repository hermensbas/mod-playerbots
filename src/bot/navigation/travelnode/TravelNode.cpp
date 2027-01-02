/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "TravelNode.h"
#include "PlayerbotsDatabase.h"
#include "AreaDefines.h"
#include "BudgetValues.h"
#include "ConditionMgr.h"
#include "DBCStores.h"
#include "DetourCommon.h"
#include "EdgeDistance.h"
#include "GameTime.h"
#include "GridTerrainLoader.h"
#include "Group.h"
#include "LinkNet.h"
#include "MapMgr.h"
#include "MMapMgr.h"
#include "NewRpgHelpers.h"
#include "ObjectMgr.h"
#include "BotPathGenerator.h"
#include "Playerbots.h"
#include "RaceMgr.h"
#include "ServerFacade.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Transport.h"
#include "TransportMgr.h"
#include "TravelNodeWays.h"
#include "WithinAreaTrigger.h"
#include "World.h"
#include "WorldConfig.h"
#include <array>
#include <cfloat>
#include <cstdio>
#include <filesystem>
#include <future>
#include <iomanip>
#include <map>
#include <optional>
#include <queue>
#include <ranges>
#include <regex>
#include <set>
#include <span>
#include <thread>
#include <unordered_set>

namespace
{
// cmangos puts the node of an area trigger this far below the centre of the trigger, near the ground.
// From there it goes to the walkable ground (SnapToGround). A node this near to that ground belongs
// to the trigger.
constexpr float AREA_TRIGGER_NODE_Z_OFFSET = 4.0f;
constexpr float AREA_TRIGGER_NODE_TOLERANCE = 2.0f;

/// Search boxes for the walkable ground under or beside a node. The nearest ground in the first box
/// that has any is used, so a node stays on its own floor.
struct GroundSearchBox
{
    float range;
    float height;
};
constexpr std::array<GroundSearchBox, 3> GROUND_SEARCH_BOXES = {{{2.0f, 5.0f}, {5.0f, 5.0f}, {5.0f, 10.0f}}};
// For a creature without ground in those boxes: a statue on a block, or a giant in a pit.
constexpr std::array<GroundSearchBox, 1> CREATURE_SEARCH_BOXES = {{{15.0f, 10.0f}}};

// A node this near to the ground or the surface of the water stands on it.
constexpr float FLOOR_TOLERANCE = 2.0f;

// An area trigger entrance with a walk link shorter than this to a trigger exit keeps no other walk
// links (cmangos TravelNode::isUselessLink).
constexpr float AREA_TRIGGER_EXIT_LINK_RANGE = 20.0f;

// A path point more than this above or below the bot is on another level (a floor of a building, a
// cave under a hill). The closest point on the path is chosen on the level of the bot first.
constexpr float PATH_LEVEL_HEIGHT = 5.0f;

// How far ahead on its plan a bot takes its next goal, in yards. It makes its own way to it, so with a far goal it
// leaves the road of the plan. cmangos takes 150, but a bot thinks again after 20 yards at the latest (WaitForReach):
// the rest of that search is for nothing. Measured with 40, 60 and 150: with 40 the most bots arrive.
constexpr float STEP_DISTANCE = 40.0f;

// ClipPath ends a part of the path where it winds: longer than CLIP_WINDING_LENGTH along the path and
// more than CLIP_WINDING_RATIO times the straight distance (a junction, a ramp, a bend in a cave). The
// core finds its own path to the end of each part, so a part must not leave room for another branch.
constexpr float CLIP_WINDING_LENGTH = 30.0f;
constexpr float CLIP_WINDING_RATIO = 1.5f;

// Teleport spells in a route, as in cmangos: the hearthstone costs as much as a walk of this many
// minutes, a mage teleport as much as a walk of one minute.
constexpr uint32 SPELL_HEARTHSTONE = 8690;
constexpr int32 HEARTHSTONE_COST_MINUTES = 10;
// cmangos has 50 yards, because its bots have their home at an innkeeper. A random bot has its home anywhere in a
// city (RandomPlayerbotMgr), and more than one in three had no node that near.
constexpr float HOME_NODE_RANGE = 200.0f;

// Stormwind, Ironforge, Undercity, Darnassus, Thunder Bluff, Orgrimmar and Moonglade.
constexpr std::array<uint32, 7> MAGE_TELEPORT_SPELLS = {3561, 3562, 3563, 3565, 3566, 3567, 18960};
constexpr float TELEPORT_NODE_RANGE = 10.0f;

// A flight master, and so its travel node, is within this distance of its taxi node. At Amber Ledge it is 23 yards:
// with the 15 of cmangos no bot can fly to Coldarra.
constexpr float TAXI_NODE_RANGE = 25.0f;

// A taxi path end nearer than this to its travel node is on the node.
constexpr float TAXI_PATH_NODE_TOLERANCE = 0.1f;

// The bot is at the dock of a transport leg when it is nearer than this to the last point before
// the leg.
constexpr float TRANSPORT_DOCK_RANGE = 10.0f;

/// A dock node is the navmesh point nearest to the transport stop. The first search box is the one
/// of cmangos; the next ones are wider, but not higher, so that the dock does not go down to the
/// ground under the water of a harbour. An existing node within DOCK_NODE_MERGE_RANGE is used
/// instead of a new one.
struct DockSearchBox
{
    float range;
    float height;
};
constexpr std::array<DockSearchBox, 3> DOCK_SEARCH_BOXES = {{{20.0f, 1.0f}, {30.0f, 2.0f}, {40.0f, 3.0f}}};
constexpr float DOCK_NODE_MERGE_RANGE = 1.0f;

// The first choice for a dock is a point in this box around the stop from which the bot can walk away: the piece of
// navmesh that it belongs to has at least this many polys.
constexpr DockSearchBox DOCK_WAY_OUT_BOX = {20.0f, 6.0f};
constexpr size_t DOCK_WAY_OUT_POLYS = 400;
constexpr float DOCK_WAY_OUT_GRID_RANGE = 200.0f;

// A new node with the name of an old node within this distance is the same place: in another world database the
// innkeeper or spirit healer stands a little further.
constexpr float DOUBLE_NODE_RANGE = 100.0f;

// The old middle of an area stays, but not next to another one: a generation can choose a place nearby.
constexpr float MIDDLE_OF_AREA_RANGE = 50.0f;

// The lifts of Shattrath and of the Stormspire still move a few hundredths of a yard while they wait.
constexpr float LIFT_STOP_MOVE = 0.1f;
constexpr uint32 LIFT_STOP_TIME = 1 * IN_MILLISECONDS;

// An old way begins and ends within this distance of its nodes. And it has a point every few yards: a longer jump
// goes through a wall or the air.
constexpr float OLD_WAY_END_RANGE = 3.0f;
constexpr float OLD_WAY_MAX_JUMP = 20.0f;
constexpr float OLD_WAY_MAX_CLIMB = 10.0f;

// A node that a game master adds or removes gets links to nodes that are not farther away than this (cmangos).
// While people play that must not take longer, so the setting of the generation does not count here.
constexpr float WALK_LINK_RANGE = 2000.0f;

/// The same for the generation, as getNodes wants it: -1 = no limit.
float GetGenerationLinkRange()
{
    int32 const distance = sPlayerbotAIConfig.PathSearchTravelNodeMaxDistance;
    return distance ? float(distance) : -1.0f;
}

// The doors and gates of lifts, plungers and pumps move at most 12.1 yards up or down, the smallest lift 12.8. cmangos
// skips only the plunger, so its bots ride the door of the Undercity lift.
constexpr float LIFT_MIN_CLIMB = 12.5f;

/// Null when it does not move, or not enough to be a lift or a tram.
TransportAnimation const* GetLiftAnimation(uint32 entry)
{
    TransportAnimation const* animation = sTransportMgr->GetTransportAnimInfo(entry);
    if (!animation || animation->Path.empty())
    {
        return nullptr;
    }

    auto const [lowest, highest] =
        std::ranges::minmax(animation->Path | std::views::values, {}, &TransportAnimationEntry::Z);
    return highest->Z - lowest->Z < LIFT_MIN_CLIMB ? nullptr : animation;
}

// The speed of a taxi, and of a transport without a speed, in yards per second (cmangos).
constexpr float TAXI_FLIGHT_SPEED = 36.0f;
constexpr float DEFAULT_TRANSPORT_SPEED = 30.0f;

// A stored ride longer than this, or with a longer time than a day, is broken data (cmangos).
constexpr float MAX_RIDE_LENGTH = 100000.0f;
constexpr float MAX_RIDE_TIME = float(DAY);

// A route with a ride is not needed when the walk ends this near to the destination and is not slower (cmangos).
constexpr float WALK_INSTEAD_OF_RIDE_RANGE = 40.0f;

/// The length of a ride. The jump to another map does not count.
float GetPathLengthSameMap(std::vector<WorldPosition> const& path)
{
    float length = 0.0f;
    for (size_t i = 1; i < path.size(); ++i)
    {
        if (path[i].GetMapId() == path[i - 1].GetMapId())
        {
            length += path[i].GetExactDist(&path[i - 1]);
        }
    }

    return length;
}

/// The time of a ride in seconds: the transport speeds up, and slows down before the stop.
float GetTransportRideTime(float distance, float speed, float acceleration)
{
    if (distance <= 0.0f || speed <= 0.0f)
    {
        return 0.0f;
    }

    if (acceleration <= 0.0f)
    {
        return distance / speed;
    }

    if (distance < speed * speed / acceleration)
    {
        return 2.0f * std::sqrt(distance / acceleration);
    }

    return distance / speed + speed / acceleration;
}

/// Height of the dock above the stop of a ship or zeppelin, by display id. cmangos has no value for the zeppelins to
/// Northrend; their docks are as far below the stop as those of the other zeppelins.
float GetShipDockHeight(uint32 displayId)
{
    switch (displayId)
    {
        case 3015:  // Boat
            return 6.0f;
        case 3031:  // Zeppelin
        case 7546:  // Zeppelin, Horde (to Northrend)
            return -17.0f;
        case 7087:  // Moonspray
            return 4.88f;
        default:
            return 0.0f;
    }
}

/// Height of the entry below the stop of an elevator or tram, by display id. cmangos uses a
/// slightly different value for the elevator in its second pass over the animation.
float GetElevatorEntryHeight(uint32 displayId, bool secondPass)
{
    switch (displayId)
    {
        case 3831:  // Subway
            return -10.0f;
        case 807:  // Elevator
            return secondPass ? -1.24f : -1.25f;
        case 455:  // Undervator
            return -0.46f;
        default:
            return 0.0f;
    }
}

/// The spell of a gameobject or spell that teleports, after its trigger spell, or nullptr.
SpellInfo const* GetTeleportSpell(uint32 spellId)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo)
    {
        return nullptr;
    }

    if (spellInfo->Effects[EFFECT_0].TriggerSpell)
    {
        spellInfo = sSpellMgr->GetSpellInfo(spellInfo->Effects[EFFECT_0].TriggerSpell);
    }

    // An Orb of Translocation casts its teleport with a script (table spell_scripts).
    else if (auto const scripts = sSpellScripts.find(spellId); scripts != sSpellScripts.end())
    {
        for (auto const& [delay, script] : scripts->second)
        {
            if (script.command == SCRIPT_COMMAND_CAST_SPELL)
            {
                spellInfo = sSpellMgr->GetSpellInfo(script.CastSpell.SpellID);
            }
        }
    }

    if (!spellInfo)
    {
        return nullptr;
    }

    for (SpellEffectInfo const& effect : spellInfo->Effects)
    {
        if (effect.Effect == SPELL_EFFECT_TELEPORT_UNITS)
        {
            return spellInfo;
        }
    }

    return nullptr;
}

/// The destination of a teleport spell, from its first teleport effect that has one.
SpellTargetPosition const* GetTeleportTarget(SpellInfo const* spellInfo)
{
    for (uint8 effIndex = EFFECT_0; effIndex < MAX_SPELL_EFFECTS; ++effIndex)
    {
        if (spellInfo->Effects[effIndex].Effect != SPELL_EFFECT_TELEPORT_UNITS)
        {
            continue;
        }

        if (SpellTargetPosition const* target =
                sSpellMgr->GetSpellTargetPosition(spellInfo->Id, SpellEffIndex(effIndex)))
        {
            return target;
        }
    }

    return nullptr;
}

// The request of the generatenode command waits in the table of the bot values until the next server start.
constexpr char const* GENERATION_REQUEST_EVENT = "generate_travelnodes";

// The values of the column `origin`.
constexpr char const* ORIGIN_MANUAL = "manual";
constexpr char const* ORIGIN_GENERATED = "generated";

/// Should the server make new travel nodes at this start?
bool HasGenerationRequest()
{
    PlayerbotsDatabasePreparedStatement* stmt =
        PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_SEL_RANDOM_BOTS_VALUE);
    stmt->SetData(0, GENERATION_REQUEST_EVENT);
    return PlayerbotsDatabase.Query(stmt) != nullptr;
}

/// The nodes are made: not again at the next start.
void ClearGenerationRequest()
{
    PlayerbotsDatabasePreparedStatement* stmt =
        PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_DEL_RANDOM_BOTS_BY_EVENT);
    stmt->SetData(0, GENERATION_REQUEST_EVENT);
    PlayerbotsDatabase.DirectExecute(stmt);
}

/// Read the stored request and remove it, so that the request runs once.
bool TakeGenerationRequest()
{
    if (!HasGenerationRequest())
    {
        return false;
    }

    ClearGenerationRequest();
    return true;
}

/// The line in the database for one node.
PlayerbotsDatabasePreparedStatement* GetInsertStatement(TravelNode* node)
{
    std::string name = node->getName();
    std::erase(name, '\'');

    PlayerbotsDatabasePreparedStatement* stmt = PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_INS_TRAVELNODE);
    stmt->SetData(0, node->GetId());
    stmt->SetData(1, name);
    stmt->SetData(2, node->GetMapId());
    stmt->SetData(3, node->getX());
    stmt->SetData(4, node->getY());
    stmt->SetData(5, node->getZ());
    stmt->SetData(6, node->isLinked());
    stmt->SetData(7, std::string(node->IsManual() ? ORIGIN_MANUAL : ORIGIN_GENERATED));
    return stmt;
}

/// The numbers with commas between them.
std::string JoinIds(std::vector<uint32> const& ids)
{
    std::string list;
    for (uint32 id : ids)
    {
        list += (list.empty() ? "" : ",") + std::to_string(id);
    }

    return list;
}

/// cmangos load hotfix. Older exports give each flight and ride a length of 0.1 yards, a flight a time that is 100
/// times too short, and some rides no time. Then a flight looks like the shortest way to everything.
bool RepairRideCost(TravelNodePath& path)
{
    bool const isFlight = path.getPathType() == TravelNodePathType::flightPath;
    if ((!isFlight && path.getPathType() != TravelNodePathType::transport) || path.GetPath().size() < 2)
    {
        return false;
    }

    float const length = GetPathLengthSameMap(path.GetPath());
    if (!std::isfinite(length) || length <= 0.0f || length > MAX_RIDE_LENGTH)
    {
        return false;
    }

    if (isFlight)
    {
        // The gryphons of Acherus are flights without a taxi path: they keep their time.
        if (!sTaxiPathStore.LookupEntry(path.getPathObject()))
        {
            return false;
        }

        path.setDistance(length);
        path.setExtraCost(length / TAXI_FLIGHT_SPEED);
        return true;
    }

    bool const isUnmeasured = path.getDistance() <= 0.2f && path.getExtraCost() <= 0.05f;
    bool const isBroken = !std::isfinite(path.getExtraCost()) || path.getExtraCost() > MAX_RIDE_TIME;
    if (!isUnmeasured && !isBroken)
    {
        return false;
    }

    GameObjectTemplate const* goInfo = sObjectMgr->GetGameObjectTemplate(path.getPathObject());
    if (!goInfo || goInfo->type != GAMEOBJECT_TYPE_MO_TRANSPORT || !goInfo->moTransport.moveSpeed)
    {
        return false;
    }

    path.setDistance(length);
    path.setExtraCost(GetTransportRideTime(length, goInfo->moTransport.moveSpeed, goInfo->moTransport.accelRate));
    return true;
}

/// Many dungeons have no terrain files, only a model and its navmesh.
bool HasNavMeshTile(uint32 mapId, int32 gridX, int32 gridY)
{
    std::error_code error;
    return std::filesystem::exists(
        Acore::StringFormat(MMAP::TILE_FILE_NAME_FORMAT, sWorld->GetDataPath(), mapId, gridX, gridY), error);
}

/// Create the base map and the grid at the position, with its terrain and navmesh tile.
Map* LoadTerrainAt(WorldPosition const& pos)
{
    Map* map = sMapMgr->CreateBaseMap(pos.GetMapId());
    if (map)
    {
        map->EnsureGridCreated(Acore::ComputeGridCoord(pos.GetPositionX(), pos.GetPositionY()));
    }

    return map;
}

/// Moves the points of a finished way off the walls and the cliffs, where there is room.
void KeepOffEdges(std::vector<WorldPosition>& way)
{
    Map* map = LoadTerrainAt(way.front());
    if (dtNavMesh const* navMesh = map ? map->GetMapCollisionData().GetMMapData().GetNavMesh() : nullptr)
    {
        EdgeDistance(navMesh).MoveAway(way);
    }
}

/// Move a position to the walkable ground near it. A walk path ends on the ground, and a node counts as
/// reached only within 2 yards of its height, so a node above or below the ground gets no walk links.
/// Returns false and keeps the position when there is no ground (a flying or swimming creature).
bool SnapToGround(WorldPosition& pos, std::span<GroundSearchBox const> boxes = GROUND_SEARCH_BOXES,
                  bool withWater = false)
{
    if (!LoadTerrainAt(pos))
    {
        return false;
    }

    for (GroundSearchBox const& box : boxes)
    {
        // The search finds a poly that touches the box. Its nearest point can be outside the box.
        WorldPosition ground = pos;
        if (ground.ClosestCorrectPoint(box.range, box.height, withWater) && ground.GetExactDist2d(&pos) <= box.range &&
            std::fabs(ground.GetPositionZ() - pos.GetPositionZ()) <= box.height)
        {
            pos = ground;
            return true;
        }
    }

    return false;
}

/// Move a position in water, or a little above it, to the surface. The walking map has no ground under water.
bool SnapToWater(WorldPosition& pos)
{
    if (!LoadTerrainAt(pos))
    {
        return false;
    }

    WorldPosition surface = pos;
    surface.setAtWaterSurface();
    if (!SnapToGround(surface, GROUND_SEARCH_BOXES, /*withWater*/ true))
    {
        return false;
    }

    pos = surface;
    return true;
}

/// Whether a bot can be here: on the ground, or at the surface of water.
bool IsOnFloor(WorldPosition const& pos)
{
    WorldPosition ground = pos;
    WorldPosition water = pos;
    return (SnapToGround(ground) && ground.GetExactDist(&pos) <= FLOOR_TOLERANCE) ||
           (SnapToWater(water) && water.GetExactDist(&pos) <= FLOOR_TOLERANCE);
}

/// The stored names have no quotes (saveNodeStore).
std::string GetPlainName(std::string name)
{
    std::erase(name, '\'');
    return name;
}

/// The middle of an area has the name of that area (generateZoneMeanNodes). Only while generating: it loads terrain.
bool IsMiddleOfArea(TravelNode* node)
{
    LoadTerrainAt(*node->getPosition());
    return GetPlainName(node->getName()) == GetPlainName(node->getPosition()->getAreaName());
}

/// Does a swimmer get out of the water here?
bool HasWayOut(dtNavMesh const* navMesh, dtQueryFilter const& filter, dtPolyRef start)
{
    std::unordered_set<dtPolyRef> visited = {start};
    std::queue<dtPolyRef> open;
    open.push(start);
    while (!open.empty() && visited.size() < DOCK_WAY_OUT_POLYS)
    {
        dtMeshTile const* tile = nullptr;
        dtPoly const* poly = nullptr;
        dtPolyRef const ref = open.front();
        open.pop();
        if (dtStatusFailed(navMesh->getTileAndPolyByRef(ref, &tile, &poly)))
        {
            continue;
        }

        for (uint32 i = poly->firstLink; i != DT_NULL_LINK; i = tile->links[i].next)
        {
            dtPolyRef const next = tile->links[i].ref;
            dtMeshTile const* nextTile = nullptr;
            dtPoly const* nextPoly = nullptr;
            if (next && !visited.contains(next) &&
                dtStatusSucceed(navMesh->getTileAndPolyByRef(next, &nextTile, &nextPoly)) &&
                filter.passFilter(next, nextTile, nextPoly))
            {
                visited.insert(next);
                open.push(next);
            }
        }
    }

    return visited.size() >= DOCK_WAY_OUT_POLYS;
}

/// The bot walks and swims, but does not climb steep ground (BotPathGenerator).
dtQueryFilter GetWalkFilter()
{
    dtQueryFilter filter;
    filter.setIncludeFlags(NAV_GROUND | NAV_WATER);
    filter.setExcludeFlags(NAV_MAGMA | NAV_SLIME | BOT_NAV_GROUND_STEEP);
    return filter;
}

/// The walking map at a position, with the grids around it: a way out can lead over the next one. Or nullptr.
dtNavMeshQuery const* LoadNavMeshAround(WorldPosition const& pos)
{
    for (float const x : {-DOCK_WAY_OUT_GRID_RANGE, DOCK_WAY_OUT_GRID_RANGE})
    {
        for (float const y : {-DOCK_WAY_OUT_GRID_RANGE, DOCK_WAY_OUT_GRID_RANGE})
        {
            LoadTerrainAt(
                WorldPosition(pos.GetMapId(), pos.GetPositionX() + x, pos.GetPositionY() + y, pos.GetPositionZ()));
        }
    }

    Map* map = LoadTerrainAt(pos);
    return map ? map->GetMapCollisionData().GetMMapData().GetNavMeshQuery() : nullptr;
}

/// Whether a bot can walk away from this place. A room without a door, and the top of a rock, are loose pieces of
/// the walking map.
bool HasWayOut(WorldPosition const& pos)
{
    dtNavMeshQuery const* query = LoadNavMeshAround(pos);
    if (!query)
    {
        return false;
    }

    // Detour stores coordinates as {Y, Z, X}.
    float const point[VERTEX_SIZE] = {pos.GetPositionY(), pos.GetPositionZ(), pos.GetPositionX()};
    float const extents[VERTEX_SIZE] = {FLOOR_TOLERANCE, FLOOR_TOLERANCE, FLOOR_TOLERANCE};
    float closest[VERTEX_SIZE] = {};
    dtPolyRef poly = 0;
    dtQueryFilter const filter = GetWalkFilter();
    return dtStatusSucceed(query->findNearestPoly(point, extents, &filter, &poly, closest)) && poly &&
           HasWayOut(query->getAttachedNavMesh(), filter, poly);
}

/// Move the position of a stop to the nearest point near it from which the bot can walk away. The nearest ground is
/// not always such a point: between the two lifts of Thunder Bluff stands a block that no path leaves, half a yard
/// nearer to the stops than the landings.
bool FindDockWithWayOut(WorldPosition& pos)
{
    dtNavMeshQuery const* query = LoadNavMeshAround(pos);
    if (!query)
    {
        return false;
    }

    dtQueryFilter dockFilter;
    dockFilter.setIncludeFlags(NAV_GROUND);
    dockFilter.setExcludeFlags(BOT_NAV_GROUND_STEEP | NAV_WATER | NAV_MAGMA | NAV_SLIME);

    // Detour stores coordinates as {Y, Z, X}.
    float const center[VERTEX_SIZE] = {pos.GetPositionY(), pos.GetPositionZ(), pos.GetPositionX()};
    float const extents[VERTEX_SIZE] = {DOCK_WAY_OUT_BOX.range, DOCK_WAY_OUT_BOX.height, DOCK_WAY_OUT_BOX.range};
    std::array<dtPolyRef, 1024> polys;
    int polyCount = 0;
    if (dtStatusFailed(query->queryPolygons(center, extents, &dockFilter, polys.data(), &polyCount, int(polys.size()))))
    {
        return false;
    }

    struct DockPoint
    {
        float distance;
        dtPolyRef poly;
        std::array<float, VERTEX_SIZE> point;
    };
    std::vector<DockPoint> points;
    for (int i = 0; i < polyCount; ++i)
    {
        // The search finds a poly that touches the box. Its nearest point can be outside the box.
        DockPoint dock{0.0f, polys[i], {}};
        if (dtStatusFailed(query->closestPointOnPoly(polys[i], center, dock.point.data(), nullptr)) ||
            dtVdist2D(center, dock.point.data()) > DOCK_WAY_OUT_BOX.range ||
            std::fabs(center[1] - dock.point[1]) > DOCK_WAY_OUT_BOX.height)
        {
            continue;
        }

        dock.distance = dtVdist(center, dock.point.data());
        points.push_back(dock);
    }
    std::sort(points.begin(), points.end(),
              [](DockPoint const& a, DockPoint const& b) { return a.distance < b.distance; });

    dtQueryFilter const walkFilter = GetWalkFilter();
    for (DockPoint const& dock : points)
    {
        if (!HasWayOut(query->getAttachedNavMesh(), walkFilter, dock.poly))
        {
            continue;
        }

        pos.setX(dock.point[2]);
        pos.setY(dock.point[0]);
        pos.setZ(dock.point[1]);
        return true;
    }

    return false;
}

/// Whether an area trigger teleports a bot. The transporter in Booty Bay and the waygates, for example, have no
/// teleport in this server, and AreaTriggerAction does nothing there. With a SmartAI script the script runs instead
/// of the teleport (SmartTrigger), at Voltarus only for a player with an aura of a quest. As in cmangos, a bot does
/// not use a trigger that it cannot use at any time.
bool HasTriggerTeleport(uint32 triggerId)
{
    if (!sObjectMgr->GetAreaTriggerTeleport(triggerId))
    {
        return false;
    }

    uint32 const scriptId = sObjectMgr->GetAreaTriggerScriptId(triggerId);
    return !scriptId || sObjectMgr->GetScriptName(scriptId) != "SmartTrigger";
}

/// Is this place inside of the entrance?
bool IsInTrigger(WorldPosition const& pos, AreaTrigger const* at)
{
    // As for a bot at the end of its way (HandleSpecialMovement).
    constexpr float TOLERANCE = 0.5f;
    return WithinAreaTrigger::IsPointInAreaTriggerZone(at, pos.GetMapId(), pos.GetPositionX(), pos.GetPositionY(),
                                                       pos.GetPositionZ(), TOLERANCE);
}

/// The walkable ground inside an area trigger that is nearest to its middle. Ground from which a bot can walk away
/// goes first.
std::optional<WorldPosition> FindGroundInTrigger(AreaTrigger const* at)
{
    constexpr int32 STEPS_TO_SIDE = 4;
    constexpr float STEP_UP = 4.0f;
    bool const isRound = at->radius > 0.0f;
    float const height = isRound ? at->radius : at->height / 2.0f;
    float const step = (isRound ? at->radius : std::hypot(at->length, at->width) / 2.0f) / STEPS_TO_SIDE;

    WorldPosition const start(at->map, at->x, at->y, at->z - AREA_TRIGGER_NODE_Z_OFFSET);
    std::vector<std::pair<float, WorldPosition>> places;
    for (int32 x = -STEPS_TO_SIDE; x <= STEPS_TO_SIDE; ++x)
    {
        for (int32 y = -STEPS_TO_SIDE; y <= STEPS_TO_SIDE; ++y)
        {
            for (float z = -height; z <= height; z += STEP_UP)
            {
                WorldPosition ground(at->map, at->x + x * step, at->y + y * step, at->z + z);
                if (LoadTerrainAt(ground) && ground.ClosestCorrectPoint(step, STEP_UP) && IsInTrigger(ground, at))
                {
                    places.emplace_back(ground.GetExactDist(&start), ground);
                }
            }
        }
    }

    if (places.empty())
    {
        return std::nullopt;
    }

    std::ranges::stable_sort(places, {}, [](auto const& place) { return place.first; });
    auto const itr = std::ranges::find_if(places, [](auto const& place) { return HasWayOut(place.second); });
    return (itr == places.end() ? places.front() : *itr).second;
}

/// Where a bot goes into an area trigger: on the ground, and inside the trigger. Many triggers are much larger than
/// the search boxes: the middle of the raid entrance of Ulduar hangs 75 yards above the ground. Nothing when there
/// is no ground: that one catches who falls down, or belongs to an arena. But a dungeon keeps its way out.
std::optional<WorldPosition> GetAreaTriggerNodePos(AreaTrigger const* at)
{
    WorldPosition ground(at->map, at->x, at->y, at->z - AREA_TRIGGER_NODE_Z_OFFSET, 0.0f);
    bool const isOnGround = SnapToGround(ground);
    bool const isInside = isOnGround && IsInTrigger(ground, at);
    if (isInside && HasWayOut(ground))
    {
        return ground;
    }

    std::optional<WorldPosition> const inside = FindGroundInTrigger(at);
    if (inside && (!isInside || HasWayOut(*inside)))
    {
        return inside;
    }

    MapEntry const* map = sMapStore.LookupEntry(at->map);
    return isOnGround || (map && map->IsDungeon()) ? std::optional<WorldPosition>(ground) : std::nullopt;
}

/// Is a node at this position the node of the place: at the place itself, or on the ground near it?
/// Only while generating: it can load terrain.
bool IsNodeOfPlace(WorldPosition const& node, WorldPosition const& place)
{
    if (node == place)
    {
        return true;
    }

    GroundSearchBox const& largestBox = GROUND_SEARCH_BOXES.back();
    if (node.GetMapId() != place.GetMapId() ||
        node.GetExactDist2d(&place) > largestBox.range + AREA_TRIGGER_NODE_TOLERANCE)
    {
        return false;
    }

    WorldPosition ground = place;
    return SnapToGround(ground) && node.GetExactDist(&ground) <= AREA_TRIGGER_NODE_TOLERANCE;
}

// The creatures to click for the gryphon flights of Ebon Hold (cmangos addManualNodes).
constexpr uint32 EBON_HOLD_GRYPHON_DOWN = 29488;
constexpr uint32 EBON_HOLD_GRYPHON_UP = 29501;

// Minimum levels for a route to Outland and Northrend (cmangos TravelNodePath::getCost).
constexpr uint8 MIN_LEVEL_OUTLAND = 58;
constexpr uint8 MIN_LEVEL_NORTHREND = 68;

// The time in seconds that a bot needs for a lift. It crosses at once (MovementAction::HandleSpecialMovement).
constexpr float LIFT_CROSSING_TIME = 2.0f;

/// A ride straight up or down. The stored time of such a ride is measured from the start of the animation: 15 seconds
/// up and 5 down for one lift of Thunder Bluff, and the other way round for the lift next to it. So a bot went over
/// the platform of the first lift to take the second one.
bool IsLiftRide(TravelNodePath& ride)
{
    if (ride.getPathType() != TravelNodePathType::transport || !ride.getPathObject())
    {
        return false;
    }

    std::vector<WorldPosition> const points = ride.GetPath();
    if (points.size() < 2 || points.front().GetMapId() != points.back().GetMapId())
    {
        return false;
    }

    GameObjectTemplate const* transport = sObjectMgr->GetGameObjectTemplate(ride.getPathObject());
    return transport && transport->type == GAMEOBJECT_TYPE_TRANSPORT &&
           std::fabs(points.front().GetPositionZ() - points.back().GetPositionZ()) >
               points.front().GetExactDist2d(&points.back());
}
}

// TravelNodePath(float distance = 0.1f, float extraCost = 0, TravelNodePathType pathType = TravelNodePathType::walk,
// uint32 pathObject = 0, bool calculated = false, std::vector<uint8> maxLevelCreature = { 0,0,0 }, float swimDistance =
// 0)
std::string const TravelNodePath::print()
{
    std::ostringstream out;
    out << std::fixed << std::setprecision(1);
    out << distance << "f,";
    out << extraCost << "f,";
    out << std::to_string(uint8(pathType)) << ",";
    out << pathObject << ",";
    out << (calculated ? "true" : "false") << ",";
    out << std::to_string(maxLevelCreature[0]) << "," << std::to_string(maxLevelCreature[1]) << ","
        << std::to_string(maxLevelCreature[2]) << ",";
    out << swimDistance << "f";

    return out.str().c_str();
}

// Gets the extra information needed to properly calculate the cost.
void TravelNodePath::calculateCost(bool distanceOnly)
{
    std::unordered_map<FactionTemplateEntry const*, bool> aReact, hReact;

    bool aFriend, hFriend;

    if (calculated)
    {
        return;
    }

    distance = 0.1f;
    maxLevelCreature = {0, 0, 0};
    swimDistance = 0;

    // getCreaturesNear looks at every creature of the world. So look once, for the whole path.
    constexpr float CREATURE_RANGE = 50.0f;  // Agro radius + 5
    std::vector<CreatureData const*> pathCreatures;
    if (!distanceOnly && !path.empty())
    {
        WorldPosition centre = path[path.size() / 2];
        float range = 0.0f;
        for (WorldPosition const& point : path)
        {
            range = std::max(range, centre.GetExactDist(&point));
        }

        pathCreatures = centre.getCreaturesNear(range + CREATURE_RANGE);
    }

    WorldPosition lastPoint = WorldPosition();
    bool wasSwimming = false;
    for (auto& point : path)
    {
        bool const isSwimming = !distanceOnly && point.IsSwimPlace();
        if (!distanceOnly)
        {
            for (CreatureData const* cData : pathCreatures)
            {
                if (point.GetExactDistSq(cData->posX, cData->posY, cData->posZ) >= CREATURE_RANGE * CREATURE_RANGE)
                {
                    continue;
                }

                CreatureTemplate const* cInfo = sObjectMgr->GetCreatureTemplate(cData->id);
                if (cInfo)
                {
                    FactionTemplateEntry const* factionEntry = sFactionTemplateStore.LookupEntry(cInfo->faction);

                    if (aReact.find(factionEntry) == aReact.end())
                    {
                        aReact.insert(std::make_pair(
                            factionEntry, Unit::GetFactionReactionTo(
                                              factionEntry, sFactionTemplateStore.LookupEntry(1)) >= REP_NEUTRAL));
                    }
                    aFriend = aReact.find(factionEntry)->second;

                    if (hReact.find(factionEntry) == hReact.end())
                    {
                        hReact.insert(std::make_pair(
                            factionEntry, Unit::GetFactionReactionTo(
                                              factionEntry, sFactionTemplateStore.LookupEntry(2)) >= REP_NEUTRAL));
                    }
                    hFriend = hReact.find(factionEntry)->second;

                    if (maxLevelCreature[0] < cInfo->maxlevel && !aFriend && !hFriend)
                    {
                        maxLevelCreature[0] = cInfo->maxlevel;
                    }
                    if (maxLevelCreature[1] < cInfo->maxlevel && aFriend && !hFriend)
                    {
                        maxLevelCreature[1] = cInfo->maxlevel;
                    }
                    if (maxLevelCreature[2] < cInfo->maxlevel && !aFriend && hFriend)
                    {
                        maxLevelCreature[2] = cInfo->maxlevel;
                    }
                }
            }
        }

        if (lastPoint && point.GetMapId() == lastPoint.GetMapId())
        {
            if (isSwimming || wasSwimming)
            {
                swimDistance += point.distance(lastPoint);
            }

            distance += point.distance(lastPoint);
        }

        lastPoint = point;
        wasSwimming = isSwimming;
    }

    if (!distanceOnly)
    {
        calculated = true;
    }
}

// The cost to travel this path.
float TravelNodePath::getCost(Player* bot, uint32 cGold)
{
    float modifier = 1.0f;  // Global modifier
    float timeCost = 0.1f;
    float runDistance = distance - swimDistance;
    float speed = 8.0f;      // default run speed
    float swimSpeed = 4.0f;  // default swim speed.

    if (bot)
    {
        // cmangos gate: a bot below these levels does not go to Outland or Northrend. Only a link from
        // another map is closed. The Outland map also holds two start zones, which a bot reaches by
        // transport or static portal, so only the area triggers to that map are closed.
        if (!path.empty() && path.front().GetMapId() != path.back().GetMapId())
        {
            uint32 const toMapId = path.back().GetMapId();

            if (toMapId == MAP_NORTHREND && bot->GetLevel() < MIN_LEVEL_NORTHREND)
            {
                return -1.0f;
            }

            if (toMapId == MAP_OUTLAND && getPathType() == TravelNodePathType::portal &&
                bot->GetLevel() < MIN_LEVEL_OUTLAND)
            {
                return -1.0f;
            }
        }

        // The server refuses the area trigger into an instance when the player does not meet its
        // requirements (Player::Satisfy: level, items, quests, achievements) or, for a raid, is not in a
        // raid group (MapMgr::PlayerCannotEnter). The bot would walk to the entrance again and again.
        if (getPathType() == TravelNodePathType::portal && pathObject)
        {
            AreaTriggerTeleport const* teleport = sObjectMgr->GetAreaTriggerTeleport(pathObject);
            MapEntry const* targetMap = teleport ? sMapStore.LookupEntry(teleport->target_mapId) : nullptr;
            if (targetMap && targetMap->Instanceable())
            {
                Group const* group = bot->GetGroup();
                if (targetMap->IsRaid() && (!group || !group->isRaidGroup()) &&
                    !sWorld->getBoolConfig(CONFIG_INSTANCE_IGNORE_RAID))
                {
                    return -1.0f;
                }

                DungeonProgressionRequirements const* access =
                    sObjectMgr->GetAccessRequirement(teleport->target_mapId, bot->GetDifficulty(targetMap->IsRaid()));
                if (!bot->Satisfy(access, teleport->target_mapId, false))
                {
                    return -1.0f;
                }
            }
        }

        // A static portal of the other faction does not work for the bot.
        if (getPathType() == TravelNodePathType::staticPortal && pathObject)
        {
            // A ghost cannot use it either (Player::CanUseGameObjectNow).
            if (!bot->IsAlive())
            {
                return -1.0f;
            }

            GameObjectTemplate const* portal = sObjectMgr->GetGameObjectTemplate(pathObject);
            if (!portal)
            {
                return -1.0f;
            }

            // Neither does a portal with a condition that the bot does not meet (Spell::CheckCast): the portals to the
            // Blasted Lands are for level 58 and higher. The bot would click such a portal again and again.
            if (uint32 const spellId = TravelNodeMap::GetPortalSpell(portal))
            {
                ConditionList const conditions =
                    sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_SPELL, spellId);
                ConditionSourceInfo info(bot, bot);
                if (!conditions.empty() && !sConditionMgr->IsObjectMeetToConditions(info, conditions))
                {
                    return -1.0f;
                }
            }

            GameObjectTemplateAddon const* addon = sObjectMgr->GetGameObjectTemplateAddon(pathObject);
            FactionTemplateEntry const* portalFaction =
                addon ? sFactionTemplateStore.LookupEntry(addon->faction) : nullptr;

            if (portalFaction &&
                Unit::GetFactionReactionTo(portalFaction, bot->GetFactionTemplateEntry()) < REP_NEUTRAL)
            {
                return -1.0f;
            }
        }

        if (getPathType() == TravelNodePathType::flightPath && pathObject)
        {
            if (!bot->IsAlive())
            {
                return -1.0f;
            }

            TaxiPathEntry const* taxiPath = sTaxiPathStore.LookupEntry(pathObject);

            if (taxiPath)
            {
                if (!bot->isTaxiCheater() && taxiPath->price > cGold)
                {
                    return -1.0f;
                }

                if (!bot->isTaxiCheater() && !bot->m_taxi.IsTaximaskNodeKnown(taxiPath->to))
                {
                    return -1.0f;
                }

                TaxiNodesEntry const* startTaxiNode = sTaxiNodesStore.LookupEntry(taxiPath->from);
                TaxiNodesEntry const* endTaxiNode = sTaxiNodesStore.LookupEntry(taxiPath->to);
                if (!startTaxiNode || !endTaxiNode ||
                    !startTaxiNode->MountCreatureID[bot->GetTeamId() == TEAM_ALLIANCE ? 1 : 0] ||
                    !endTaxiNode->MountCreatureID[bot->GetTeamId() == TEAM_ALLIANCE ? 1 : 0])
                {
                    return -1.0f;
                }

                if (!sTravelMgr.IsFlightMasterThere(bot, taxiPath->from) ||
                    !sTravelMgr.IsFlightMasterThere(bot, taxiPath->to))
                {
                    return -1.0f;
                }
            }
            else
            {
                // cmangos: a flight path without a taxi path is a creature that the bot clicks to fly (the
                // gryphons between Acherus and the Scarlet Enclave). The object of the link is its entry.
                // Usable when a click spell meets its conditions for the bot (as Unit::HandleSpellClick),
                // for example a quest for the way down from Acherus.
                SpellClickInfoMapBounds const clickInfo = sObjectMgr->GetSpellClickInfoMapBounds(pathObject);
                bool usable = false;
                for (auto itr = clickInfo.first; itr != clickInfo.second && !usable; ++itr)
                {
                    ConditionList conditions =
                        sConditionMgr->GetConditionsForSpellClickEvent(pathObject, itr->second.spellId);
                    ConditionSourceInfo info(bot);
                    usable = sConditionMgr->IsObjectMeetToConditions(info, conditions);
                }

                if (!usable)
                {
                    return -1.0f;
                }
            }
        }

        speed = bot->GetSpeed(MOVE_RUN);
        swimSpeed = bot->GetSpeed(MOVE_SWIM);

        if (bot->HasSpell(1066))
        {
            swimSpeed *= 1.5;
        }

        uint32 level = bot->GetLevel();
        bool isAlliance = Unit::GetFactionReactionTo(bot->GetFactionTemplateEntry(),
                                                     sFactionTemplateStore.LookupEntry(1)) > REP_NEUTRAL;

        int factionAnnoyance = 0;
        if (maxLevelCreature.size() > 0)
        {
            int mobAnnoyance = (maxLevelCreature[0] - level) - 10;  // Mobs 10 levels below do not bother us.

            if (isAlliance)
            {
                factionAnnoyance = (maxLevelCreature[2] - level) - 10;  // Opposite faction below 30 do not bother us.
            }
            else if (!isAlliance)
            {
                factionAnnoyance = (maxLevelCreature[1] - level) - 10;
            }

            if (mobAnnoyance > 0)
            {
                modifier += 0.1 * mobAnnoyance;  // For each level the whole path takes 10% longer.
            }
            if (factionAnnoyance > 0)
            {
                modifier += 0.3 * factionAnnoyance;  // For each level the whole path takes 10% longer.
            }
        }
    }
    else if (getPathType() == TravelNodePathType::flightPath)
    {
        return -1.0f;
    }

    if (IsLiftRide(*this))
    {
        timeCost = LIFT_CROSSING_TIME * modifier;
    }
    else if (getPathType() != TravelNodePathType::walk)
    {
        timeCost = extraCost * modifier;
    }
    else
    {
        timeCost = (runDistance / speed + swimDistance / swimSpeed) * modifier;
    }

    return timeCost;
}

uint32 TravelNodePath::getPrice()
{
    if (getPathType() != TravelNodePathType::flightPath)
    {
        return 0;
    }

    if (!pathObject)
    {
        return 0;
    }

    TaxiPathEntry const* taxiPath = sTaxiPathStore.LookupEntry(pathObject);

    if (!taxiPath)
    {
        return 0;
    }

    return taxiPath->price;
}

// Creates or appends the path from one node to another. Returns if the path.
TravelNodePath* TravelNode::BuildPath(TravelNode* endNode, Unit* bot, bool postProcess)
{
    if (GetMapId() != endNode->GetMapId())
    {
        return nullptr;
    }

    TravelNodePath* returnNodePath =
        hasPathTo(endNode) ? getPathTo(endNode) : setPathTo(endNode, TravelNodePath(), false);
    if (returnNodePath->getComplete())
    {
        return returnNodePath;
    }

    std::vector<WorldPosition> path = returnNodePath->GetPath();

    if (path.empty())
    {
        path = {*getPosition()};  // Start the path from the current Node.
    }

    WorldPosition* endPos = endNode->getPosition();  // Build the path to the end Node.

    path = TravelNodeMap::instance().FindWalk(this, endNode, path, bot);

    bool canPath = endPos->isPathTo(path);  // Check if we reached our destination.

    // Walk → portal/transport cheat: forward stalled but we got within
    // 20y of the dest. Add a midpoint waypoint (if the gap is >1y) plus
    // the endpoint and accept. Must run before the IsPathCheating 2-point
    // reject so the appended points lift size above 2.
    if (!canPath && !isTransport() && !isPortal() && (endNode->isPortal() || endNode->isTransport()))
    {
        if (endPos->isPathTo(path, 20.0f))
        {
            if (path.back().distance(endPos) > 1.0f)
            {
                float mx = (endPos->GetPositionX() + path.back().GetPositionX()) * 0.5f;
                float my = (endPos->GetPositionY() + path.back().GetPositionY()) * 0.5f;
                float mz = (endPos->GetPositionZ() + path.back().GetPositionZ()) * 0.5f;
                path.emplace_back(endPos->GetMapId(), mx, my, mz);
            }
            path.push_back(*endPos);
            canPath = true;
        }
    }

    // Reject too-short or too-steep results — geometry shortcut that
    // mmap returns but a player can't actually walk.
    if (canPath && TravelPath::IsPathCheating(path, getPosition()->distance(endNode->getPosition())))
    {
        canPath = false;
    }

    // Persist the partial forward attempt before we try the reverse —
    // the recursive endNode->BuildPath below may itself check our state.
    returnNodePath->setPath(path);
    returnNodePath->setComplete(canPath);

    // The reverse path too. This ends: BuildPath returns at once when a path is complete.
    TravelNodePath* backNodePath = nullptr;
    if (!endNode->hasPathTo(this))
    {
        backNodePath = endNode->BuildPath(this, bot, postProcess);
    }
    else
    {
        backNodePath = endNode->getPathTo(this);
    }

    // Forward attempt failed — try to salvage with the reverse:
    //   * if the reverse is complete, flip it and use it
    //   * if the reverse is also partial but the two partials end near
    //     each other (<5y), stitch them into one path
    // Only a walk can be flipped. A portal, ride or flight counts as complete too, but it goes one way:
    // flipped it would be a walk link straight through the world.
    if (!canPath && backNodePath && backNodePath->getPathType() == TravelNodePathType::walk)
    {
        std::vector<WorldPosition> backPath = backNodePath->GetPath();
        if (!backPath.empty())
        {
            if (backNodePath->getComplete())
            {
                std::reverse(backPath.begin(), backPath.end());
                path = backPath;
                canPath = true;
            }
            else if (!path.empty() && path.back().distance(&backPath.back()) < 5.0f)
            {
                std::reverse(backPath.begin(), backPath.end());
                path.insert(path.end(), backPath.begin(), backPath.end());
                canPath = true;
            }
        }
    }

    if (isTransport() && path.size() > 1)
    {
        // So that no bot jumps from a transport into the water.
        WorldPosition secondPos = path[1];
        if (secondPos.getMap() && secondPos.isInWater())
        {
            canPath = false;
        }
    }

    returnNodePath->setComplete(canPath);
    if (canPath && !TravelNodeMap::instance().HasShapedWalk(this, endNode))
    {
        KeepOffEdges(path);
    }

    if (canPath && !hasLinkTo(endNode))
    {
        setLinkTo(endNode, true);
    }

    returnNodePath->setPath(path);

    if (!returnNodePath->getCalculated())
    {
        returnNodePath->calculateCost(!postProcess);
    }

    if (canPath && endNode->hasPathTo(this) && !endNode->hasLinkTo(this))
    {
        TravelNodePath* backNodePath = endNode->getPathTo(this);

        std::vector<WorldPosition> reversePath = path;
        reverse(reversePath.begin(), reversePath.end());
        backNodePath->setPath(reversePath);
        endNode->setLinkTo(this, true);

        if (!backNodePath->getCalculated())
        {
            backNodePath->calculateCost(!postProcess);
        }
    }

    return returnNodePath;
}

// Generic routine to remove references to nodes.
void TravelNode::removeLinkTo(TravelNode* node, bool removePaths)
{
    if (node)  // Unlink this specific node
    {
        if (removePaths)
        {
            paths.erase(node);
        }

        links.erase(node);
        routes.erase(node);
    }
    else
    {
        // Remove all references to this node.
        for (auto& node : TravelNodeMap::instance().getNodes())
        {
            if (node->hasPathTo(this))
            {
                node->removeLinkTo(this, removePaths);
            }
        }
        links.clear();
        paths.clear();
        routes.clear();
    }
}

std::vector<TravelNode*> TravelNode::getNodeMap(bool importantOnly, std::vector<TravelNode*> ignoreNodes, bool mapOnly)
{
    std::vector<TravelNode*> openList;
    std::vector<TravelNode*> closeList;

    openList.push_back(this);

    uint32 i = 0;

    while (i < openList.size())
    {
        TravelNode* currentNode = openList[i];

        i++;

        if (!importantOnly || currentNode->isImportant())
        {
            closeList.push_back(currentNode);
        }

        for (auto& nextPath : *currentNode->getLinks())
        {
            TravelNode* nextNode = nextPath.first;

            if (mapOnly && nextNode->GetMapId() != GetMapId())
            {
                continue;
            }

            if (std::find(openList.begin(), openList.end(), nextNode) == openList.end())
            {
                if (ignoreNodes.empty() ||
                    std::find(ignoreNodes.begin(), ignoreNodes.end(), nextNode) == ignoreNodes.end())
                {
                    openList.push_back(nextNode);
                }
            }
        }
    }

    return closeList;
}

bool TravelNode::IsEntranceOf(uint32 areaTriggerId)
{
    return std::ranges::any_of(*getLinks(),
                               [areaTriggerId](auto const& link)
                               {
                                   return link.second->getPathType() == TravelNodePathType::portal &&
                                          link.second->getPathObject() == areaTriggerId;
                               });
}

uint32 TravelNode::getAreaTriggerId()
{
    for (auto const& link : *getLinks())
    {
        if (link.second->getPathType() != TravelNodePathType::portal)
        {
            continue;
        }

        AreaTrigger const* at = sObjectMgr->GetAreaTrigger(link.second->getPathObject());
        if (!at)
        {
            continue;
        }

        WorldPosition const inPos(at->map, at->x, at->y, at->z - AREA_TRIGGER_NODE_Z_OFFSET, 0.0f);

        if (IsInTrigger(*getPosition(), at) || IsNodeOfPlace(*getPosition(), inPos))
        {
            return link.second->getPathObject();
        }
    }

    return 0;
}

bool TravelNode::isAreaTriggerTarget(uint32 areaTriggerId)
{
    for (auto const& [triggerId, teleport] : sObjectMgr->GetAllAreaTriggerTeleports())
    {
        if (areaTriggerId && areaTriggerId != triggerId)
        {
            continue;
        }

        if (!sObjectMgr->GetAreaTrigger(triggerId))
        {
            continue;
        }

        WorldPosition const outPos(teleport.target_mapId, teleport.target_X, teleport.target_Y, teleport.target_Z,
                                   teleport.target_Orientation);

        if (IsNodeOfPlace(*getPosition(), outPos))
        {
            return true;
        }
    }

    return false;
}

// cmangos TravelNode::isUselessLink.
bool TravelNode::isUselessLink(TravelNode* farNode)
{
    if (getPathTo(farNode)->getPathType() != TravelNodePathType::walk)
    {
        return false;
    }

    float farLength;
    TravelNodePath* farPath = nullptr;
    if (hasLinkTo(farNode))
    {
        farPath = getPathTo(farNode);
        farLength = farPath->getDistance();

        // An area trigger entrance with a link to a nearby exit keeps no other walk links on that map.
        if (getAreaTriggerId())
        {
            bool const farIsTarget = farNode->isAreaTriggerTarget();

            for (auto& link : *getLinks())
            {
                TravelNode* nearNode = link.first;

                if (farNode == nearNode || farNode->GetMapId() != nearNode->GetMapId())
                {
                    continue;
                }

                if (!farIsTarget && nearNode->isAreaTriggerTarget() &&
                    link.second->getDistance() < AREA_TRIGGER_EXIT_LINK_RANGE)
                {
                    return true;
                }
            }
        }
    }
    else
    {
        farLength = getDistance(farNode);
    }

    for (auto& link : *getLinks())
    {
        TravelNode* nearNode = link.first;
        WorldPosition nearPos = *nearNode->getPosition();
        float nearLength = link.second->getDistance();

        if (farNode == nearNode)
        {
            continue;
        }

        if (farNode->hasLinkTo(this) && !nearNode->hasLinkTo(this))
        {
            continue;
        }

        // This node can be removed later, so it is not a faster route.
        if (nearNode->getAreaTriggerId())
        {
            continue;
        }

        if (nearNode->hasLinkTo(farNode))
        {
            // Is it quicker to go past second node to reach first node instead of going directly?
            if (nearLength + nearNode->linkDistanceTo(farNode) < farLength * 1.1)
            {
                return true;
            }

            // Does the path go past the nearby node?
            if (farPath && !farPath->GetPath().empty() &&
                nearPos.closestSq(farPath->GetPath()).distance(nearPos) < INTERACTION_DISTANCE)
            {
                return true;
            }
        }
        else
        {
            if (!nearNode->hasRouteTo(farNode, true))
            {
                continue;
            }

            TravelNodeRoute route = TravelNodeMap::instance().GetNodeRoute(nearNode, farNode, nullptr);

            if (route.isEmpty())
            {
                continue;
            }

            if (route.hasNode(this))
            {
                continue;
            }

            // Is it quicker to go past second (and multiple) nodes to reach the first node instead of going directly?
            if (nearLength + route.getTotalDistance() < farLength * 1.1)
            {
                return true;
            }
        }
    }

    return false;
}

bool TravelNode::cropUselessLinks()
{
    bool hasRemoved = false;

    // As cmangos: a useless link is removed in both directions. But a portal, ride or flight in the other direction
    // stays: a generation does not make each of them again.
    auto const removeBothWays = [](TravelNode* from, TravelNode* to)
    {
        from->removeLinkTo(to);
        if (to->hasLinkTo(from) && to->getPathTo(from)->getPathType() == TravelNodePathType::walk)
        {
            to->removeLinkTo(from);
        }
    };

    for (auto& firstLink : *getPaths())
    {
        TravelNode* farNode = firstLink.first;
        if (this->hasLinkTo(farNode) && this->isUselessLink(farNode))
        {
            removeBothWays(this, farNode);
            hasRemoved = true;

            if (sPlayerbotAIConfig.HasLog("crop.csv"))
            {
                std::ostringstream out;
                out << getName() << ",";
                out << farNode->getName() << ",";
                WorldPosition().printWKT({*getPosition(), *farNode->getPosition()}, out, 1);
                out << std::fixed;

                sPlayerbotAIConfig.Log("crop.csv", "%s", out.str().c_str());
            }
        }

        if (farNode->hasLinkTo(this) && farNode->isUselessLink(this))
        {
            removeBothWays(farNode, this);
            hasRemoved = true;

            if (sPlayerbotAIConfig.HasLog("crop.csv"))
            {
                std::ostringstream out;
                out << getName() << ",";
                out << farNode->getName() << ",";
                WorldPosition().printWKT({*getPosition(), *farNode->getPosition()}, out, 1);
                out << std::fixed;

                sPlayerbotAIConfig.Log("crop.csv", "%s", out.str().c_str());
            }
        }
    }

    return hasRemoved;
}

void TravelNode::print([[maybe_unused]] bool printFailed)
{
    // WorldPosition* startPosition = getPosition(); //not used, line marked for removal.

    uint32 mapSize = getNodeMap(true).size();

    std::ostringstream out;
    std::string name = getName();
    name.erase(std::remove(name.begin(), name.end(), '\"'), name.end());
    out << name.c_str() << ",";
    out << std::fixed << std::setprecision(2);
    point.printWKT(out);
    out << getZ() << ",";
    out << getO() << ",";
    out << (isImportant() ? 1 : 0) << ",";
    out << mapSize;

    sPlayerbotAIConfig.Log("travelNodes.csv", "%s", out.str().c_str());

    std::vector<WorldPosition> ppath;

    for (auto& endNode : TravelNodeMap::instance().getNodes())
    {
        if (endNode == this)
        {
            continue;
        }

        if (!hasPathTo(endNode))
        {
            continue;
        }

        TravelNodePath* path = getPathTo(endNode);

        if (!hasLinkTo(endNode) && urand(0, 20) && !printFailed)
        {
            continue;
        }

        ppath = path->GetPath();

        if (ppath.size() < 2 && hasLinkTo(endNode))
        {
            ppath.push_back(point);
            ppath.push_back(*endNode->getPosition());
        }

        if (ppath.size() > 1)
        {
            std::ostringstream out;

            uint32 pathType = static_cast<uint32>(path->getPathType());
            if (!hasLinkTo(endNode))
            {
                pathType = 0;
            }
            else if (!path->getComplete())
            {
                pathType = 0;
            }

            out << pathType << ",";
            out << std::fixed << std::setprecision(2);
            point.printWKT(ppath, out, 1);
            out << path->getPathObject() << ",";
            out << path->getDistance() << ",";
            out << path->getCost() << ",";
            out << (path->getComplete() ? 0 : 1) << ",";
            out << std::to_string(path->getMaxLevelCreature()[0]) << ",";
            out << std::to_string(path->getMaxLevelCreature()[1]) << ",";
            out << std::to_string(path->getMaxLevelCreature()[2]);

            sPlayerbotAIConfig.Log("travelPaths.csv", "%s", out.str().c_str());
        }
    }
}

// Attempts to move ahead of the path.
bool TravelPath::IsPathCheating(std::vector<WorldPosition> const& path, float endpointDistance)
{
    if (path.empty())
    {
        return false;
    }

    // Guard 1: a long path of two points is a line through whatever is between A and B: the navmesh gave up. But a
    // short straight way has two points too. The path generator makes a point every 4 yards and removes the one in
    // the middle of a line (RemoveStraightLinePoints). cmangos draws the line at 5 yards and loses those links.
    if (path.size() == 2 && endpointDistance > 2.0f * SMOOTH_PATH_STEP_SIZE)
    {
        return true;
    }

    // Guard 2: steep slope at start or end suggests the pathfinder
    // hopped through a near-vertical step. >10y drop with >2:1 slope
    // is too steep to walk.
    if (path.size() > 2)
    {
        WorldPosition const& a = path.front();
        WorldPosition const& b = path[1];
        float vDist = std::fabs(a.GetPositionZ() - b.GetPositionZ());
        float hDist = a.GetExactDist2d(b.GetPositionX(), b.GetPositionY());
        if (vDist > 10.0f && (hDist == 0.0f || vDist / hDist > 2.0f))
        {
            return true;
        }

        WorldPosition const& c = path.back();
        WorldPosition const& d = path[path.size() - 2];
        float vDist2 = std::fabs(c.GetPositionZ() - d.GetPositionZ());
        float hDist2 = c.GetExactDist2d(d.GetPositionX(), d.GetPositionY());
        if (vDist2 > 10.0f && (hDist2 == 0.0f || vDist2 / hDist2 > 2.0f))
        {
            return true;
        }
    }

    return false;
}

namespace
{
/// From cmangos: up to where a bot may skip a part of its path. The points behind a ship or lift do not count before
/// the bot is nearer to the other dock than to this one, or it leaves out the ride.
size_t GetRideLimit(std::vector<PathNodePoint> const& path, WorldPosition const& startPos)
{
    auto const isRide = [](PathNodePoint const& point) { return point.type == PathNodeType::NODE_TRANSPORT; };
    auto const board = std::find_if(path.begin(), path.end(),
                                    [&](PathNodePoint const& point) { return isRide(point) && point.entry; });
    if (board == path.end() || board->point.GetMapId() != startPos.GetMapId())
    {
        return path.size();
    }

    WorldPosition const& dock = board->point;
    WorldPosition const& otherDock = std::prev(std::find_if_not(board, path.end(), isRide))->point;
    if (otherDock.GetMapId() == startPos.GetMapId() && otherDock.GetExactDist(&startPos) < dock.GetExactDist(&startPos))
    {
        return path.size();
    }

    return std::distance(path.begin(), board) + 1;
}
}  // namespace

bool TravelPath::makeShortCut(WorldPosition startPos, float maxDist, Unit* bot)
{
    if (fullPath.empty())
    {
        return false;
    }

    float maxDistSq = maxDist * maxDist;
    float minDist = -1;
    float nearestDist = -1;  // To the whole path, the way to the first node included.
    float totalDist = fullPath.begin()->point.sqDistance(startPos);
    std::vector<PathNodePoint> newPath;
    WorldPosition firstNode;

    size_t const rideLimit = GetRideLimit(fullPath, startPos);
    size_t index = 0;
    for (auto& p : fullPath)  // cycle over the full path
    {
        if (index++ >= rideLimit)
        {
            newPath.push_back(p);
            continue;
        }

        // Walkability filter: portals/transports/taxis aren't valid
        // anchor points — picking one as the new start of the trimmed
        // path would leave the bot anchored on a hop.
        if (p.point.GetMapId() == startPos.GetMapId() && p.isWalkable())
        {
            float curDist = p.point.sqDistance(startPos);

            if (nearestDist < 0.0f || curDist < nearestDist)
            {
                nearestDist = curDist;
            }

            if (&p != &fullPath.front())
            {
                totalDist += p.point.sqDistance(std::prev(&p)->point);
            }

            if (curDist < sPlayerbotAIConfig.TooCloseDistance * sPlayerbotAIConfig.TooCloseDistance &&
                std::fabs(p.point.GetPositionZ() - startPos.GetPositionZ()) <=
                    PATH_LEVEL_HEIGHT)  // We are on the path. This is a good starting point
            {
                minDist = curDist;
                totalDist = curDist;
                newPath.clear();
            }

            if (p.type !=
                PathNodeType::NODE_PREPATH)  // Only look at the part after the first node and in the same map.
            {
                if (!firstNode)
                {
                    firstNode = p.point;
                }

                if (minDist == -1 || curDist < minDist ||
                    (curDist < maxDistSq && curDist < totalDist / 2))  // Start building from the last closest point or
                                                                       // a point that is close but far on the path.
                {
                    minDist = curDist;
                    totalDist = curDist;
                    newPath.clear();
                }
            }
        }

        newPath.push_back(p);
    }

    if (newPath.empty() || minDist > maxDistSq || newPath.front().point.GetMapId() != startPos.GetMapId())
    {
        // As in cmangos, a bot that is still near the path follows all of it. JourneyTo counts a cleared path as a
        // move, so a new path that is cleared each time keeps the bot in place. A path from before a teleport or a
        // death is too far away: the next call finds a new one.
        if (nearestDist < 0.0f || nearestDist > maxDistSq)
        {
            clear();
        }

        return false;
    }

    WorldPosition beginPos = newPath.begin()->point;

    // The old path seems to be the best — either the closest walkable
    // point IS the original front, or it's within tooCloseDistance.
    if (newPath.front() == fullPath.front() || beginPos.distance(firstNode) < sPlayerbotAIConfig.TooCloseDistance)
    {
        return false;
    }

    // We are (nearly) on the new path, on the same level. Just follow the rest.
    if (beginPos.distance(startPos) < sPlayerbotAIConfig.TooCloseDistance &&
        std::fabs(beginPos.GetPositionZ() - startPos.GetPositionZ()) <= PATH_LEVEL_HEIGHT)
    {
        fullPath = newPath;
        return true;
    }

    // Pass the bot into getPathTo so PathGenerator picks up its
    // collision/swim/fly state. nullptr defaults to a generic mover
    // which can produce paths the bot can't actually walk.
    std::vector<WorldPosition> toPath = startPos.getPathTo(beginPos, bot);

    // We can not reach the new begin position. Follow the complete path.
    if (!beginPos.isPathTo(toPath))
    {
        return false;
    }

    // Move to the new path and continue.
    fullPath.clear();
    addPath(toPath);
    addPath(newPath);

    return true;
}

size_t TravelPath::FindNearest(WorldPosition const& place, float maxDistance) const
{
    size_t index = fullPath.size();
    float nearest = maxDistance;
    bool isOnLevel = false;
    for (size_t i = 0; i < fullPath.size(); ++i)
    {
        WorldPosition const& point = fullPath[i].point;
        if (!fullPath[i].isWalkable() || point.GetMapId() != place.GetMapId())
        {
            continue;
        }

        float const distance = point.GetExactDist(&place);
        if (distance >= maxDistance)
        {
            continue;
        }

        bool const isPointOnLevel = std::fabs(point.GetPositionZ() - place.GetPositionZ()) <= PATH_LEVEL_HEIGHT;
        if (isPointOnLevel == isOnLevel ? distance < nearest : isPointOnLevel)
        {
            index = i;
            nearest = distance;
            isOnLevel = isPointOnLevel;
        }
    }

    return index;
}

float TravelPath::GetLengthLeft(WorldPosition const& place) const
{
    float length = 0.0f;
    for (size_t i = FindNearest(place, FLT_MAX) + 1; i < fullPath.size(); ++i)
    {
        length += fullPath[i - 1].point.GetExactDist(&fullPath[i].point);
    }

    return length;
}

bool TravelPath::Rejoin(WorldPosition const& startPos, Unit* bot)
{
    constexpr float MAX_DISTANCE = 30.0f;
    // To the nearest point a bot often has to walk back.
    constexpr float DISTANCE_AHEAD = 20.0f;
    // The way there may not lead around something large.
    constexpr float MAX_DETOUR = 1.5f;

    size_t index = FindNearest(startPos, MAX_DISTANCE);
    if (index == fullPath.size())
    {
        return false;
    }

    for (float ahead = 0.0f; ahead < DISTANCE_AHEAD && index + 1 < fullPath.size(); ++index)
    {
        PathNodePoint const& next = fullPath[index + 1];
        float const step = fullPath[index].point.GetExactDist(&next.point);
        if (!next.isWalkable() || next.point.GetMapId() != startPos.GetMapId() || step * step > MAX_HOP_SQ)
        {
            break;
        }

        ahead += step;
    }

    WorldPosition point = fullPath[index].point;
    // A stored point can lie a little beside the navmesh.
    std::vector<WorldPosition> const way = point.getPathFromPath({startPos}, bot, 1);
    if (!point.isPathTo(way, 1.0f) ||
        point.getPathLength(way) > MAX_DETOUR * startPos.GetExactDist(&point) + sPlayerbotAIConfig.TooCloseDistance)
    {
        return false;
    }

    // makeShortCut looks at the points on the way to the first node only when the bot is close to them.
    PathNodeType const type =
        fullPath[index].type == PathNodeType::NODE_PREPATH ? PathNodeType::NODE_PREPATH : PathNodeType::NODE_PATH;
    std::vector<PathNodePoint> const rest(fullPath.begin() + index + 1, fullPath.end());
    fullPath.clear();
    addPath(way, type);
    addPath(rest);
    return true;
}

std::ostringstream const TravelPath::print()
{
    std::ostringstream out;

    out << sPlayerbotAIConfig.GetTimestampStr();
    out << "+00,"
        << "1,";
    out << std::fixed;

    WorldPosition().printWKT(getPointPath(), out, 1);

    return out;
}

// Ported from cmangos TravelNode.cpp:804. Erase everything before (or up to
// and including) the given point. Returns false if the point isn't on the path.
bool TravelPath::cutTo(PathNodePoint point, bool including)
{
    auto it = std::find(fullPath.begin(), fullPath.end(), point);

    if (it != fullPath.end())
    {
        auto cutIt = including ? std::next(it) : it;

        if (cutIt != fullPath.begin())
        {
            if (std::prev(cutIt)->type == PathNodeType::NODE_FLIGHTPATH)
            {
                ASSERT(cutIt->type != PathNodeType::NODE_FLIGHTPATH || cutIt->entry != std::prev(cutIt)->entry);
            }
        }

        fullPath.erase(fullPath.begin(), cutIt);
        return true;
    }

    return false;
}

// Ported from cmangos TravelNode.cpp:905. Decide whether the walker should keep
// advancing past point p towards the next point.
bool TravelPath::shouldMoveToNextPoint(WorldPosition startPos, std::vector<PathNodePoint>::iterator beg,
                                       std::vector<PathNodePoint>::iterator ed, std::vector<PathNodePoint>::iterator p,
                                       float& moveDist, float maxDist)
{
    if (p == ed)  // We are the end. Stop now.
    {
        return false;
    }

    auto nextP = std::next(p);

    // Fix assertion fail due to nextP being invalidated.
    if (nextP == ed)  // We are the end. Stop now.
    {
        return false;
    }

    // We are moving to a area trigger node and want to move to the next teleport node.
    if (p->type == PathNodeType::NODE_AREA_TRIGGER && nextP->type == PathNodeType::NODE_AREA_TRIGGER &&
        p->entry == nextP->entry)
    {
        return false;  // Move to teleport and activate area trigger.
    }

    // We are moving to a static portal node and want to move to the next teleport node.
    if (p->type == PathNodeType::NODE_STATIC_PORTAL && nextP->type == PathNodeType::NODE_STATIC_PORTAL &&
        p->entry == nextP->entry)
    {
        return false;  // Move to teleport and activate the portal.
    }

    // We are almost at a transport node. Move to the node before this. The links between a dock and a stop have no
    // entry (cmangos has no docks). The way from one platform to the other (Deeprun Tram) can be only such links.
    if (nextP->type == PathNodeType::NODE_TRANSPORT && (nextP->entry || p->type != PathNodeType::NODE_TRANSPORT))
    {
        return false;
    }

    // We are moving to a transport node.
    if (p->type == PathNodeType::NODE_TRANSPORT && p->entry)
    {
        if (nextP->type != PathNodeType::NODE_TRANSPORT && p != beg &&
            std::prev(p)->type != PathNodeType::NODE_TRANSPORT)  // We are not using the transport. Skip it.
        {
            return true;
        }

        return false;  // Teleport to exit of transport.
    }

    // We are using a hearthstone or a teleport spell.
    if (p->type == PathNodeType::NODE_TELEPORT && nextP->type == PathNodeType::NODE_TELEPORT &&
        p->entry == nextP->entry)
    {
        return false;
    }

    // We are moving to a flightpath and want to fly.
    if (p->type == PathNodeType::NODE_FLIGHTPATH && nextP->type == PathNodeType::NODE_FLIGHTPATH)
    {
        return false;
    }

    float nextMove = p->point.distance(nextP->point);

    if (p->point.GetMapId() != startPos.GetMapId() ||
        ((moveDist + nextMove > maxDist || startPos.distance(nextP->point) > maxDist) && moveDist > 0))
    {
        return false;
    }

    moveDist += nextMove;

    return true;
}

// Ported from cmangos TravelNode.cpp:968. Next position to move to.
std::vector<PathNodePoint>::iterator TravelPath::getNextPoint(WorldPosition startPos, float maxDist, bool onTransport)
{
    float minDist = FLT_MAX;
    auto startP = fullPath.begin();

    if (!onTransport)
    {
        // Get the closest point on the path to start from. A point on the level of the bot first: the
        // closest point in 3D can be on the floor above or below, past a ramp or a junction.
        auto const limitP = fullPath.begin() + GetRideLimit(fullPath, startPos);
        for (bool const sameLevel : {true, false})
        {
            for (auto p = fullPath.begin(); p != limitP; p++)
            {
                if (p->point.GetMapId() != startPos.GetMapId() || !p->isWalkable())
                {
                    continue;
                }

                if (sameLevel && std::fabs(p->point.GetPositionZ() - startPos.GetPositionZ()) > PATH_LEVEL_HEIGHT)
                {
                    continue;
                }

                float curDist = p->point.distance(startPos);
                if (curDist <= minDist)
                {
                    minDist = curDist;
                    startP = p;
                }
            }

            if (minDist != FLT_MAX)
            {
                break;
            }
        }
    }

    if (startP == fullPath.end())
    {
        return startP;
    }

    float moveDist = startP->point.distance(startPos);

    // Move as far as we are allowed.
    for (auto p = startP; p != fullPath.end(); p++)
    {
        if (shouldMoveToNextPoint(startPos, fullPath.begin(), fullPath.end(), p, moveDist, maxDist))
        {
            continue;
        }

        startP = p;

        break;
    }

    if (startP == fullPath.end() || !startP->isWalkable())
    {
        return startP;
    }

    auto nextP = std::next(startP);

    if (nextP == fullPath.end())
    {
        return startP;
    }

    // If startPos is between startP and nextP we want to move to nextP instead.
    float project = startPos.projectOnSegment(startP->point, nextP->point);
    if (project > 0.0f && project < 1.0f)
    {
        return nextP;
    }

    return startP;
}

// Ported from cmangos TravelNode.cpp:1026. True when the upcoming leg is a
// special movement (area trigger / static portal / transport / flightpath /
// teleport); cuts the path to the activation point and returns true.
bool TravelPath::UpcommingSpecialMovement(WorldPosition startPos, float maxDist, bool onTransport)
{
    if (getPath().empty())
    {
        return false;
    }

    auto startP = getNextPoint(startPos, maxDist, onTransport);

    auto nextP = startP;
    if (std::next(nextP) != fullPath.end())
    {
        nextP = std::next(nextP);
    }

    // We are moving towards an area trigger. Move to it and activate it.
    if (startP->type == PathNodeType::NODE_AREA_TRIGGER)
    {
        if (startP->entry)  // For area triggers we need to be close enough to trigger its activation.
        {
            AreaTrigger const* at = sObjectMgr->GetAreaTrigger(startP->entry);
            if (!at)
            {
                return false;
            }

            auto const isInTrigger = [at](WorldPosition const& pos)
            {
                return WithinAreaTrigger::IsPointInAreaTriggerZone(at, pos.GetMapId(), pos.GetPositionX(),
                                                                   pos.GetPositionY(), pos.GetPositionZ(), 0.5f);
            };

            // Not a special movement until the bot is in the trigger. Without this the bot stops as
            // soon as the trigger is the next point, up to maxDist before it.
            if (!isInTrigger(startPos))
            {
                // The trigger in the well of Dalaran is under the rim, and no walkable point is in it: a player jumps
                // in. The bot does that from the node (HandleSpecialMovement).
                AreaTriggerTeleport const* teleport = sObjectMgr->GetAreaTriggerTeleport(startP->entry);
                if (!teleport || teleport->target_mapId != at->map || isInTrigger(startP->point) ||
                    startPos.distance(startP->point) > INTERACTION_DISTANCE)
                {
                    return false;
                }
            }
        }
        // A teleport without a trigger (the floors of Ebon Hold): only from the entry point.
        else if (startPos.distance(startP->point) > INTERACTION_DISTANCE)
        {
            return false;
        }

        cutTo(*startP, false);

        return true;
    }

    // We are moving towards a static portal. Move to it and use it.
    if (startP->type == PathNodeType::NODE_STATIC_PORTAL && startPos.distance(startP->point) < INTERACTION_DISTANCE)
    {
        cutTo(*startP, false);

        return true;
    }

    // We are using a hearthstone or a teleport spell. The leg is two points: here and the destination.
    if (nextP->type == PathNodeType::NODE_TELEPORT)
    {
        cutTo(startP->type == PathNodeType::NODE_TELEPORT ? *startP : *nextP, false);
        return true;
    }

    // We are moving towards a flight path. Move to the flight master and activate it.
    if (startP->type == PathNodeType::NODE_FLIGHTPATH && startPos.distance(startP->point) < INTERACTION_DISTANCE)
    {
        cutTo(*startP, false);
        return true;
    }

    // A transport leg (boat, zeppelin, elevator). The bot walks to the dock, the last point before the
    // leg. MovementAction::HandleSpecialMovement takes over there. cmangos sends the bot to the first
    // point of the leg, the stop position of the transport. That position is over the water or in the
    // air, and this core has no navmesh on a transport to reach it.
    auto legP = fullPath.end();
    if (startP->type == PathNodeType::NODE_TRANSPORT)
    {
        legP = startP;
    }
    else if (nextP->type == PathNodeType::NODE_TRANSPORT)
    {
        legP = nextP;
    }

    if (legP != fullPath.end())
    {
        auto const dockP = GetDock(legP);

        // Not at the dock. The bot walks there first: ClipPath ends the walk at the dock.
        if (startPos.distance(dockP->point) > TRANSPORT_DOCK_RANGE)
        {
            return false;
        }

        cutTo(*dockP, false);
        return true;
    }

    return false;
}

// The leg begins with the dock node when the stop has one: the transport link from the dock to
// the stop has no entry, so the leg is dock, stop, ..., stop, dock. The dock node is on the
// navmesh; the stop is over the water or in the air. Without a dock node the dock is the last
// walkable point before the leg.
std::vector<PathNodePoint>::iterator TravelPath::GetDock(std::vector<PathNodePoint>::iterator legP)
{
    while (legP != fullPath.begin() && std::prev(legP)->type == PathNodeType::NODE_TRANSPORT)
    {
        --legP;
    }

    if (legP->entry != 0 && legP != fullPath.begin() && std::prev(legP)->isWalkable())
    {
        return std::prev(legP);
    }

    return legP;
}

// Ported from cmangos TravelNode.cpp:1125. Clip the path at the first gap, special point or transport leg.
void TravelPath::ClipPath(Unit* mover)
{
    auto startP = getNextPoint(mover, 0.0f, false);

    // Check BEFORE cutTo: erase() invalidates startP, and the stale
    // iterator compares equal to the new end() exactly when the cut
    // prefix has as many points as the remainder — the early return
    // then fired mid-route and the WHOLE remaining path was dispatched
    // as one unclipped spline (the observed 243y dispatches). Latent in
    // the reference too; this restores its intended semantics.
    if (startP == fullPath.end())
    {
        return;
    }

    // Near the dock, the next point is already the transport. The bot walks to the dock first.
    if (startP->type == PathNodeType::NODE_TRANSPORT)
    {
        startP = GetDock(startP);
        if (startP->entry == 0)
        {
            startP->type = PathNodeType::NODE_PATH;
        }
    }

    cutTo(*startP, false);

    if (fullPath.empty())
    {
        return;
    }

    // cmangos also ends the walk at a hazard, and at the attack range of a creature that already fights the bot or that
    // the bot attacks next. Here the bot is in the combat state then and does not travel (see also
    // HasCreatureAboutToAttack and the "avoid mobs" strategy), and `avoid aoe` handles the hazards.

    // The path starts on a transport leg and the bot is not at its dock. There is no point to walk to.
    if (fullPath.begin()->type == PathNodeType::NODE_TRANSPORT)
    {
        fullPath.clear();
        return;
    }

    auto endP = fullPath.end();
    auto prevP = fullPath.begin();

    // The bot stands on the first point. If a gap follows, a clip at the gap leaves only this point and
    // the bot does not move again. In that case, go across the gap: the core finds the path to the
    // other side.
    bool const atFirstPoint =
        mover && WorldPosition(mover).distance(fullPath.begin()->point) < sPlayerbotAIConfig.TooCloseDistance;

    float pathLength = 0.0f;

    for (auto p = fullPath.begin(); p != fullPath.end(); p++)
    {
        if (p != fullPath.begin() && p->point.GetMapId() == prevP->point.GetMapId())
        {
            pathLength += p->point.distance(prevP->point);
        }

        // The walk ends before a transport leg. The points of the leg are positions of the transport,
        // over the water or in the air. Each other special point is a place that the bot walks to.
        if (p->type == PathNodeType::NODE_TRANSPORT)
        {
            endP = prevP;
        }
        else if (p->point.sqDistance(fullPath.begin()->point) > STEP_DISTANCE * STEP_DISTANCE)
        {
            endP = p;
        }
        else if (!p->isWalkable())
        {
            endP = p;
        }
        else if (pathLength > CLIP_WINDING_LENGTH &&
                 pathLength > CLIP_WINDING_RATIO * p->point.distance(fullPath.begin()->point))
        {
            endP = p;
        }
        else if (p->point.sqDistance(prevP->point) > TravelPath::MAX_HOP_SQ &&
                 (prevP != fullPath.begin() || !atFirstPoint))
        {
            endP = prevP;
        }

        if (endP != fullPath.end())
        {
            break;
        }

        prevP = p;
    }

    if (endP == fullPath.end())
    {
        return;
    }

    fullPath.erase(std::next(endP), fullPath.end());
}

float TravelNodeRoute::getTotalDistance()
{
    if (nodes.size() < 2)
    {
        return 0;
    }

    float totalLength = 0;
    for (uint32 i = 0; i < nodes.size() - 1; i++)
    {
        totalLength += nodes[i]->linkDistanceTo(nodes[i + 1]);
    }

    return totalLength;
}

float TravelNodeRoute::getTotalCost(Player* bot, uint32 cGold)
{
    float totalCost = 0.0f;
    for (size_t i = 1; i < nodes.size(); ++i)
    {
        if (!nodes[i - 1]->hasPathTo(nodes[i]))
        {
            return -1.0f;
        }

        TravelNodePath* link = nodes[i - 1]->getPathTo(nodes[i]);
        float const linkCost = link->getCost(bot, cGold);
        if (linkCost < 0.0f)
        {
            return -1.0f;
        }

        cGold -= std::min(cGold, link->getPrice());
        totalCost += linkCost;
    }

    return totalCost;
}

// Ported from cmangos TravelNode.cpp:1236. Faithful cmangos buildPath that
// emits NODE_AREA_TRIGGER / NODE_STATIC_PORTAL legs for the cmangos movement
// layer (MovementAction::JourneyTo).
//
// One name is different: link type 2 is `portal` here and `areaTrigger` in cmangos. Both give NODE_AREA_TRIGGER points.
TravelPath TravelNodeRoute::buildPath(std::vector<WorldPosition> pathToStart, std::vector<WorldPosition> pathToEnd,
                                      Unit* bot, Unit* legUnit)
{
    TravelPath travelPath;

    Unit* botForPath = bot;

    if (!pathToStart.empty())  // From start position to start of path.
    {
        travelPath.addPath(pathToStart, PathNodeType::NODE_PREPATH);
    }

    TravelNode* prevNode = nullptr;
    for (auto& node : nodes)
    {
        if (prevNode)
        {
            TravelNodePath* nodePath = nullptr;
            if (prevNode->hasPathTo(node))  // Get the path to the next node if it exists.
            {
                nodePath = prevNode->getPathTo(node);
            }

            if (!nodePath || !nodePath->getComplete())  // Build the path to the next node if it doesn't exist.
            {
                // Runtime rebuilds mutate the shared node graph (setPathTo
                // map inserts) and route resolution only holds a shared
                // lock — so they run only when a mover is supplied. Both
                // resolvers pass nullptr; incomplete links degrade to a
                // plain move-to-node point below, which the walker handles.
                // Generation-time calls (unique lock) pass a mover.
                if (botForPath)
                {
                    if (!prevNode->isTransport())
                    {
                        nodePath = prevNode->BuildPath(node, botForPath);
                    }
                    else  // For transports we have no proper path since the node is in air/water. Instead we build a
                          // reverse path and follow that.
                    {
                        node->BuildPath(prevNode, botForPath);  // Reverse build to get proper path.
                        nodePath = prevNode->getPathTo(node);
                    }
                }
            }

            TravelNodePath returnNodePath;

            if (!nodePath || !nodePath->getComplete())  // It looks like we can't properly path to our node. Make a
                                                        // temporary reverse path and see if that works instead.
            {
                if (botForPath)
                {
                    if (TravelNodePath* reversePath = node->BuildPath(prevNode, botForPath))
                    {
                        returnNodePath = *reversePath;  // Build reverse path into a temporary.
                        std::vector<WorldPosition> path = returnNodePath.GetPath();
                        std::reverse(path.begin(), path.end());  // Reverse the path.
                        returnNodePath.setPath(path);
                        nodePath = &returnNodePath;
                    }
                }
                else if (legUnit && !prevNode->isTransport() && prevNode->GetMapId() == node->GetMapId() &&
                         prevNode->GetMapId() == legUnit->GetMapId())
                {
                    // Only on the map of the bot, with the bot as path source: each map thread may only
                    // use the navmesh query of its own map (one query per map in this core). A missing
                    // link on another map stays a node point; it is pathed after the bot reaches that map.
                    // Null-mover leg repair: an incomplete link (a link
                    // row whose stored waypoints are missing) must not
                    // collapse to bare node centers — the dispatched
                    // spline interpolates STRAIGHT between them, walking
                    // the bot through the air for the whole gap. Path
                    // the leg live into a LOCAL temporary instead; no
                    // shared-graph mutation, so it stays safe under the
                    // shared lock the resolvers hold.
                    WorldPosition prevPos = *prevNode->getPosition();
                    WorldPosition nodePos = *node->getPosition();
                    std::vector<WorldPosition> localLeg = prevPos.getPathTo(nodePos, legUnit);
                    // Explicit tolerance: the default falls back to
                    // targetPosRecalcDistance (0.1y), which no navmesh
                    // path ever satisfies — the repair would never
                    // apply and the leg would stay a bare node point.
                    if (nodePos.isPathTo(localLeg, 2.0f))
                    {
                        returnNodePath = TravelNodePath(prevPos.distance(nodePos));
                        returnNodePath.setPath(localLeg);
                        returnNodePath.setComplete(true);
                        nodePath = &returnNodePath;
                    }
                }
            }

            if (!nodePath || !nodePath->getComplete())  // If we can not build a path just try to move to the node.
            {
                travelPath.addPoint(*prevNode->getPosition(), PathNodeType::NODE_NODE);
            }
            else if (nodePath->getPathType() == TravelNodePathType::portal)  // entry-trigger edge -> area trigger.
            {
                travelPath.addPoint(*prevNode->getPosition(), PathNodeType::NODE_AREA_TRIGGER,
                                    nodePath->getPathObject());  // Entry point
                travelPath.addPoint(*node->getPosition(), PathNodeType::NODE_AREA_TRIGGER,
                                    nodePath->getPathObject());  // Exit point
            }
            else if (nodePath->getPathType() == TravelNodePathType::staticPortal)  // Teleport to next node.
            {
                travelPath.addPoint(*prevNode->getPosition(), PathNodeType::NODE_STATIC_PORTAL,
                                    nodePath->getPathObject());  // Entry point
                travelPath.addPoint(*node->getPosition(), PathNodeType::NODE_STATIC_PORTAL,
                                    nodePath->getPathObject());  // Exit point
            }
            else if (nodePath->getPathType() == TravelNodePathType::transport)  // Move onto transport
            {
                travelPath.addPath(nodePath->GetPath(), PathNodeType::NODE_TRANSPORT, nodePath->getPathObject());
            }
            else if (nodePath->getPathType() == TravelNodePathType::flightPath)  // Use the flightpath
            {
                travelPath.addPath(nodePath->GetPath(), PathNodeType::NODE_FLIGHTPATH, nodePath->getPathObject());
            }
            else if (nodePath->getPathType() == TravelNodePathType::teleportSpell)  // Cast a teleport spell
            {
                travelPath.addPoint(*prevNode->getPosition(), PathNodeType::NODE_TELEPORT, nodePath->getPathObject());
                travelPath.addPoint(*node->getPosition(), PathNodeType::NODE_TELEPORT, nodePath->getPathObject());
            }
            else
            {
                std::vector<WorldPosition> path = nodePath->GetPath();

                if (path.size() > 1 && node != nodes.back())  // Remove the last point since that will also be the start
                                                              // of the next path.
                {
                    path.pop_back();
                }

                if (path.size() > 1 && prevNode->isPortal() &&
                    nodePath->getPathType() != TravelNodePathType::portal)  // Do not move to the area trigger if we
                                                                            // don't plan to take the portal.
                {
                    path.erase(path.begin());
                }

                if (path.size() > 1 && prevNode->isTransport() &&
                    nodePath->getPathType() != TravelNodePathType::transport)  // Do not move to the transport if we
                                                                               // aren't going to take it.
                {
                    path.erase(path.begin());
                }

                travelPath.addPath(path, PathNodeType::NODE_PATH);
            }
        }
        prevNode = node;
    }

    if (!pathToEnd.empty())
    {
        travelPath.addPath(pathToEnd, PathNodeType::NODE_PATH);
    }

    return travelPath;
}

std::ostringstream const TravelNodeRoute::print()
{
    std::ostringstream out;

    out << sPlayerbotAIConfig.GetTimestampStr();
    out << "+00"
        << ",0,"
        << "\"LINESTRING(";

    for (auto& node : nodes)
    {
        out << std::fixed << node->getPosition()->getDisplayX() << " " << node->getPosition()->getDisplayY() << ",";
    }

    out << ")\"";

    return out;
}

TravelNode* TravelNodeMap::addNode(WorldPosition pos, std::string const preferedName, bool isImportant,
                                   bool checkDuplicate, [[maybe_unused]] bool transport,
                                   [[maybe_unused]] uint32 transportId)
{
    TravelNode* newNode;

    if (checkDuplicate)
    {
        newNode = getNode(pos, nullptr, 5.0f);
        if (newNode)
        {
            // An old node can hang above the ground, and then no walk arrives there. So it goes to the first thing that
            // the generator finds here, as a new node would.
            WorldPosition ground = pos;
            if (generating && foundNodes.insert(newNode).second && !newNode->IsManual() &&
                (SnapToGround(ground) || IsOnFloor(pos)))
            {
                newNode->SetPosition(pos);
            }

            return newNode;
        }
    }

    std::string finalName = preferedName;

    if (!isImportant)
    {
        std::regex last_num("[[:digit:]]+$");
        finalName = std::regex_replace(finalName, last_num, "");
        uint32 nameCount = 1;

        for (auto& node : getNodes())
        {
            if (node->getName().find(preferedName + std::to_string(nameCount)) != std::string::npos)
            {
                nameCount++;
            }
        }

        if (nameCount)
        {
            finalName += std::to_string(nameCount);
        }
    }

    newNode = new TravelNode(pos, finalName, isImportant);

    nodes.push_back(newNode);
    if (generating)
    {
        foundNodes.insert(newNode);
    }

    return newNode;
}

void TravelNodeMap::removeNode(TravelNode* node)
{
    node->removeLinkTo(nullptr, true);

    // Bots look for the nearest node in these lists, so the node must not stay there.
    for (auto* index : {&m_zoneIndex, &m_mapIndex})
    {
        for (auto& [id, indexNodes] : *index)
        {
            std::erase(indexNodes, node);
        }
    }

    for (auto& tnode : nodes)
    {
        if (tnode == node)
        {
            delete tnode;
            tnode = nullptr;
        }
    }

    nodes.erase(std::remove(nodes.begin(), nodes.end(), nullptr), nodes.end());
}

TravelNode* TravelNodeMap::InsertNode(WorldPosition pos, std::string const& name, Unit* unit)
{
    uint32 id = 0;
    for (TravelNode* node : nodes)
    {
        id = std::max(id, node->GetId() + 1);
    }

    TravelNode* newNode = addNode(pos, name, false, false);
    newNode->SetId(id);
    newNode->SetManual();
    AddToZoneIndex(newNode);
    unsavedNodes.push_back(newNode);

    LinkToNearNodes(newNode, unit);
    PrecomputeReachability();
    return newNode;
}

void TravelNodeMap::DeleteNode(TravelNode* node, Unit* unit)
{
    // A node that is not in the database yet took no links away from its neighbours.
    if (std::erase(unsavedNodes, node))
    {
        removeNode(node);
        PrecomputeReachability();
        return;
    }

    // Two neighbours can be connected only through this node, because a link next to that route was useless. They get
    // links between them again (cmangos leaves the gap).
    std::vector<TravelNode*> neighbours;
    for (TravelNode* other : getNodes(*node->getPosition()))
    {
        if (other != node && !other->IsTransportStop() && (other->hasLinkTo(node) || node->hasLinkTo(other)))
        {
            neighbours.push_back(other);
        }
    }

    removedIds.push_back(node->GetId());
    removeNode(node);

    for (auto first = neighbours.begin(); first != neighbours.end(); ++first)
    {
        (*first)->setLinked(false);

        for (auto second = std::next(first); second != neighbours.end(); ++second)
        {
            if (!(*first)->hasPathTo(*second) && !(*second)->hasPathTo(*first) &&
                (*first)->getDistance(*second) <= WALK_LINK_RANGE)
            {
                LinkNodes(*first, *second, unit);
            }
        }
    }

    PrecomputeReachability();
}

bool TravelNodeMap::HasRide(TravelNode* node)
{
    auto const isRide = [](auto& entry) { return entry.second.getPathType() != TravelNodePathType::walk; };
    if (std::any_of(node->getPaths()->begin(), node->getPaths()->end(), isRide))
    {
        return true;
    }

    return std::any_of(
        nodes.begin(), nodes.end(), [node](TravelNode* other)
        { return other->hasPathTo(node) && other->getPathTo(node)->getPathType() != TravelNodePathType::walk; });
}

bool TravelNodeMap::LinkNodes(TravelNode* first, TravelNode* second, Unit* unit)
{
    // Without the costs of the creatures on the way: that search is slow, and LinkNewNodes does it.
    first->BuildPath(second, unit, false);
    if (first->hasLinkTo(second) && !first->isUselessLink(second))
    {
        return true;
    }

    first->removeLinkTo(second, true);
    second->removeLinkTo(first, true);
    return false;
}

std::vector<TravelNode*> TravelNodeMap::LinkToNearNodes(TravelNode* node, Unit* unit)
{
    std::vector<TravelNode*> linkedNodes;

    // The nearest first: a link to a node behind them is useless then, and goes at once.
    for (TravelNode* other : getNodes(*node->getPosition(), generating ? GetGenerationLinkRange() : WALK_LINK_RANGE))
    {
        // A bot reaches the stop of a transport only through its dock node. A link that exists stays as it is.
        if (other == node || other->IsTransportStop() || node->hasPathTo(other) || other->hasPathTo(node))
        {
            continue;
        }

        if (LinkNodes(node, other, unit))
        {
            linkedNodes.push_back(other);
        }
    }

    return linkedNodes;
}

void TravelNodeMap::LinkNewNodes()
{
    std::vector<TravelNode*> newNodes;
    std::vector<uint32> ids;
    for (TravelNode* node : nodes)
    {
        if (!node->isLinked())
        {
            newNodes.push_back(node);
            ids.push_back(node->GetId());
        }
    }

    LOG_INFO("playerbots", "Making links for {} travel nodes that are new or lost a neighbour.", newNodes.size());

    generating = true;
    LoadMaps(newNodes);
    PrepareWalks(newNodes);
    for (auto const& [mapId, ways] : walkWays)
    {
        SearchWalks(mapId, newNodes);
    }

    std::set<NodeLink> newLinks;
    for (TravelNode* node : newNodes)
    {
        for (TravelNode* other : LinkToNearNodes(node, nullptr))
        {
            newLinks.emplace(node, other);
        }

        node->setLinked(true);

        // The new links change the routes.
        for (TravelNode* other : nodes)
        {
            other->clearRoutes();
        }
    }

    for (auto const& [mapId, ways] : walkWays)
    {
        RemoveUselessWalks(mapId, &newLinks);
    }

    std::vector<NodeLink> links;
    for (auto const& [node, other] : newLinks)
    {
        ShapeWalk(node, other);
        for (auto const& [from, to] : {NodeLink(node, other), NodeLink(other, node)})
        {
            if (from->hasLinkTo(to))
            {
                from->getPathTo(to)->calculateCost();
                links.emplace_back(from, to);
            }
        }
    }

    for (TravelNode* node : nodes)
    {
        node->clearRoutes();
    }

    walkWays.clear();
    generating = false;

    SaveLinks(links, PlayerbotsDatabase.BeginTransaction());
    PlayerbotsDatabase.Execute("UPDATE `playerbots_travelnode` SET `linked` = 1 WHERE `id` IN ({})", JoinIds(ids));
}

namespace
{
constexpr char const* INNKEEPERS = "Innkeepers";
constexpr char const* FLIGHT_MASTERS = "Flight masters";
constexpr char const* SPIRIT_HEALERS = "Spirit healers";
constexpr char const* SPIRIT_GUIDES = "Spirit guides";
constexpr char const* BOSSES = "Bosses";
constexpr char const* STARTING_PLACES = "Starting places";
constexpr char const* ENTRANCES = "Entrances, exits and portals to walk into";
constexpr char const* CLICK_PORTALS = "Portals to click";
constexpr char const* ELEVATORS = "Elevators and trams";
constexpr char const* SHIPS = "Ships and zeppelins";
}  // namespace

std::vector<std::string> TravelNodeMap::GetStats()
{
    struct Count
    {
        char const* name;
        uint32 nodes = 0;
        uint32 links = 0;
        uint32 walkLinks = 0;
        uint32 unlinkedNodes = 0;
    };
    Count generated{"Generated"};
    Count manual{"Manual"};
    Count all{"All"};

    {
        std::shared_lock<std::shared_timed_mutex> lock(m_nMapMtx);
        for (TravelNode* node : nodes)
        {
            for (Count* count : {node->IsManual() ? &manual : &generated, &all})
            {
                ++count->nodes;
                count->links += node->getLinks()->size();
                count->unlinkedNodes += node->getLinks()->empty();
                for (auto const& [target, path] : *node->getLinks())
                {
                    count->walkLinks += path->getPathType() == TravelNodePathType::walk;
                }
            }
        }
    }

    std::vector<std::string> lines;
    for (Count const& count : {generated, manual, all})
    {
        lines.push_back(Acore::StringFormat("{}: {}, links: {} ({} on foot), without a link: {}", count.name,
                                            count.nodes, count.links, count.walkLinks, count.unlinkedNodes));
    }

    return lines;
}

std::vector<std::string> TravelNodeMap::GetReport()
{
    // The generator gives its nodes these names.
    struct Kind
    {
        char const* ending;
        char const* name;
    };
    static constexpr Kind KINDS[] = {{"innkeeper", INNKEEPERS},
                                     {"flightMaster", FLIGHT_MASTERS},
                                     {"spirithealer", SPIRIT_HEALERS},
                                     {"spiritguide", SPIRIT_GUIDES},
                                     {" entrance", "Entrances"},
                                     {" exit", "Exits"},
                                     {"entry", "Entrances of elevators and trams"},
                                     {"dock", "Docks of ships and zeppelins"},
                                     {"portal", "Portals"},
                                     {" start", STARTING_PLACES}};
    static constexpr char const* OTHER_NODES = "Middles of areas, bosses, teleports";
    static std::map<uint32, char const*> const CONTINENTS = {
        {0, "Eastern Kingdoms"}, {1, "Kalimdor"}, {530, "Outland and the starting zones"}, {571, "Northrend"}};
    static constexpr char const* OTHER_MAPS = "Dungeons, raids and battlegrounds";
    static constexpr std::pair<TravelNodePathType, char const*> LINKS[] = {
        {TravelNodePathType::walk, "On foot"},
        {TravelNodePathType::flightPath, "Flight routes"},
        {TravelNodePathType::transport, "Lifts, trams, ships and zeppelins"},
        {TravelNodePathType::portal, "Entrances and exits, such as dungeons and the Dark Portal"},
        {TravelNodePathType::staticPortal, "Portals that you click"}};
    constexpr float DOUBLE_RANGE = 5.0f;

    // The link between a stop and its entrance or dock has no number of the ride, but the others of the stop have it.
    auto const findRide = [](TravelNode* node) -> char const*
    {
        for (auto const& [target, path] : *node->getLinks())
        {
            if (path->getPathType() == TravelNodePathType::transport && path->getPathObject())
            {
                if (GameObjectTemplate const* ride = sObjectMgr->GetGameObjectTemplate(path->getPathObject()))
                {
                    return ride->type == GAMEOBJECT_TYPE_TRANSPORT ? ELEVATORS : SHIPS;
                }
            }
        }

        return nullptr;
    };

    std::map<std::string, uint32> kinds;
    std::map<std::string, std::pair<uint32, uint32>> continents;
    std::map<TravelNodePathType, uint32> links;
    uint32 allNodes = 0;
    uint32 allLinks = 0;
    uint32 manualNodes = 0;
    uint32 unlinkedNodes = 0;
    uint32 doubles = 0;
    {
        std::shared_lock<std::shared_timed_mutex> lock(m_nMapMtx);
        std::unordered_map<uint32, std::vector<TravelNode*>> maps;
        for (TravelNode* node : nodes)
        {
            std::string const name = node->getName();
            auto const kind = std::ranges::find_if(KINDS, [&](Kind const& it) { return name.ends_with(it.ending); });
            char const* const ride = findRide(node);
            ++kinds[ride ? ride : kind != std::end(KINDS) ? kind->name : OTHER_NODES];

            auto const continent = CONTINENTS.find(node->GetMapId());
            auto& [nodeCount, linkCount] = continents[continent != CONTINENTS.end() ? continent->second : OTHER_MAPS];
            ++nodeCount;
            linkCount += node->getLinks()->size();
            ++allNodes;
            allLinks += node->getLinks()->size();
            manualNodes += node->IsManual();
            unlinkedNodes += node->getLinks()->empty();
            for (auto const& [target, path] : *node->getLinks())
            {
                ++links[path->getPathType()];
            }

            maps[node->GetMapId()].push_back(node);
        }

        for (auto const& [mapId, mapNodes] : maps)
        {
            for (TravelNode* node : mapNodes)
            {
                doubles += std::ranges::any_of(
                    mapNodes, [&](TravelNode* other)
                    { return other != node && node->getDistance(*other->getPosition()) < DOUBLE_RANGE; });
            }
        }
    }

    struct PlaceCount
    {
        uint32 all = 0;
        uint32 withNode = 0;
        uint32 withLink = 0;
    };
    std::map<std::string, PlaceCount> placeCounts;
    {
        std::vector<Place> const places = GetPlaces();
        std::shared_lock<std::shared_timed_mutex> lock(m_nMapMtx);
        for (Place const& place : places)
        {
            PlaceState const state = FindPlace(place);
            PlaceCount& count = placeCounts[place.kind];
            ++count.all;
            count.withNode += state.hasNode;
            count.withLink += state.hasLink;
        }
    }

    uint32 const dungeonNodes = continents[OTHER_MAPS].first;
    std::vector<std::string> lines = {"Travel nodes:"};
    lines.push_back(Acore::StringFormat("    On the four continents: {}", allNodes - dungeonNodes));
    lines.push_back(Acore::StringFormat("    In dungeons, raids and battlegrounds: {}", dungeonNodes));
    lines.push_back(
        Acore::StringFormat("    Total: {} ({} generated, {} manual)", allNodes, allNodes - manualNodes, manualNodes));

    lines.push_back("Links, each direction counts as one:");
    for (auto const& [type, name] : LINKS)
    {
        lines.push_back(Acore::StringFormat("    {}: {}", name, links[type]));
    }

    lines.push_back(Acore::StringFormat("    Total: {}", allLinks));

    lines.push_back("Where they are:");
    for (auto const& [mapId, name] : CONTINENTS)
    {
        lines.push_back(
            Acore::StringFormat("    {}: {} nodes, {} links", name, continents[name].first, continents[name].second));
    }

    lines.push_back(
        Acore::StringFormat("    {}: {} nodes, {} links", OTHER_MAPS, dungeonNodes, continents[OTHER_MAPS].second));

    lines.push_back("Kinds of nodes:");
    for (Kind const& kind : KINDS)
    {
        lines.push_back(Acore::StringFormat("    {}: {}", kind.name, kinds[kind.name]));
    }

    for (char const* kind : {ELEVATORS, SHIPS, OTHER_NODES})
    {
        lines.push_back(Acore::StringFormat("    {}: {}", kind, kinds[kind]));
    }

    lines.push_back("Places in the game, how many have a node, and how many of these a bot can get to:");
    for (auto const& [kind, count] : placeCounts)
    {
        lines.push_back(
            Acore::StringFormat("    {}: {}, node {}, link {}", kind, count.all, count.withNode, count.withLink));
    }

    lines.push_back("Worth a look:");
    lines.push_back(Acore::StringFormat("    Without a link: {}", unlinkedNodes));
    lines.push_back(Acore::StringFormat("    With another one within {} yards: {}", DOUBLE_RANGE, doubles));
    return lines;
}

std::vector<TravelNodeMap::Place> TravelNodeMap::GetPlaces()
{
    std::vector<Place> places = GetNpcPlaces();
    for (uint32 race = 0; race < sRaceMgr->GetMaxRaces(); ++race)
    {
        for (uint32 playerClass = 0; playerClass < MAX_CLASSES; ++playerClass)
        {
            if (PlayerInfo const* info = sObjectMgr->GetPlayerInfo(race, playerClass))
            {
                WorldPosition const pos(info->mapId, info->positionX, info->positionY, info->positionZ);
                places.push_back({STARTING_PLACES, WorldPosition(pos).getAreaName(false) + " start", pos});
                break;
            }
        }
    }

    for (auto const& [triggerId, teleport] : sObjectMgr->GetAllAreaTriggerTeleports())
    {
        if (AreaTrigger const* trigger = sObjectMgr->GetAreaTrigger(triggerId);
            trigger && HasTriggerTeleport(triggerId))
        {
            if (std::optional<WorldPosition> pos = GetAreaTriggerNodePos(trigger))
            {
                places.push_back(
                    {ENTRANCES, pos->getAreaName(false) + " trigger " + std::to_string(triggerId), *pos, 0, triggerId});
            }
        }
    }

    std::set<uint32> rides;
    std::unordered_set<ObjectGuid::LowType> const eventSpawns = TravelMgr::GetEventObjectSpawns();
    for (auto const& [spawnId, data] : sObjectMgr->GetAllGOData())
    {
        GameObjectTemplate const* info = sObjectMgr->GetGameObjectTemplate(data.id);
        if (!info || eventSpawns.contains(spawnId))
        {
            continue;
        }

        WorldPosition const pos(data.mapid, data.posX, data.posY, data.posZ, data.orientation);
        if (info->type == GAMEOBJECT_TYPE_TRANSPORT && GetLiftAnimation(data.id) && rides.insert(data.id).second)
        {
            places.push_back({ELEVATORS, info->name, pos, data.id});
        }
        else if (uint32 const spellId = GetPortalSpell(info); spellId && GetTeleportTarget(GetTeleportSpell(spellId)))
        {
            places.push_back({CLICK_PORTALS, info->name, pos});
        }
    }

    for (auto const& [entry, info] : *sObjectMgr->GetGameObjectTemplates())
    {
        if (info.type == GAMEOBJECT_TYPE_MO_TRANSPORT)
        {
            if (TransportTemplate const* ship = sTransportMgr->GetTransportTemplate(entry);
                ship && !ship->keyFrames.empty())
            {
                TaxiPathNodeEntry const* first = ship->keyFrames.front().Node;
                places.push_back({SHIPS, info.name, WorldPosition(first->mapid, first->x, first->y, first->z), entry});
            }
        }
    }

    return places;
}

TravelNodeMap::PlaceState TravelNodeMap::FindPlace(Place const& place)
{
    // The generator puts a node on the ground, and uses one that is there already within 5 yards.
    constexpr float RANGE = 15.0f;
    PlaceState state;
    for (TravelNode* node : nodes)
    {
        bool const isNear = (node->GetMapId() == place.pos.GetMapId() && node->getDistance(place.pos) < RANGE) ||
                            (place.trigger && node->IsEntranceOf(place.trigger));
        if (place.ride ? !node->IsStopOf(place.ride) : !isNear)
        {
            continue;
        }

        state.hasNode = true;
        // A stop needs a dock or an entrance: a link that is not the ride itself.
        for (auto const& [target, path] : *node->getLinks())
        {
            if (!place.ride || path->getPathObject() != place.ride)
            {
                state.hasLink = true;
            }
        }

        if (state.hasLink)
        {
            break;
        }
    }

    return state;
}

std::vector<std::string> TravelNodeMap::GetMissingPlaces()
{
    std::vector<Place> const places = GetPlaces();
    std::vector<std::string> withoutNode;
    std::vector<std::string> withoutLink;
    {
        std::shared_lock<std::shared_timed_mutex> lock(m_nMapMtx);
        for (Place const& place : places)
        {
            if (PlaceState const state = FindPlace(place); !state.hasLink)
            {
                std::string const line = Acore::StringFormat(
                    "    {}: {}, .go xyz {:.0f} {:.0f} {:.0f} {}", place.kind, place.name, place.pos.GetPositionX(),
                    place.pos.GetPositionY(), place.pos.GetPositionZ(), place.pos.GetMapId());
                (state.hasNode ? withoutLink : withoutNode).push_back(line);
            }
        }
    }

    std::vector<std::string> lines = {Acore::StringFormat("Places without a node, {}:", withoutNode.size())};
    std::ranges::sort(withoutNode);
    std::ranges::sort(withoutLink);
    lines.insert(lines.end(), withoutNode.begin(), withoutNode.end());
    lines.push_back(Acore::StringFormat("Places with a node that no bot can get to, {}:", withoutLink.size()));
    lines.insert(lines.end(), withoutLink.begin(), withoutLink.end());
    return lines;
}

bool TravelNodeMap::SaveNodeChanges()
{
    if (unsavedNodes.empty() && removedIds.empty())
    {
        return false;
    }

    PlayerbotsDatabaseTransaction trans = PlayerbotsDatabase.BeginTransaction();

    // First the removed nodes: a new node can have the number of one of them.
    if (!removedIds.empty())
    {
        std::string const ids = JoinIds(removedIds);
        trans->Append("DELETE FROM `playerbots_travelnode` WHERE `id` IN ({})", ids);
        for (char const* table : {"playerbots_travelnode_link", "playerbots_travelnode_path"})
        {
            trans->Append("DELETE FROM `{0}` WHERE `node_id` IN ({1}) OR `to_node_id` IN ({1})", table, ids);
        }
    }

    for (TravelNode* node : unsavedNodes)
    {
        trans->Append(GetInsertStatement(node));
    }

    std::vector<uint32> unlinkedIds;
    for (TravelNode* node : nodes)
    {
        if (!node->isLinked())
        {
            unlinkedIds.push_back(node->GetId());
        }
    }

    if (!unlinkedIds.empty())
    {
        trans->Append("UPDATE `playerbots_travelnode` SET `linked` = 0 WHERE `id` IN ({})", JoinIds(unlinkedIds));
    }

    PlayerbotsDatabase.CommitTransaction(trans);

    unsavedNodes.clear();
    removedIds.clear();
    return true;
}

// Here, because the header does not know TravelNodeWays.
TravelNodeMap::TravelNodeMap() = default;
TravelNodeMap::~TravelNodeMap() = default;

std::vector<TravelNode*> TravelNodeMap::getNodes(WorldPosition pos, float range, uint32 transportEntry)
{
    std::vector<TravelNode*> retVec;

    for (auto& node : nodes)
    {
        if (node->GetMapId() == pos.GetMapId())
        {
            if (range != -1 && node->getDistance(pos) > range)
            {
                continue;
            }

            if (transportEntry && !node->IsStopOf(transportEntry))
            {
                continue;
            }

            retVec.push_back(node);
        }
    }

    std::sort(retVec.begin(), retVec.end(), [pos](TravelNode* i, TravelNode* j)
              { return i->getPosition()->distance(pos) < j->getPosition()->distance(pos); });

    return retVec;
}

TravelNode* TravelNodeMap::getNode(WorldPosition pos, [[maybe_unused]] std::vector<WorldPosition>& ppath, Unit* bot,
                                   float range)
{
    // float x = pos.getX(); //not used, line marked for removal.
    // float y = pos.getY(); //not used, line marked for removal.
    // float z = pos.getZ(); //not used, line marked for removal.

    if (bot && !bot->GetMap())
    {
        return nullptr;
    }

    uint32 c = 0;

    std::vector<TravelNode*> nodes = TravelNodeMap::instance().getNodes(pos, range);
    for (auto& node : nodes)
    {
        if (!bot || pos.canPathTo(*node->getPosition(), bot))
        {
            return node;
        }

        c++;

        if (c > 5)  // Max 5 attempts
        {
            break;
        }
    }

    return nullptr;
}

std::vector<TeleportSpellTarget> TravelNodeMap::GetTeleportSpells(Player* bot)
{
    std::vector<TeleportSpellTarget> teleports;
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (!botAI || !bot->IsAlive())
    {
        return teleports;
    }

    // A player decides on the hearthstone and the teleports of the own character (SelfBot) and of the own bots.
    if (botAI->HasGameClientMaster())
    {
        return teleports;
    }

    AiObjectContext* context = botAI->GetAiObjectContext();

    if (AI_VALUE2(bool, "action useful", "hearthstone"))
    {
        if (TravelNode* node = getNode(AI_VALUE(WorldPosition, "home bind"), nullptr, HOME_NODE_RANGE))
        {
            // Each death makes the way home one minute more attractive.
            int32 const minutes = HEARTHSTONE_COST_MINUTES - int32(AI_VALUE(uint32, "death count"));
            teleports.push_back({node, SPELL_HEARTHSTONE, std::max(2.0f, float(minutes * MINUTE))});
        }
    }

    if (bot->IsInCombat())
    {
        return teleports;
    }

    for (uint32 const spellId : MAGE_TELEPORT_SPELLS)
    {
        if (!bot->HasSpell(spellId) || bot->GetSpellHistory()->HasCooldown(spellId) ||
            !AI_VALUE2(uint32, "has reagents for", std::to_string(spellId)))
        {
            continue;
        }

        SpellInfo const* spellInfo = GetTeleportSpell(spellId);
        SpellTargetPosition const* target = spellInfo ? GetTeleportTarget(spellInfo) : nullptr;
        if (!target)
        {
            continue;
        }

        WorldPosition const position(target->target_mapId, target->target_X, target->target_Y, target->target_Z,
                                     target->target_Orientation);
        if (TravelNode* node = getNode(position, nullptr, TELEPORT_NODE_RANGE))
        {
            teleports.push_back({node, spellId, float(MINUTE)});
        }
    }

    return teleports;
}

TravelNodeRoute TravelNodeMap::GetNodeRoute(TravelNode* start, TravelNode* goal, Player* bot,
                                            std::vector<TeleportSpellTarget> const& teleports, FailedNodeSearch* failed)
{
    float botSpeed = bot ? bot->GetSpeed(MOVE_RUN) : 7.0f;

    if (start == goal)
    {
        return TravelNodeRoute();
    }

    // Basic A* algorithm
    std::unordered_map<TravelNode*, TravelNodeStub> m_stubs;

    TravelNodeStub* startStub = &m_stubs.insert(std::make_pair(start, TravelNodeStub(start))).first->second;

    TravelNodeStub* currentNode = nullptr;
    TravelNodeStub* childNode = nullptr;
    float f = 0.f;
    float g = 0.f;
    float h = 0.f;

    std::vector<TravelNodeStub*> open, closed;

    if (bot)
    {
        PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
        if (botAI)
        {
            if (botAI->HasCheat(BotCheatMask::gold))
            {
                startStub->currentGold = 10000000;
            }
            else
            {
                AiObjectContext* context = botAI->GetAiObjectContext();
                startStub->currentGold = AI_VALUE2(uint32, "free money for", (uint32)NeedMoneyFor::travel);
            }
        }
        else
        {
            startStub->currentGold = bot->GetMoney();
        }
    }

    // Min-heap: smallest f at front
    auto heapComp = [](TravelNodeStub* i, TravelNodeStub* j) { return i->totalCost > j->totalCost; };

    std::vector<std::shared_ptr<TravelNode>> portalNodes;
    for (TeleportSpellTarget const& teleport : teleports)
    {
        if (teleport.node == start || (teleport.node != goal && !teleport.node->hasRouteTo(goal)))
        {
            continue;
        }

        portalNodes.push_back(std::make_shared<PortalNode>(start, teleport.node, teleport.spellId));
        TravelNode* portalNode = portalNodes.back().get();
        childNode = &m_stubs.insert(std::make_pair(portalNode, TravelNodeStub(portalNode))).first->second;
        childNode->costFromStart = teleport.cost;
        childNode->heuristic = portalNode->fDist(goal) / botSpeed;
        childNode->totalCost = childNode->costFromStart + childNode->heuristic;
        childNode->currentGold = startStub->currentGold;
        childNode->open = true;
        open.push_back(childNode);
    }

    // cmangos tests this before it adds the teleport spells. There a start node without a route never gets
    // the hearthstone, although the caller has code for a bot without a way out.
    if (start->hasRouteTo(goal))
    {
        startStub->open = true;
        open.push_back(startStub);
    }

    std::make_heap(open.begin(), open.end(), heapComp);

    while (!open.empty())
    {
        std::pop_heap(open.begin(), open.end(), heapComp);
        currentNode = open.back();
        open.pop_back();

        // Lazy deletion: relaxing a node already in the heap pushes a
        // duplicate entry instead of mutating in place (which would
        // corrupt heap order). A node expanded earlier at better cost
        // leaves stale entries behind — skip them.
        if (currentNode->closed)
        {
            continue;
        }

        currentNode->open = false;

        currentNode->closed = true;
        closed.push_back(currentNode);

        if (currentNode->dataNode == goal)
        {
            TravelNodeStub* parent = currentNode->parent;

            std::vector<TravelNode*> path;
            path.push_back(currentNode->dataNode);

            while (parent != nullptr)
            {
                path.push_back(parent->dataNode);
                parent = parent->parent;
            }

            reverse(path.begin(), path.end());

            return TravelNodeRoute(path, portalNodes);
        }

        for (auto const& link : *currentNode->dataNode->getLinks())  // for each successor n' of n
        {
            TravelNode* linkNode = link.first;
            float linkCost = link.second->getCost(bot, currentNode->currentGold);

            if (linkCost <= 0)
            {
                if (uint32 const price = link.second->getPrice(); failed && bot && !bot->isTaxiCheater() &&
                                                                  price > currentNode->currentGold &&
                                                                  price <= startStub->currentGold)
                {
                    failed->isShortOfMoney = true;
                }

                continue;
            }

            childNode = &m_stubs.insert(std::make_pair(linkNode, TravelNodeStub(linkNode))).first->second;
            g = currentNode->costFromStart + linkCost;  // stance from start + distance between the two nodes
            if ((childNode->open || childNode->closed) &&
                childNode->costFromStart <= g)  // n' is already in opend or closed with a lower cost g(n')
            {
                continue;  // consider next successor
            }

            h = childNode->dataNode->fDist(goal) / botSpeed;
            f = g + h;  // compute f(n')
            childNode->totalCost = f;
            childNode->costFromStart = g;
            childNode->heuristic = h;
            childNode->parent = currentNode;

            if (bot && !bot->isTaxiCheater())
            {
                childNode->currentGold = currentNode->currentGold - link.second->getPrice();
            }

            if (childNode->closed)
            {
                childNode->closed = false;
            }

            // Always push on relax — duplicates are cheaper than a
            // corrupted heap; stale entries are skipped at pop time.
            open.push_back(childNode);
            std::push_heap(open.begin(), open.end(), heapComp);
            childNode->open = true;
        }
    }

    if (failed)
    {
        for (TravelNodeStub const* stub : closed)
        {
            failed->reached.insert(stub->dataNode);
        }
    }

    return TravelNodeRoute();
}

// Route selection shared by both resolvers. Cycles the closest candidate
// nodes on both ends and only accepts a route whose begin AND tail legs
// are proven walkable — picking a single nearest node per end skips that
// proof: the begin leg may be unreachable (plan dies mid-flight) and the
// tail collapses to one straight node->destination segment the walker
// rejects, so the route re-derives forever within arrival range.
// Why the last getRoute on this thread returned empty — surfaced by the
// route-resolution debug whisper so failures are attributable in-game.
// thread_local: bots resolve on their map-update thread.
static thread_local std::string s_lastRouteFailReason;

std::string const& TravelNodeMap::GetLastRouteFailReason()
{
    return s_lastRouteFailReason;
}

namespace
{
// A path on the water ends as deep as the bot swims, deeper on a mount (BotPathGenerator::SetWaterHeight).
constexpr float MAX_SWIM_DEPTH = 5.0f;
constexpr float MAX_STEP = 2.0f;

/// The last walks of a journey: from the travel nodes around the destination to the destination itself.
class LastWalks
{
public:
    /// Looks once whether the destination is in a closed place.
    LastWalks(WorldPosition const& startPos, WorldPosition const& endPos, Unit* unit);

    /// The walk from this node, or empty when the bot does not arrive. `mustArrive`: also through enemies.
    std::vector<WorldPosition> const& Find(TravelNode* node, bool mustArrive);
    /// Did the bot not arrive from this node, when it keeps away from enemies?
    [[nodiscard]] bool HasFailed(TravelNode* node) const;
    /// For the log: where the walk ends that came nearest to the destination.
    [[nodiscard]] std::string const& GetEnd() const { return _end; }

private:
    /// Is the destination in a closed place, and this point outside of it?
    [[nodiscard]] bool IsOutside(WorldPosition const& position) const;
    /// The search for `Find`.
    std::vector<WorldPosition> Search(TravelNode* node, bool mustArrive);

    WorldPosition _endPos;
    Unit* _unit;
    bool _isSameMap;
    // Many places have no way in for a walker: a roof, a ledge, a peak. The search for one takes long, because it
    // looks everywhere. Only a node inside such a pocket (a portal, a lift) has a walk to the destination, or a dive.
    std::optional<BotPathGenerator> _pocket;
    G3D::Vector3 _destination;
    bool _canDive = false;
    // A bot that cannot walk to a node needs the same walks once more, for its hearthstone. Each one is only searched
    // once.
    std::map<std::pair<TravelNode*, bool>, std::vector<WorldPosition>> _walks;
    float _gap = FLT_MAX;
    std::string _end;
};

LastWalks::LastWalks(WorldPosition const& startPos, WorldPosition const& endPos, Unit* unit)
    : _endPos(endPos),
      _unit(unit),
      _isSameMap(startPos.GetMapId() == endPos.GetMapId()),
      _destination(endPos.GetPositionX(), endPos.GetPositionY(), endPos.GetPositionZ())
{
    if (!unit || unit->GetMapId() != endPos.GetMapId())
    {
        return;
    }

    _destination = BotPathGenerator::RaiseToSeaFloor(unit, _destination);
    _canDive = WorldPosition(endPos.GetMapId(), _destination.x, _destination.y, _destination.z).isInWater();
    if (!_pocket.emplace(unit).FindPocket(_destination))
    {
        _pocket.reset();
    }
}

std::vector<WorldPosition> const& LastWalks::Find(TravelNode* node, bool mustArrive)
{
    auto const [walk, isNew] = _walks.try_emplace({node, mustArrive});
    if (isNew)
    {
        walk->second = Search(node, mustArrive);
    }

    return walk->second;
}

bool LastWalks::HasFailed(TravelNode* node) const
{
    auto const walk = _walks.find({node, false});
    return walk != _walks.end() && walk->second.empty() && !IsOutside(*node->getPosition());
}

bool LastWalks::IsOutside(WorldPosition const& position) const
{
    G3D::Vector3 const point(position.GetPositionX(), position.GetPositionY(), position.GetPositionZ());
    return _pocket && !_pocket->IsInPocket(point) &&
           !(_canDive && (point - _destination).length() < BotPathGenerator::MAX_DIVE_DISTANCE);
}

std::vector<WorldPosition> LastWalks::Search(TravelNode* node, bool mustArrive)
{
    WorldPosition nodePosition = *node->getPosition();
    if (IsOutside(nodePosition))
    {
        _end = ", closed place";
        return {};
    }

    // Cross-map: the mover's map changes mid-route, so a live tail can't be computed from here; the
    // route is re-resolved after the transition.
    if (!_isSameMap)
    {
        return {nodePosition, _endPos};
    }

    // Somebody behind a counter or on a small platform: as near as this, the bot can talk to them. But a walk that ends
    // at the right place is better.
    constexpr float NEARLY_THERE = 3.0f;
    float const reach = mustArrive ? NEARLY_THERE : 1.0f;

    // Same-map travel: the tail must be a live navmesh path from the end node to the destination that
    // actually arrives; otherwise this end node is unusable — move on to the next one.
    std::vector<WorldPosition> path = _endPos.getPathFromPath({nodePosition}, _unit, /*maxAttempt*/ 0, mustArrive);
    if (_endPos.IsReachedBy(path, reach, _unit))
    {
        return path;
    }

    if (!path.empty() && _endPos.distance(path.back()) < _gap)
    {
        WorldPosition const& last = path.back();
        _gap = _endPos.distance(last);
        _end = Acore::StringFormat(", walk from node {} ends {:.1f} yards before it at ({:.0f},{:.0f},{:.0f})",
                                   node->GetId(), _gap, last.GetPositionX(), last.GetPositionY(), last.GetPositionZ());
    }

    // Underwater legs often fail on the sea floor but succeed from the surface — retry there.
    WorldPosition surfaceNode = nodePosition;
    WorldPosition surfaceEnd = _endPos;
    bool const isNodeRaised = surfaceNode.setAtWaterSurface();
    bool const isEndRaised = surfaceEnd.setAtWaterSurface();
    if (isNodeRaised || isEndRaised)
    {
        path = surfaceEnd.getPathFromPath({surfaceNode}, _unit, /*maxAttempt*/ 0, mustArrive);
        if (surfaceEnd.isPathTo(path, reach, isEndRaised ? MAX_SWIM_DEPTH : MAX_STEP))
        {
            return path;
        }
    }

    return {};
}
}  // namespace

TravelNodeRoute TravelNodeMap::getRoute(WorldPosition startPos, WorldPosition endPos,
                                        std::vector<WorldPosition>& startPath, std::vector<WorldPosition>& endPath,
                                        Unit* unit)
{
    s_lastRouteFailReason.clear();

    Player* botPlayer = unit ? unit->ToPlayer() : nullptr;

    // A bot standing on a transport can only start its route from nodes
    // belonging to that transport — shore nodes are unreachable from a
    // moving deck.
    uint32 const transportEntry = (unit && unit->GetTransport()) ? unit->GetTransport()->GetEntry() : 0;

    std::vector<TravelNode*> startNodes = getNodes(startPos, -1, transportEntry);
    std::vector<TravelNode*> endNodes = getNodes(endPos);
    if (startNodes.empty() || endNodes.empty())
    {
        s_lastRouteFailReason = startNodes.empty() ? "no nodes near start" : "no nodes near dest";
        return TravelNodeRoute();
    }

    // getNodes returns the list distance-sorted; keep the closest few.
    constexpr size_t MAX_CANDIDATE_NODES = 5;
    if (startNodes.size() > MAX_CANDIDATE_NODES)
    {
        startNodes.resize(MAX_CANDIDATE_NODES);
    }
    if (endNodes.size() > MAX_CANDIDATE_NODES)
    {
        endNodes.resize(MAX_CANDIDATE_NODES);
    }

    std::vector<TravelNode*> badStartNodes;
    uint32 pairsNoReach = 0, pairsNoAstar = 0, tailFails = 0, beginFails = 0;

    std::vector<TeleportSpellTarget> const teleports =
        botPlayer && !transportEntry ? GetTeleportSpells(botPlayer) : std::vector<TeleportSpellTarget>();

    // A search without a result has looked at the whole part of the graph that the bot can use, and that takes 5 to 10
    // ms. The other pairs of nodes are near the first one, so without this up to 50 searches look at the same part.
    std::vector<FailedNodeSearch> failedSearches;
    auto const isKnownToFail = [&](TravelNode* start, TravelNode* end)
    {
        return std::any_of(
            failedSearches.begin(), failedSearches.end(),
            [&](FailedNodeSearch const& search)
            {
                // What the bot can reach from `start`, that search has reached too.
                if (search.isShortOfMoney || !search.reached.contains(start) || search.reached.contains(end))
                {
                    return false;
                }

                // It left out the teleport spells that do not help for its own goal.
                return std::none_of(teleports.begin(), teleports.end(),
                                    [&](TeleportSpellTarget const& teleport)
                                    {
                                        return !search.reached.contains(teleport.node) &&
                                               (teleport.node == end || teleport.node->hasRouteTo(end));
                                    });
            });
    };
    auto const findNodeRoute = [&](TravelNode* start, TravelNode* end, std::vector<TeleportSpellTarget> const& spells)
    {
        if (isKnownToFail(start, end))
        {
            return TravelNodeRoute();
        }

        FailedNodeSearch search;
        TravelNodeRoute route = GetNodeRoute(start, end, botPlayer, spells, &search);
        if (route.isEmpty())
        {
            failedSearches.push_back(std::move(search));
        }

        return route;
    };

    // The bot keeps away from enemies. Only when it does not arrive from any of these nodes, it goes through them: the
    // next node often has a clean way.
    LastWalks walks(startPos, endPos, unit);
    std::vector<std::pair<TravelNode*, bool>> candidates;
    for (bool const mustArrive : {false, true})
    {
        for (TravelNode* endNode : endNodes)
        {
            candidates.emplace_back(endNode, mustArrive);
        }
    }

    for (auto const& [endNode, mustArrive] : candidates)
    {
        if (mustArrive && !walks.HasFailed(endNode))
        {
            continue;
        }

        // Tail leg, computed once per end node and shared by every
        // start candidate.
        std::vector<WorldPosition> tailPath;

        // Consider the end node itself as the route start first: when
        // the walker can reach it directly, a single-node route (begin
        // leg to the node + tail leg from it) beats any pair that
        // detours through a second node. Vital for leaf nodes placed
        // inside caves — the node pulls the walk through the entrance
        // coil instead of routing backward to a distant neighbor and
        // in again along the stored link.
        std::vector<TravelNode*> orderedStartNodes = startNodes;
        auto selfItr = std::find(orderedStartNodes.begin(), orderedStartNodes.end(), endNode);
        if (selfItr != orderedStartNodes.end())
        {
            std::rotate(orderedStartNodes.begin(), selfItr, selfItr + 1);
        }

        for (TravelNode* startNode : orderedStartNodes)
        {
            if (std::find(badStartNodes.begin(), badStartNodes.end(), startNode) != badStartNodes.end())
            {
                continue;
            }

            WorldPosition startNodePosition = *startNode->getPosition();
            float const maxStartDistance = startNode->isTransport() ? 20.0f : 1.0f;

            TravelNodeRoute route;
            if (startNode == endNode)
            {
                // Single-node route: no links to traverse — the plan is
                // just begin leg to the node plus tail leg from it.
                route = TravelNodeRoute({startNode});
            }
            else
            {
                if (!startNode->hasRouteTo(endNode))
                {
                    ++pairsNoReach;
                    continue;
                }

                route = findNodeRoute(startNode, endNode, teleports);
                if (route.isEmpty())
                {
                    ++pairsNoAstar;
                    continue;
                }
            }

            // On a transport there is no walkable navmesh under the
            // bot, so the begin leg can't be walk-validated. The bot
            // gets off to the first point of the route on land
            // (MovementAction::LeaveTransport), where later legs walk
            // normally. A route of one node has no such point without
            // the tail leg.
            if (transportEntry)
            {
                std::vector<WorldPosition> landPath;
                if (startNode == endNode)
                {
                    landPath = walks.Find(endNode, mustArrive);
                    if (landPath.empty())
                    {
                        continue;
                    }
                }

                startPath.clear();
                endPath = landPath;
                return route;
            }

            if (tailPath.empty())
            {
                tailPath = walks.Find(endNode, mustArrive);
                if (tailPath.empty())
                {
                    tailFails += mustArrive || !walks.HasFailed(endNode);
                    break;
                }
            }

            // Begin leg: crop the caller's probe to the start node when
            // it already passes close enough; otherwise path live. A
            // start node neither reaches is skipped for every end node.
            std::vector<WorldPosition> newStartPath = startPath;
            bool hasPath = startNodePosition.cropPathTo(newStartPath, maxStartDistance);
            if (!hasPath)
            {
                newStartPath = startPos.getPathTo(startNodePosition, unit);
                hasPath = startNodePosition.isPathTo(newStartPath, maxStartDistance);
            }
            if (!hasPath)
            {
                // Underwater begin legs: retry from the surface.
                WorldPosition surfaceStart = startPos;
                WorldPosition surfaceNode = startNodePosition;
                bool const isStartRaised = surfaceStart.setAtWaterSurface();
                bool const isNodeRaised = surfaceNode.setAtWaterSurface();
                if (isStartRaised || isNodeRaised)
                {
                    newStartPath = surfaceStart.getPathTo(surfaceNode, unit);
                    hasPath =
                        surfaceNode.isPathTo(newStartPath, maxStartDistance, isNodeRaised ? MAX_SWIM_DEPTH : MAX_STEP);
                }
            }
            if (!hasPath)
            {
                ++beginFails;
                badStartNodes.push_back(startNode);
                continue;
            }

            startPath = newStartPath;
            endPath = tailPath;
            return route;
        }
    }

    // No node that the bot can walk to. As in cmangos, a teleport spell can still bring it to a place with a
    // route: the search starts at the bot itself.
    if (!teleports.empty())
    {
        TravelNode botNode(startPos, "Bot Pos", false);
        for (TravelNode* endNode : endNodes)
        {
            // Each route begins with one of the spells.
            if (std::none_of(teleports.begin(), teleports.end(),
                             [&](TeleportSpellTarget const& teleport)
                             {
                                 return (teleport.node == endNode || teleport.node->hasRouteTo(endNode)) &&
                                        !isKnownToFail(teleport.node, endNode);
                             }))
            {
                continue;
            }

            TravelNodeRoute route = GetNodeRoute(&botNode, endNode, botPlayer, teleports);
            if (route.isEmpty())
            {
                continue;
            }

            std::vector<WorldPosition> tailPath = walks.Find(endNode, /*mustArrive*/ false);
            if (tailPath.empty() && walks.HasFailed(endNode))
            {
                tailPath = walks.Find(endNode, /*mustArrive*/ true);
            }

            if (tailPath.empty())
            {
                continue;
            }

            startPath = {startPos};
            endPath = tailPath;
            return route;
        }
    }

    s_lastRouteFailReason = "noReach:" + std::to_string(pairsNoReach) + " noAstar:" + std::to_string(pairsNoAstar) +
                            " tailFail:" + std::to_string(tailFails) + " beginFail:" + std::to_string(beginFails) +
                            " (s:" + std::to_string(startNodes.size()) + " e:" + std::to_string(endNodes.size()) + ")" +
                            walks.GetEnd();
    return TravelNodeRoute();
}

// Ported from cmangos TravelNode.cpp:1894. Resolve a full A->B TravelPath: try a
// 40-step mmap probe first (direct walk beats a node hop), otherwise route
// through the node graph and assemble with buildPath.
// cmangos getFullPath: a walk that ends near the destination, against a route with a flight, ship or lift.
bool TravelNodeMap::IsWalkFaster(TravelNodeRoute& route, WorldPosition startPos, WorldPosition endPos,
                                 std::vector<WorldPosition> const& walkPath,
                                 std::vector<WorldPosition> const& startPath, std::vector<WorldPosition> const& endPath,
                                 Unit* unit)
{
    if (!unit || unit->GetTransport() || startPos.GetMapId() != endPos.GetMapId() || walkPath.size() < 2 ||
        !endPos.IsReachedBy(walkPath, WALK_INSTEAD_OF_RIDE_RANGE, unit))
    {
        return false;
    }

    Player* bot = unit->ToPlayer();
    bool hasRide = false;
    std::vector<TravelNode*> const routeNodes = route.getNodes();
    for (size_t i = 1; i < routeNodes.size(); ++i)
    {
        if (!routeNodes[i - 1]->hasPathTo(routeNodes[i]))
        {
            continue;
        }

        TravelNodePath* link = routeNodes[i - 1]->getPathTo(routeNodes[i]);
        if (link->getPathType() != TravelNodePathType::walk)
        {
            hasRide = true;
            continue;
        }

        // Strong creatures make the cost of a link higher than its time, so the times cannot be compared.
        for (uint8 const level : link->getMaxLevelCreature())
        {
            if (bot && level > bot->GetLevel() + 10)
            {
                return false;
            }
        }
    }

    float const runSpeed = unit->GetSpeed(MOVE_RUN);
    if (!hasRide || runSpeed <= 0.0f)
    {
        return false;
    }

    // The bot swims slower than it runs, so the length says nothing about the time.
    for (size_t i = 0; i < walkPath.size(); i += 8)
    {
        if (WorldPosition(walkPath[i]).isInWater())
        {
            return false;
        }
    }

    float const rideCost =
        route.getTotalCost(bot, bot ? (bot->isTaxiCheater() ? uint32(MAX_MONEY_AMOUNT) : bot->GetMoney()) : 0);
    if (rideCost < 0.0f)
    {
        return false;
    }

    float const walkToRide = GetPathLengthSameMap(startPath) + GetPathLengthSameMap(endPath);
    return GetPathLengthSameMap(walkPath) / runSpeed <= rideCost + walkToRide / runSpeed;
}

TravelPath TravelNodeMap::getFullPath(WorldPosition startPos, WorldPosition endPos, Unit* unit, bool prefersFlight)
{
    TravelPath movePath;
    std::vector<WorldPosition> beginPath, endPath;

    // A goal that is near: the bot walks there, and not first to a travel node, out of the mine and back in again.
    constexpr float NEAR_GOAL = 150.0f;
    endPos = endPos.GetSpotToUse(startPos, unit);
    beginPath = endPos.getPathFromPath({startPos}, unit, /*maxAttempt*/ 0,
                                       /*mustArrive*/ startPos.distance(endPos) < NEAR_GOAL);

    // Tight accept (10y, was spellDistance 28.5y): a probe that stops 20+y
    // short — behind a wall inside a tree trunk — must NOT count as
    // "reached" and skip the node graph; a complete path ends within a
    // yard anyway.
    bool reachedByNavmesh = endPos.IsReachedBy(beginPath, 10.0f, unit);

    if (reachedByNavmesh && !prefersFlight)  // If we can get within spell distance a longer route won't help.
    {
        // Disambiguate the whisper: nodes were deliberately skipped
        // because the raw probe already reaches within spellDistance.
        // If a bot still walks into terrain here, the probe FALSELY
        // reports "reached" (its endpoint is within spellDistance of
        // the target but on the wrong side of the obstacle) — a
        // different diagnosis than a failed node route.
        float const probeGap = beginPath.empty() ? -1.0f : endPos.distance(beginPath.back());
        s_lastRouteFailReason = "navmesh-reached spellDist (nodes skipped), probeGap=" + std::to_string((int)probeGap) +
                                " pts=" + std::to_string(beginPath.size());
        return TravelPath(beginPath);
    }

    // [[Node pathfinding system]]
    // Find nodes near the bot and near the end position that have a route between them, then move
    // towards/along the route.
    std::shared_lock<std::shared_timed_mutex> graphLock(sTravelNodeMap.m_nMapMtx);

    // How far the raw mmap probe reached before node routing — the key
    // datum for the no-node case (a bot stalling at a ridge foot means
    // the pure navmesh could not round the obstacle in one resolve).
    float const rawProbeGap = beginPath.empty() ? -1.0f : endPos.distance(beginPath.back());
    size_t const rawProbePts = beginPath.size();
    std::vector<WorldPosition> const walkPath = beginPath;

    // Route selection with validated dense begin AND tail legs (getRoute
    // parity with the reference): candidate node cycling, transport-aware
    // starts, single-node leaf routes and water-surface retries all live
    // in getRoute; the probe computed above feeds its begin-leg crop.
    TravelNodeRoute route = sTravelNodeMap.getRoute(startPos, endPos, beginPath, endPath, unit);
    if (reachedByNavmesh && route.isEmpty())
    {
        return TravelPath(walkPath);
    }

    // As in cmangos: without a route, a walk that ends near the goal is good enough.
    if (route.isEmpty() && endPos.IsReachedBy(walkPath, sPlayerbotAIConfig.SpellDistance, unit))
    {
        return TravelPath(walkPath);
    }

    if (route.isEmpty())
    {
        s_lastRouteFailReason = "rawProbeGap=" + std::to_string((int)rawProbeGap) + "/" + std::to_string(rawProbePts) +
                                "pts | " + s_lastRouteFailReason;

        graphLock.unlock();

        LOG_DEBUG("playerbots", "[Travel] {} no node route ({:.0f},{:.0f},{:.0f}) -> ({:.0f},{:.0f},{:.0f}) map {}: {}",
                  unit ? unit->GetName() : "", startPos.GetPositionX(), startPos.GetPositionY(),
                  startPos.GetPositionZ(), endPos.GetPositionX(), endPos.GetPositionY(), endPos.GetPositionZ(),
                  startPos.GetMapId(), s_lastRouteFailReason);

        return movePath;
    }

    if (IsWalkFaster(route, startPos, endPos, walkPath, beginPath, endPath, unit))
    {
        s_lastRouteFailReason = "the walk is faster than the ride";
        return TravelPath(walkPath);
    }

    // buildPath gets no unit on purpose: with one it rebuilds missing
    // link paths at runtime, mutating the shared node graph under only
    // the shared_lock held here — a data race across map-update
    // threads. Without a unit an incomplete link degrades to a plain
    // move-to-node point, which the path walker handles.
    movePath = route.buildPath(beginPath, endPath, nullptr, unit);

    // Without a flight the walk that the navmesh found is the shortest way.
    if (reachedByNavmesh && !movePath.UsesFlight())
    {
        return TravelPath(walkPath);
    }

    return movePath;
}

std::vector<TravelNodeMap::Place> TravelNodeMap::GetNpcPlaces()
{
    std::vector<Place> places;
    std::unordered_map<uint32, std::pair<CreatureTemplate const*, WorldPosition>> bossMap;
    std::unordered_set<ObjectGuid::LowType> const eventSpawns = TravelMgr::GetEventCreatureSpawns();

    for (auto const& [spawnId, creatureData] : sObjectMgr->GetAllCreatureData())
    {
        if (eventSpawns.contains(spawnId))
        {
            continue;
        }

        WorldPosition const pos(creatureData.mapid, creatureData.posX, creatureData.posY, creatureData.posZ,
                                creatureData.orientation);
        CreatureTemplate const* cInfo = sObjectMgr->GetCreatureTemplate(creatureData.id);
        if (!cInfo)
        {
            continue;
        }

        if (cInfo->npcflag & UNIT_NPC_FLAG_INNKEEPER)
        {
            places.push_back({INNKEEPERS, WorldPosition(pos).getAreaName(false) + " innkeeper", pos});
        }
        else if (cInfo->npcflag & UNIT_NPC_FLAG_FLIGHTMASTER)
        {
            places.push_back({FLIGHT_MASTERS, WorldPosition(pos).getAreaName(false) + " flightMaster", pos});
        }
        else if (cInfo->npcflag & UNIT_NPC_FLAG_SPIRITHEALER)
        {
            places.push_back({SPIRIT_HEALERS, WorldPosition(pos).getAreaName(false) + " spirithealer", pos});
        }
        else if (cInfo->npcflag & UNIT_NPC_FLAG_SPIRITGUIDE)
        {
            places.push_back({SPIRIT_GUIDES, WorldPosition(pos).getAreaName(false) + " spiritguide", pos});
        }
        else if (cInfo->rank == CREATURE_ELITE_WORLDBOSS)
        {
            places.push_back({BOSSES, cInfo->Name, pos});
        }
        else if (cInfo->rank == CREATURE_ELITE_ELITE && !WorldPosition(pos).isOverworld())
        {
            // In a dungeon: an elite that is there only one time.
            auto const [itr, isNew] = bossMap.try_emplace(cInfo->Entry, cInfo, pos);
            if (!isNew)
            {
                itr->second.first = nullptr;
            }
        }
    }

    for (auto const& [entry, boss] : bossMap)
    {
        if (boss.first)
        {
            places.push_back({BOSSES, boss.first->Name, boss.second});
        }
    }

    return places;
}

void TravelNodeMap::generateNpcNodes()
{
    // Without ground or water no bot can go there: the creature flies, or hangs on the wall.
    for (Place& place : GetNpcPlaces())
    {
        if (SnapToGround(place.pos) || SnapToWater(place.pos) || SnapToGround(place.pos, CREATURE_SEARCH_BOXES))
        {
            addNode(place.pos, place.name, true, true);
        }
    }
}

void TravelNodeMap::generateStartNodes()
{
    std::map<uint8, std::string> startNames;
    startNames[RACE_HUMAN] = "Human";
    startNames[RACE_ORC] = "Orc and Troll";
    startNames[RACE_DWARF] = "Dwarf and Gnome";
    startNames[RACE_NIGHTELF] = "Night Elf";
    startNames[RACE_UNDEAD_PLAYER] = "Undead";
    startNames[RACE_TAUREN] = "Tauren";
    startNames[RACE_GNOME] = "Dwarf and Gnome";
    startNames[RACE_TROLL] = "Orc and Troll";
    startNames[RACE_BLOODELF] = "Blood elf";
    startNames[RACE_DRAENEI] = "Draenei";

    for (uint32 i = 0; i < sRaceMgr->GetMaxRaces(); i++)
    {
        for (uint32 j = 0; j < MAX_CLASSES; j++)
        {
            PlayerInfo const* info = sObjectMgr->GetPlayerInfo(i, j);

            if (!info)
            {
                continue;
            }

            WorldPosition pos(info->mapId, info->positionX, info->positionY, info->positionZ, info->orientation);

            std::string const nodeName = startNames[i] + " start";

            SnapToGround(pos);
            addNode(pos, nodeName, true, true);

            break;
        }
    }
}

void TravelNodeMap::generateAreaTriggerNodes()
{
    // Entrance nodes

    for (auto const& itr : sObjectMgr->GetAllAreaTriggerTeleports())
    {
        AreaTriggerTeleport const& atEntry = itr.second;

        AreaTrigger const* at = sObjectMgr->GetAreaTrigger(itr.first);
        if (!at || !HasTriggerTeleport(itr.first))
        {
            continue;
        }

        std::optional<WorldPosition> ground = GetAreaTriggerNodePos(at);
        if (!ground)
        {
            continue;
        }

        WorldPosition outPos = WorldPosition(atEntry.target_mapId, atEntry.target_X, atEntry.target_Y, atEntry.target_Z,
                                             atEntry.target_Orientation);

        std::string nodeName;

        if (!outPos.isOverworld())
        {
            nodeName = outPos.getAreaName(false) + " entrance";
        }
        else if (!ground->isOverworld())
        {
            nodeName = ground->getAreaName(false) + " exit";
        }
        else
        {
            nodeName = ground->getAreaName(false) + " portal";
        }

        TravelNodeMap::instance().addNode(*ground, nodeName, true, true);
    }

    // Exit nodes

    for (auto const& itr : sObjectMgr->GetAllAreaTriggerTeleports())
    {
        AreaTriggerTeleport const& atEntry = itr.second;

        AreaTrigger const* at = sObjectMgr->GetAreaTrigger(itr.first);
        if (!at || !HasTriggerTeleport(itr.first))
        {
            continue;
        }

        std::optional<WorldPosition> ground = GetAreaTriggerNodePos(at);
        if (!ground)
        {
            continue;
        }

        WorldPosition outPos = WorldPosition(atEntry.target_mapId, atEntry.target_X, atEntry.target_Y, atEntry.target_Z,
                                             atEntry.target_Orientation);

        std::string nodeName;

        if (!outPos.isOverworld())
        {
            nodeName = outPos.getAreaName(false) + " entrance";
        }
        else if (!ground->isOverworld())
        {
            nodeName = ground->getAreaName(false) + " exit";
        }
        else
        {
            nodeName = ground->getAreaName(false) + " portal";
        }

        // TravelNode* entryNode = TravelNodeMap::instance().getNode(outPos, nullptr, 20.0f);  // Entry side, portal
        // exit. //not used, line marked for removal.

        SnapToGround(outPos);
        TravelNode* outNode =
            TravelNodeMap::instance().addNode(outPos, nodeName, true, true);  // Exit size, portal exit.

        TravelNode* inNode = TravelNodeMap::instance().getNode(*ground, nullptr, 5.0f);  // Entry side, portal center.

        // Portal link from area trigger to area trigger destination.
        if (outNode && inNode)
        {
            TravelNodePath travelPath(0.1f, 3.0f, (uint8)TravelNodePathType::portal, itr.first, true);
            travelPath.setPath({*inNode->getPosition(), *outNode->getPosition()});
            inNode->setPathTo(outNode, travelPath);
        }
    }
}

void TravelNodeMap::generateTransportNodes()
{
    stopsWithoutDock.clear();

    for (auto const& itr : *sObjectMgr->GetGameObjectTemplates())
    {
        GameObjectTemplate const* data = &itr.second;
        if (!data || (data->type != GAMEOBJECT_TYPE_TRANSPORT && data->type != GAMEOBJECT_TYPE_MO_TRANSPORT))
        {
            continue;
        }

        // A lift or a tram moves by its animation. Its first number is not the route of a ship.
        if (data->type == GAMEOBJECT_TYPE_TRANSPORT)
        {
            generateElevatorNodes(itr.first, data);
            continue;
        }

        uint32 pathId = data->moTransport.taxiPathId;
        float const moveSpeed = data->moTransport.moveSpeed ? data->moTransport.moveSpeed : DEFAULT_TRANSPORT_SPEED;
        float const acceleration = data->moTransport.accelRate;
        if (pathId >= sTaxiPathNodesByPath.size())
        {
            continue;
        }

        TaxiPathNodeList const& path = sTaxiPathNodesByPath[pathId];

        if (path.empty())
        {
            continue;
        }

        // The points of the route and the stops. The core stops a ship only at its key frames with a stop
        // action (TransportMgr, KeyFrame::IsStopFrame); the delay of a taxi path node alone is not a stop.
        // Without key frames (no transport template) the delay decides, as in cmangos.
        struct TransportPoint
        {
            WorldPosition pos;
            bool stop;
        };

        std::vector<TransportPoint> transportPoints;
        TransportTemplate const* transportTemplate = sTransportMgr->GetTransportTemplate(itr.first);
        if (transportTemplate && !transportTemplate->keyFrames.empty())
        {
            for (KeyFrame const& keyFrame : transportTemplate->keyFrames)
            {
                transportPoints.push_back(
                    {WorldPosition(keyFrame.Node->mapid, keyFrame.Node->x, keyFrame.Node->y, keyFrame.Node->z, 0.0f),
                     keyFrame.IsStopFrame()});
            }
        }
        else
        {
            for (auto const& p : path)
            {
                transportPoints.push_back({WorldPosition(p->mapid, p->x, p->y, p->z, 0.0f), p->delay > 0});
            }
        }

        std::vector<WorldPosition> ppath;
        TravelNode* prevNode = nullptr;

        auto const makeRide = [&]()
        {
            float const length = GetPathLengthSameMap(ppath);
            TravelNodePath ride(length, GetTransportRideTime(length, moveSpeed, acceleration),
                                (uint8)TravelNodePathType::transport, itr.first, true);
            ride.setPath(ppath);
            return ride;
        };

        // Loop over the path and connect stop locations.
        for (TransportPoint const& point : transportPoints)
        {
            WorldPosition pos = point.pos;

            if (prevNode)
            {
                ppath.push_back(pos);
            }

            if (point.stop)
            {
                TravelNode* node = TravelNodeMap::instance().addNode(pos, data->name, true, true, true, itr.first);

                WorldPosition dockPos = pos;
                dockPos.setZ(dockPos.GetPositionZ() + GetShipDockHeight(data->displayId));
                makeDockNode(node, dockPos, "dock");

                if (!prevNode)
                {
                    ppath.push_back(pos);
                }
                else
                {
                    // From the earlier stop to this stop, the direction in which the points run.
                    prevNode->setPathTo(node, makeRide());
                    ppath.clear();
                    ppath.push_back(pos);
                }

                prevNode = node;
            }
        }

        if (!prevNode)
        {
            continue;
        }

        // Continue from start until first stop and connect to end.
        for (TransportPoint const& point : transportPoints)
        {
            WorldPosition pos = point.pos;
            ppath.push_back(pos);

            if (point.stop)
            {
                TravelNode* node = TravelNodeMap::instance().getNode(pos, nullptr, 5.0f);

                if (node != prevNode)
                {
                    prevNode->setPathTo(node, makeRide());
                }
            }
        }
        ppath.clear();
    }
}

void TravelNodeMap::makeDockNode(TravelNode* node, WorldPosition pos, std::string const& dockName)
{
    LoadTerrainAt(pos);

    WorldPosition dockPos = pos;
    bool found = FindDockWithWayOut(dockPos);
    for (DockSearchBox const& box : DOCK_SEARCH_BOXES)
    {
        if (found)
        {
            break;
        }

        dockPos = pos;
        found = dockPos.ClosestCorrectPoint(box.range, box.height);
    }

    // Without a dock the bots cannot reach this stop, and no route uses the transport here. Log it, so
    // that the place can get a manual node. A lift has many frames at the same stop: log it once.
    if (!found)
    {
        if (!stopsWithoutDock.insert(node).second)
        {
            return;
        }

        LOG_ERROR("playerbots", "Travel node generation: no navmesh for a dock of {} near map {} ({}, {}, {}).",
                  node->getName(), pos.GetMapId(), pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ());
        return;
    }

    // Not the stop itself: some lifts stop on the ground, and without its own dock no bot gets to the lift.
    TravelNode* dockNode = nullptr;
    for (TravelNode* other : getNodes(dockPos, DOCK_NODE_MERGE_RANGE))
    {
        if (other != node && !other->HasRide())
        {
            dockNode = other;
            foundNodes.insert(dockNode);
            break;
        }
    }

    if (!dockNode)
    {
        dockNode = addNode(dockPos, node->getName() + dockName, true, false);
    }

    // The link between the dock and the stop is part of the transport, so it has no transport entry.
    TravelNodePath travelPath(dockPos.distance(pos), 0.1f, (uint8)TravelNodePathType::transport, 0, true);
    travelPath.setComplete(true);
    travelPath.setPath({dockPos, pos});
    dockNode->setPathTo(node, travelPath, true);
    travelPath.setPath({pos, dockPos});
    node->setPathTo(dockNode, travelPath, true);

    // The stop is reached only through its dock: walk path generation skips a linked transport node.
    node->setLinked(true);
}

// cmangos generateTransportNodes, elevators and trams (WotLK branch).
void TravelNodeMap::generateElevatorNodes(uint32 entry, GameObjectTemplate const* data)
{
    TransportAnimation const* animation = GetLiftAnimation(entry);
    if (!animation)
    {
        return;
    }

    TransportPathContainer const& animationPath = animation->Path;

    for (GameObjectData const* goData : WorldPosition().getGameObjectsNear(0, entry))
    {
        WorldPosition const basePos(goData->mapid, goData->posX, goData->posY, goData->posZ, goData->orientation);

        // In WotLK the animation offsets are mirrored in X and Y and do not turn with the gameobject.
        auto const framePosition = [&basePos](TransportAnimationEntry const* frame)
        {
            return WorldPosition(basePos.GetMapId(), basePos.GetPositionX() - frame->X,
                                 basePos.GetPositionY() - frame->Y, basePos.GetPositionZ() + frame->Z,
                                 basePos.GetOrientation());
        };

        auto const addStop = [this, entry, data](WorldPosition const& pos, bool secondPass)
        {
            TravelNode* node = addNode(pos, data->name, true, true, true, entry);

            WorldPosition entryPos = pos;
            entryPos.setZ(entryPos.GetPositionZ() + GetElevatorEntryHeight(data->displayId, secondPass));
            makeDockNode(node, entryPos, "entry");

            return node;
        };

        // From stop to stop (cmangos). A ride without points is not in the path of the bot, which then walks into the
        // shaft.
        auto const makeRide = [entry](TravelNode* from, TravelNode* to, float time)
        {
            TravelNodePath ride(0.1f, time, (uint8)TravelNodePathType::transport, entry, true);
            ride.setPath({*from->getPosition(), *to->getPosition()});
            from->setPathTo(to, ride);
        };

        TravelNode* prevNode = nullptr;
        WorldPosition lastPos;
        uint32 lastTime = 0;
        float timeStart = 0.0f;

        // A stop is where two frames in a row have the same position (cmangos), or nearly the same for a while.
        auto const isStop = [&lastPos, &lastTime](WorldPosition const& pos, uint32 time)
        {
            float const move = lastPos.distance(pos);
            return move == 0.0f || (move < LIFT_STOP_MOVE && time >= lastTime + LIFT_STOP_TIME);
        };

        for (auto const& [time, frame] : animationPath)
        {
            WorldPosition pos = framePosition(frame);

            if (isStop(pos, frame->TimeSeg))
            {
                TravelNode* node = addStop(pos, false);

                if (prevNode)
                {
                    float const totalTime = (frame->TimeSeg - timeStart) / IN_MILLISECONDS;

                    makeRide(prevNode, node, totalTime);
                }

                timeStart = frame->TimeSeg;
                prevNode = node;
            }

            lastPos = pos;
            lastTime = frame->TimeSeg;
        }

        if (!prevNode)
        {
            continue;
        }

        // Second pass from the start of the animation, to link the last stop to the first one. As in
        // cmangos, prevNode stays the last stop of the first pass.
        for (auto const& [time, frame] : animationPath)
        {
            WorldPosition pos = framePosition(frame);

            if (isStop(pos, frame->TimeSeg))
            {
                TravelNode* node = addStop(pos, true);

                if (node != prevNode)
                {
                    if (frame->TimeSeg < timeStart)
                    {
                        timeStart = 0.0f;
                    }

                    float const totalTime = (frame->TimeSeg - timeStart) / IN_MILLISECONDS;

                    makeRide(prevNode, node, totalTime);
                    timeStart = frame->TimeSeg;
                }
            }

            lastPos = pos;
            lastTime = frame->TimeSeg;
        }
    }
}

// cmangos uses only spell caster objects. Here also an Orb of Translocation (a goober): without it a bot does not get
// up to or down from Falcon Watch and the Duskwither Spire. An object with a script of its own can refuse the user.
uint32 TravelNodeMap::GetPortalSpell(GameObjectTemplate const* portal)
{
    uint32 const spellId = portal->type == GAMEOBJECT_TYPE_SPELLCASTER ? portal->spellcaster.spellId
                           : portal->type == GAMEOBJECT_TYPE_GOOBER && !portal->ScriptId && !portal->goober.questId
                               ? portal->goober.spellId
                               : 0;
    return spellId && GetTeleportSpell(spellId) ? spellId : 0;
}

// cmangos generatePortalNodes. It makes a node at the destination of every teleport spell; here only the
// spells that a route can use get one.
void TravelNodeMap::generatePortalNodes()
{
    for (uint32 const spellId : MAGE_TELEPORT_SPELLS)
    {
        SpellInfo const* spellInfo = GetTeleportSpell(spellId);
        SpellTargetPosition const* target = spellInfo ? GetTeleportTarget(spellInfo) : nullptr;
        if (!target)
        {
            continue;
        }

        WorldPosition position(target->target_mapId, target->target_X, target->target_Y, target->target_Z,
                               target->target_Orientation);
        SnapToGround(position);
        addNode(position, spellInfo->SpellName[0], true, true);
    }

    // Static portals: a gameobject that casts a teleport spell on the user. Not those of an event: they are not always
    // there.
    std::unordered_set<ObjectGuid::LowType> const eventSpawns = TravelMgr::GetEventObjectSpawns();
    for (auto const& [spawnId, spawn] : sObjectMgr->GetAllGOData())
    {
        if (eventSpawns.contains(spawnId))
        {
            continue;
        }

        GameObjectData const* goData = &spawn;
        GameObjectTemplate const* goInfo = sObjectMgr->GetGameObjectTemplate(goData->id);
        SpellInfo const* spellInfo = goInfo ? GetTeleportSpell(GetPortalSpell(goInfo)) : nullptr;
        if (!spellInfo)
        {
            continue;
        }

        SpellTargetPosition const* target = GetTeleportTarget(spellInfo);
        if (!target)
        {
            continue;
        }

        WorldPosition inPos(goData->mapid, goData->posX, goData->posY, goData->posZ, goData->orientation);
        WorldPosition outPos(target->target_mapId, target->target_X, target->target_Y, target->target_Z,
                             target->target_Orientation);
        SnapToGround(inPos);
        SnapToGround(outPos);

        TravelNode* inNode = addNode(inPos, goInfo->name, true, true);
        TravelNode* outNode = addNode(outPos, goInfo->name, true, true);

        TravelNodePath travelPath(0.1f, 3.0f, (uint8)TravelNodePathType::staticPortal, goData->id, true);
        travelPath.setPath({*inNode->getPosition(), *outNode->getPosition()});
        inNode->setPathTo(outNode, travelPath);
    }
}

// cmangos generateZoneMeanNodes: one node in each area that can be explored, at the centre of the
// creature spawns of that area, named after the area. Areas without an innkeeper, flight master or
// entrance get a waypoint for the walk paths. cmangos collects the spawns per area in
// TravelMgr::LoadQuestTravelTable ("Explore points"). The new RPG system does not need that table, so
// the spawns are collected here.
void TravelNodeMap::generateZoneMeanNodes()
{
    std::map<uint32, std::vector<WorldPosition>> areaPoints;
    std::unordered_set<ObjectGuid::LowType> const eventSpawns = TravelMgr::GetEventCreatureSpawns();

    for (auto const& [spawnId, creatureData] : sObjectMgr->GetAllCreatureData())
    {
        if (eventSpawns.contains(spawnId))
        {
            continue;
        }

        WorldPosition const point(creatureData.mapid, creatureData.posX, creatureData.posY, creatureData.posZ,
                                  creatureData.orientation);

        Map* map = LoadTerrainAt(point);
        if (!map)
        {
            continue;
        }

        AreaTableEntry const* area = sAreaTableStore.LookupEntry(
            map->GetAreaId(PHASEMASK_NORMAL, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ()));

        if (!area || !area->exploreFlag)
        {
            continue;
        }

        areaPoints[area->ID].push_back(point);
    }

    for (auto& [areaId, points] : areaPoints)
    {
        // The centre of the spawns that stand on walkable ground. A flying creature is no place to walk
        // to. Without such a spawn: of the spawns that are not under water, or of all spawns. A node in a
        // lake or the sea is at the surface.
        std::vector<WorldPosition*> centrePoints;
        for (WorldPosition& point : points)
        {
            if (SnapToGround(point) && !point.isUnderWater())
            {
                centrePoints.push_back(&point);
            }
        }

        if (centrePoints.empty())
        {
            for (WorldPosition& point : points)
            {
                if (!point.isUnderWater())
                {
                    centrePoints.push_back(&point);
                }
            }
        }

        if (centrePoints.empty())
        {
            for (WorldPosition& point : points)
            {
                centrePoints.push_back(&point);
            }
        }

        // As WP_MEAN_CENTROID: the point nearest to the centre. But not one on a loose piece of the walking map.
        WorldPosition const centre(centrePoints, WP_CENTROID);
        std::ranges::stable_sort(centrePoints, {},
                                 [&centre](WorldPosition* point) { return centre.GetExactDist(point); });
        auto const itr = std::ranges::find_if(centrePoints, [](WorldPosition* point) { return HasWayOut(*point); });
        WorldPosition pos = **(itr == centrePoints.end() ? centrePoints.begin() : itr);
        // A sunken building: the core knows no water in it, and nobody walks out of it. The node goes to the surface.
        if (Map* map = itr == centrePoints.end() ? LoadTerrainAt(pos) : nullptr)
        {
            if (float const level = map->GetWaterLevel(pos.GetPositionX(), pos.GetPositionY());
                pos.GetPositionZ() < level)
            {
                pos.setZ(level);
            }
        }

        if ((pos.isUnderWater() && SnapToWater(pos)) || SnapToGround(pos) || SnapToWater(pos))
        {
            addNode(pos, pos.getAreaName(), true, true, false);
        }
    }

    LOG_INFO("playerbots", ">> Zone centre nodes for {} areas.", areaPoints.size());
}

namespace
{
/// A travel node that stands in the code.
struct ManualNode
{
    uint32 mapId;
    float x;
    float y;
    float z;
    char const* name;
};

// Nodes for places that the generation does not find. The first 32 come from cmangos. The others are ours: a bot
// that starts at any other node does not get to the quest places around them. Each one is on open ground, away from
// enemies.
constexpr std::array<ManualNode, 158> MANUAL_NODES = {{
    {0, -10416.45f, -3832.53f, -36.92f, "c1-Sunken Temple"},
    {0, -10408.70f, -3834.29f, -44.69f, "c2-Sunken Temple"},
    {0, -10325.23f, -3865.86f, -44.45f, "c3-Sunken Temple"},
    {0, -11367.45f, 1617.10f, 71.22f, "c1-Deadmine exit"},
    {0, -11367.12f, 1610.48f, 76.63f, "c2-Deadmine exit"},
    {0, -11381.49f, 1584.11f, 82.10f, "c3-Deadmine exit"},
    {0, -11379.64f, 1578.79f, 87.84f, "c4-Deadmine exit"},
    {0, -11340.23f, 1571.61f, 94.44f, "c5-Deadmine exit"},
    {1, -3034.70f, 144.04f, 70.87f, "c-Tauren start"},
    {1, -1424.04f, 2945.01f, 134.54f, "c-Maraudon"},
    {1, 4158.01f, 877.60f, -20.68f, "c1-Blackfathom Deeps"},
    {1, 4156.60f, 909.89f, -20.97f, "c2-Blackfathom Deeps"},
    {1, 4157.46f, 916.44f, -17.40f, "c3-Blackfathom Deeps"},
    {1, -588.53f, -2037.69f, 57.60f, "c1-Wailing Caverns"},
    {1, 7016.75f, -2153.84f, 595.09f, "c1-Timbermaw Hold"},
    {530, 571.10f, 6938.97f, -16.81f, "c1-Coilfang"},
    {530, 571.10f, 6938.97f, -15.20f, "c2-Coilfang"},
    {530, 651.07f, 6865.37f, -82.34f, "c3-Coilfang"},
    {530, 607.17f, 6908.68f, -49.20f, "c4-Coilfang"},
    {530, 574.68f, 6942.93f, -37.72f, "c5-Coilfang"},
    {530, 723.74f, 6865.78f, -74.10f, "c6-Coilfang"},
    {530, 731.57f, 6866.01f, -70.47f, "c7-Coilfang"},
    {0, -7502.20f, -1152.98f, 269.55f, "c1-Blackrock Mountain"},
    {0, -7591.31f, -1114.44f, 249.91f, "c2-Blackrock Mountain"},
    {609, 2528.22f, -5580.44f, 162.02f, "c1-The Noxious Pass"},
    {609, 2538.35f, -5573.05f, 162.46f, "c2-The Noxious Pass"},
    {609, 2546.61f, -5563.89f, 162.88f, "c3-The Noxious Pass"},
    {609, 2563.52f, -5547.79f, 163.27f, "c4-The Noxious Pass"},
    {1, -3626.39f, 917.37f, 150.13f, "c1-Dire Maul"},
    {1, -3628.08f, 919.55f, 137.84f, "c2-Dire Maul"},
    {609, 2390.02f, -5640.91f, 377.09f, "c1-Ebon Hold"},
    {609, 2383.65f, -5645.20f, 420.77f, "c2-Ebon Hold"},
    {0, -6620.50f, -1367.20f, 199.40f, "c1-Searing Gorge"},
    {0, -11286.00f, 1571.10f, 69.47f, "c1-Westfall The Dagger Hills"},
    {0, -10744.04f, -3445.42f, -17.42f, "c1-Blasted Lands"},
    {0, -538.83f, -4122.37f, 216.27f, "c1-The Hinterlands JinthaAlor"},
    {0, -1677.42f, -1444.62f, 46.87f, "c1-Arathi Highlands"},
    {0, -485.18f, -1328.96f, 52.91f, "c1-Hillsbrad Foothills Durnholde Keep"},
    {0, -5608.56f, -1746.04f, 360.43f, "c1-Dun Morogh"},
    {0, -11344.69f, 1540.80f, 28.84f, "c2-Westfall The Dagger Hills"},
    {0, -10247.09f, 291.73f, 2.82f, "c1-Duskwood Forlorn Rowe"},
    {0, -14684.07f, 542.87f, 0.23f, "c1-Stranglethorn Vale Wild Shore"},
    {0, -11342.13f, -933.28f, 32.67f, "c1-Stranglethorn Vale"},
    {0, -274.45f, -4028.77f, 174.12f, "c2-The Hinterlands JinthaAlor"},
    {0, 783.46f, -247.43f, 136.95f, "c1-Alterac Mountains Ruins of Alterac"},
    {0, -7023.90f, -1327.47f, 242.43f, "c1-Searing Gorge The Cauldron"},
    {0, -10809.47f, -3562.71f, -9.74f, "c2-Blasted Lands"},
    {0, -10247.97f, -3910.21f, 18.47f, "c1-Swamp of Sorrows Pool of Tears"},
    {0, -6542.80f, -1284.23f, 137.98f, "c2-Searing Gorge"},
    {0, -10600.27f, -1503.73f, 93.24f, "c1-Duskwood"},
    {0, -6481.45f, 319.67f, 375.14f, "c1-Dun Morogh Coldridge Valley"},
    {0, 1423.28f, 548.80f, 45.05f, "c1-Silverpine Forest The Shining Strand"},
    {0, 2765.87f, 1174.05f, 5.28f, "c1-Tirisfal Glades"},
    {0, -8677.81f, 636.59f, 97.63f, "c1-Stormwind City"},
    {0, -10620.69f, -3323.24f, -6.70f, "c1-Swamp of Sorrows Stonard"},
    {0, -1812.40f, -1795.07f, 57.24f, "c2-Arathi Highlands"},
    {0, -14612.93f, 369.33f, 3.95f, "c2-Stranglethorn Vale Wild Shore"},
    {0, -6938.60f, -1443.33f, 255.64f, "c2-Searing Gorge The Cauldron"},
    {1, -1063.60f, 469.69f, 24.48f, "c1-Mulgore"},
    {1, -7435.56f, 1377.64f, -83.79f, "c1-Silithus HiveZora"},
    {1, 5242.67f, -4784.00f, 690.54f, "c1-Winterspring Frostwhisper Gorge"},
    {1, -7413.60f, 1717.76f, -88.42f, "c2-Silithus HiveZora"},
    {1, -8458.67f, -4192.00f, 12.85f, "c1-Tanaris"},
    {1, -8319.87f, 709.60f, -72.96f, "c1-Silithus"},
    {1, -6235.96f, 1033.29f, -39.37f, "c1-Silithus HiveAshi"},
    {1, -7556.40f, 1704.24f, -35.94f, "c3-Silithus HiveZora"},
    {1, -7916.13f, -2437.51f, -28.96f, "c1-Tanaris The Noxious Lair"},
    {1, -7733.33f, 219.33f, -35.11f, "c1-Silithus HiveRegal"},
    {1, -9157.33f, -4112.00f, -42.76f, "c1-Tanaris The Gaping Chasm"},
    {1, 3947.33f, 740.30f, 6.68f, "c1-Ashenvale"},
    {1, -7983.84f, -1129.73f, -325.18f, "c1-UnGoro Crater Terror Run"},
    {1, 4403.32f, 820.61f, 30.26f, "c1-Darkshore Twilight Shore"},
    {1, 4994.18f, -424.13f, 319.15f, "c1-Felwood Jaedenar"},
    {1, -1397.47f, -249.87f, -0.09f, "c1-Mulgore The Golden Plains"},
    {1, -5407.41f, 61.87f, 38.42f, "c1-Feralas The Writhing Deep"},
    {1, 1827.51f, -2746.13f, 81.81f, "c1-Ashenvale The DorDanil Barrow Den"},
    {1, -8551.42f, -4275.46f, 12.77f, "c2-Tanaris"},
    {1, -5312.84f, 431.73f, 11.41f, "c2-Feralas The Writhing Deep"},
    {1, -6595.31f, 771.87f, -52.95f, "c2-Silithus HiveAshi"},
    {1, -894.57f, 386.90f, 30.09f, "c2-Mulgore"},
    {1, 1780.98f, -3995.16f, 53.57f, "c1-Orgrimmar"},
    {1, 3610.88f, -5399.33f, 110.37f, "c1-Azshara Temple of Zin-Malor"},
    {1, -7706.72f, -2606.69f, -56.04f, "c2-Tanaris The Noxious Lair"},
    {1, -8387.00f, -4116.63f, 11.39f, "c3-Tanaris"},
    {1, 10057.42f, 2572.09f, 1283.23f, "c1-Darnassus Cenarion Enclave"},
    {1, -4460.48f, 954.77f, 150.88f, "c1-Feralas"},
    {1, -5175.56f, -2180.44f, 94.01f, "c1-Thousand Needles Darkcloud Pinnacle"},
    {1, -5541.33f, 2288.00f, 4.47f, "c1-Feralas The Forgotten Coast"},
    {1, 3573.87f, -5321.29f, 132.05f, "c2-Azshara Temple of Zin-Malor"},
    {1, -1107.04f, 296.45f, 39.27f, "c3-Mulgore"},
    {1, 3222.93f, -4065.87f, 44.59f, "c1-Ashenvale Southfury River"},
    {1, -668.27f, 630.18f, 143.11f, "c1-Desolace"},
    {1, 7282.13f, -368.09f, 5.54f, "c1-Darkshore Cliffspring River"},
    {530, -730.67f, 3834.67f, 97.07f, "c1-Hellfire Peninsula"},
    {530, -709.39f, 2729.81f, 13.79f, "c1-Hellfire Peninsula Honor Hold"},
    {530, 1749.53f, 5423.47f, 154.64f, "c1-Blades Edge Mountains Deaths Door"},
    {530, 827.32f, 6854.74f, 22.69f, "c1-Zangarmarsh"},
    {530, -329.87f, 3014.67f, -66.15f, "c1-Hellfire Peninsula Hellfire Citadel"},
    {530, -3458.80f, 295.73f, 93.47f, "c1-Shadowmoon Valley Atamal Terrace"},
    {530, 4063.52f, 3863.47f, 193.77f, "c1-Netherstorm Manaforge Ara"},
    {530, -546.36f, 8864.36f, 228.93f, "c1-Nagrand Warmaul Hill"},
    {530, -3686.97f, 272.73f, 91.00f, "c1-Shadowmoon Valley Ruins of Karabor"},
    {530, 10233.81f, -7355.23f, 39.80f, "c1-Eversong Woods"},
    {530, -1607.58f, -10651.47f, 135.51f, "c1-Bloodmyst Isle Amberweb Pass"},
    {530, -2120.53f, 5980.36f, 66.86f, "c1-Nagrand The Barrier Hills"},
    {530, 4197.56f, 2847.38f, 150.56f, "c1-Netherstorm The Stormspire"},
    {530, -1649.82f, 5538.84f, 7.70f, "c1-Shattrath City Lower City"},
    {530, -2469.33f, 1637.33f, -13.53f, "c1-Shadowmoon Valley"},
    {530, -3180.00f, 1918.03f, 121.61f, "c1-Shadowmoon Valley The Deathforge"},
    {530, 3238.80f, 3964.76f, 162.13f, "c1-Netherstorm"},
    {530, -1241.13f, 5800.18f, 2.75f, "c1-Terokkar Forest The Barrier Hills"},
    {530, -2778.67f, 816.00f, 25.83f, "c2-Shadowmoon Valley"},
    {530, 10095.49f, -7066.37f, 17.57f, "c2-Eversong Woods"},
    {530, -2513.42f, 5383.78f, 27.73f, "c1-Terokkar Forest Veil Skith"},
    {530, -3419.56f, 4104.58f, 62.81f, "c1-Terokkar Forest The Bone Wastes"},
    {530, 10655.50f, -6208.57f, 44.81f, "c1-Eversong Woods Sunstrider Isle"},
    {530, 3643.42f, 6545.33f, 155.27f, "c1-Blades Edge Mountains Grishnath"},
    {530, 4614.70f, 2432.73f, 195.26f, "c1-Netherstorm Ruins of Farahlon"},
    {530, 329.44f, 6623.16f, 19.29f, "c2-Zangarmarsh"},
    {571, 5722.67f, 2160.00f, 504.60f, "c1-Icecrown Icecrown Citadel"},
    {571, 2701.91f, -3509.80f, 161.48f, "c1-Howling Fjord Gjalerbron"},
    {571, 2447.68f, -3666.40f, 161.58f, "c2-Howling Fjord Gjalerbron"},
    {571, 3396.56f, -5114.40f, 326.51f, "c1-Grizzly Hills Dun Argol"},
    {571, 6627.60f, 2325.83f, 651.74f, "c1-Icecrown Corprethar: The Horror Gate"},
    {571, 6824.13f, 1456.97f, 391.02f, "c1-Icecrown Mordrethar: The Death Gate"},
    {571, 3546.67f, -986.67f, 76.28f, "c1-Dragonblight Wintergarde Keep"},
    {571, 6855.92f, 3037.73f, 526.47f, "c1-Icecrown"},
    {571, 7354.67f, -1669.33f, 1144.69f, "c1-The Storm Peaks"},
    {571, 6633.20f, 3089.17f, 686.77f, "c2-Icecrown"},
    {571, 6533.33f, 2778.67f, 651.17f, "c2-Icecrown Corprethar: The Horror Gate"},
    {571, 2926.53f, 6133.40f, 77.71f, "c1-Borean Tundra Warsong Hold"},
    {571, 5554.69f, 3162.40f, 489.62f, "c3-Icecrown"},
    {571, -55.60f, -3449.02f, 4.28f, "c1-Howling Fjord Garvans Reef"},
    {571, 4176.16f, -3738.56f, 130.16f, "c1-Grizzly Hills Grizzlemaw"},
    {571, 8346.27f, -575.60f, 913.18f, "c1-The Storm Peaks Terrace of the Makers"},
    {571, 4225.80f, 2198.83f, 127.46f, "c1-Dragonblight Icemist Village"},
    {571, 4374.62f, 5415.82f, 86.82f, "c1-Borean Tundra Magmoth"},
    {571, 5275.35f, 3537.53f, 387.10f, "c1-Wintergrasp"},
    {571, 7682.36f, 5089.60f, 18.71f, "c1-Icecrown Onslaught Harbor"},
    {571, 2856.67f, 1149.55f, 131.62f, "c1-Dragonblight Snowfall Glade"},
    {571, 3401.91f, -5386.76f, 268.16f, "c2-Grizzly Hills Dun Argol"},
    {571, 5046.71f, -3682.13f, 401.84f, "c1-ZulDrak Kolramas"},
    {571, 5925.42f, 563.91f, 610.01f, "c1-Crystalsong Forest"},
    {571, 6106.42f, 1945.27f, 633.05f, "c1-Icecrown Malykriss: The Vile Hold"},
    {571, 6497.96f, 1961.33f, 640.41f, "c2-Icecrown Malykriss: The Vile Hold"},
    {571, 7130.69f, -1347.53f, 916.59f, "c1-The Storm Peaks The Foot Steppes"},
    {571, 7355.87f, -2962.37f, 913.67f, "c1-The Storm Peaks Dun Niffelem"},
    {571, 2547.82f, -5085.42f, 322.37f, "c1-Howling Fjord Frostblade Peak"},
    {571, 3953.81f, 2352.83f, 122.65f, "c2-Dragonblight Icemist Village"},
    {571, 550.42f, -4583.87f, 204.67f, "c1-Howling Fjord New Agamand"},
    {571, 8205.82f, -307.02f, 967.60f, "c1-The Storm Peaks Narvirs Cradle"},
    {571, 912.09f, -2897.09f, 59.34f, "c1-Howling Fjord The Isle of Spears"},
    {571, 3317.77f, -5141.73f, 322.72f, "c3-Grizzly Hills Dun Argol"},
    {571, 8018.80f, -431.97f, 939.14f, "c2-The Storm Peaks Narvirs Cradle"},
    {571, 6424.52f, 2875.56f, 580.35f, "c4-Icecrown"},
    {571, 7961.49f, -689.33f, 985.16f, "c2-The Storm Peaks"},
    {571, 3490.93f, -5257.97f, 178.90f, "c1-Grizzly Hills"},
    {571, 400.75f, -4994.21f, 248.39f, "c1-Howling Fjord"},
}};
}  // namespace

// From cmangos.
void TravelNodeMap::addManualNodes()
{
    // Some of these are near other nodes on purpose, so only a node on the same spot counts as the same node.
    auto const addManualNode = [this](WorldPosition const& position, char const* name)
    {
        TravelNode* node = getNode(position, nullptr, 0.1f);
        if (!node)
        {
            return addNode(position, name, true, false);
        }

        foundNodes.insert(node);
        return node;
    };

    for (ManualNode const& manual : MANUAL_NODES)
    {
        addManualNode(WorldPosition(manual.mapId, manual.x, manual.y, manual.z), manual.name);
    }

    // Dire Maul: a walk link from the upper to the lower point.
    TravelNode* direMaulUpper = getNode(WorldPosition(1, -3626.39f, 917.37f, 150.13f), nullptr, 0.1f);
    TravelNode* direMaulLower = getNode(WorldPosition(1, -3628.08f, 919.55f, 137.84f), nullptr, 0.1f);
    if (direMaulUpper && direMaulLower)
    {
        direMaulUpper->setPathTo(direMaulLower);
    }

    // Ebon Hold: the teleport between the lower and the upper floor, both ways.
    TravelNode* ebonHoldLower = getNode(WorldPosition(609, 2390.02f, -5640.91f, 377.09f), nullptr, 0.1f);
    TravelNode* ebonHoldUpper = getNode(WorldPosition(609, 2383.65f, -5645.20f, 420.77f), nullptr, 0.1f);
    if (ebonHoldLower && ebonHoldUpper)
    {
        TravelNodePath travelPath(0.1f, 3.0f, (uint8)TravelNodePathType::portal, 0, true);
        travelPath.setPath({*ebonHoldLower->getPosition(), *ebonHoldUpper->getPosition()});
        ebonHoldLower->setPathTo(ebonHoldUpper, travelPath);
        travelPath.setPath({*ebonHoldUpper->getPosition(), *ebonHoldLower->getPosition()});
        ebonHoldUpper->setPathTo(ebonHoldLower, travelPath);
    }

    // The gryphons between Ebon Hold and the Scarlet Enclave: a flight path link with the creature to
    // click as object (MovementAction::UseTaxi), both ways.
    struct GryphonLink
    {
        WorldPosition ebonHold;
        char const* ebonHoldName;
        WorldPosition enclave;
        char const* enclaveName;
    };

    static std::array<GryphonLink, 2> const gryphonLinks = {{
        {WorldPosition(609, 2325.03f, -5659.60f, 382.24f), "c3-Ebon Hold",
         WorldPosition(609, 2409.09f, -5722.37f, 154.00f), "c3-Scarlet Enclave"},
        {WorldPosition(609, 2348.58f, -5695.35f, 382.24f), "c4-Ebon Hold",
         WorldPosition(609, 2402.86f, -5727.03f, 154.00f), "c4-Scarlet Enclave"},
    }};

    for (GryphonLink const& link : gryphonLinks)
    {
        TravelNode* upper = addManualNode(link.ebonHold, link.ebonHoldName);
        TravelNode* lower = addManualNode(link.enclave, link.enclaveName);

        TravelNodePath down(0.1f, 3.0f, (uint8)TravelNodePathType::flightPath, EBON_HOLD_GRYPHON_DOWN, true);
        down.setPath({*upper->getPosition(), *lower->getPosition()});
        upper->setPathTo(lower, down);

        TravelNodePath up(0.1f, 3.0f, (uint8)TravelNodePathType::flightPath, EBON_HOLD_GRYPHON_UP, true);
        up.setPath({*lower->getPosition(), *upper->getPosition()});
        lower->setPathTo(upper, up);
    }
}

void TravelNodeMap::generateNodes()
{
    LOG_INFO("playerbots", "-Generating Start nodes");
    generateStartNodes();
    LOG_INFO("playerbots", "-Generating npc nodes");
    generateNpcNodes();
    LOG_INFO("playerbots", "-Generating area trigger nodes");
    generateAreaTriggerNodes();
    LOG_INFO("playerbots", "-Generating transport nodes");
    generateTransportNodes();
    LOG_INFO("playerbots", "-Generating zone centre nodes");
    generateZoneMeanNodes();
    LOG_INFO("playerbots", "-Generating portal nodes");
    generatePortalNodes();
    LOG_INFO("playerbots", "-Adding manual nodes");
    addManualNodes();
}

// Port of cmangos TravelMgr::SetMobAvoidArea. Marks the navmesh around every creature spawn that is
// hostile to both factions, on the maps that have travel nodes, so the generated walk paths keep
// clear of mob camps. Proximity 50y and aggro 20y are the cmangos values. The continents have TravelNodeWays.
void TravelNodeMap::SetMobAvoidArea(std::vector<TravelNode*> const& mapNodes)
{
    std::unordered_set<uint32> nodeMaps;
    for (TravelNode* node : mapNodes)
    {
        if (!walkWays.contains(node->GetMapId()))
        {
            nodeMaps.insert(node->GetMapId());
        }
    }

    uint32 marked = 0;
    for (auto const& [spawnId, creatureData] : sObjectMgr->GetAllCreatureData())
    {
        if (!nodeMaps.contains(creatureData.mapid) || !TravelNodeWays::IsEnemyOfAll(creatureData))
        {
            continue;
        }

        Map* map = sMapMgr->FindBaseMap(creatureData.mapid);
        if (!map)
        {
            continue;
        }

        // The navmesh tile under the spawn must be loaded before it can be marked.
        map->EnsureGridCreated(Acore::ComputeGridCoord(creatureData.posX, creatureData.posY));

        NavMarks::Mark(map, creatureData.posX, creatureData.posY, creatureData.posZ, NAV_AREA_MOB_PROXIMITY, 50.0f);
        NavMarks::Mark(map, creatureData.posX, creatureData.posY, creatureData.posZ, NAV_AREA_MOB_AGGRO, 20.0f);
        ++marked;
    }

    LOG_INFO("playerbots", ">> Marked mob avoidance areas around {} hostile spawns.", marked);
}

namespace
{
/// Is there a link on foot between these two, in this direction? A portal or a ride does not count.
bool HasWalkTo(TravelNode* from, TravelNode* to)
{
    return from->hasLinkTo(to) && from->getPathTo(to)->getPathType() == TravelNodePathType::walk;
}
}  // namespace

void TravelNodeMap::PrepareWalks(std::vector<TravelNode*> const& mapNodes)
{
    for (TravelNode* node : mapNodes)
    {
        uint32 const mapId = node->GetMapId();
        if (walkWays.contains(mapId))
        {
            continue;
        }

        if (std::unique_ptr<TravelNodeWays> ways = TravelNodeWays::Create(mapId))
        {
            walkWays.emplace(mapId, std::move(ways));
        }
    }

    SetMobAvoidArea(mapNodes);
}

std::vector<WorldPosition> TravelNodeMap::FindWalk(TravelNode* from, TravelNode* to,
                                                   std::vector<WorldPosition> const& begin, Unit* bot)
{
    auto const ways = walkWays.find(from->GetMapId());
    if (ways == walkWays.end())
    {
        return to->getPosition()->getPathFromPath(begin, bot);
    }

    std::vector<WorldPosition> way = ways->second->GetWay(from, to);
    if (!way.empty())
    {
        return way;
    }

    // The search of the bots can do more than walk: swim from the open sea, dive, or end beside a ship. But it also
    // climbs where no player can, and it takes long: only ask it where it can help.
    if (!ways->second->CanHaveOtherWay(from, to))
    {
        return begin;
    }

    way = to->getPosition()->getPathFromPath(begin, bot);
    return ways->second->IsTooSteep(way) ? begin : way;
}

bool TravelNodeMap::HasShapedWalk(TravelNode* from, TravelNode* to)
{
    auto const ways = walkWays.find(from->GetMapId());
    return ways != walkWays.end() && ways->second->HasWay(from, to);
}

void TravelNodeMap::RemoveWalk(TravelNode* first, TravelNode* second)
{
    for (auto const& [from, to] : {NodeLink(first, second), NodeLink(second, first)})
    {
        // A portal or a ride in one of the directions stays.
        if (HasWalkTo(from, to))
        {
            from->removeLinkTo(to);
        }
    }
}

// As in TravelNode::isUselessLink: a bot comes out of the exit, and goes on from there.
void TravelNodeMap::RemoveWalksOfEntrance(TravelNode* entrance)
{
    bool hasExit = false;
    std::vector<TravelNode*> others;
    for (auto const& [target, path] : *entrance->getLinks())
    {
        if (path->getPathType() != TravelNodePathType::walk)
        {
            continue;
        }

        if (target->isAreaTriggerTarget())
        {
            hasExit = hasExit || path->getDistance() < AREA_TRIGGER_EXIT_LINK_RANGE;
        }
        else
        {
            others.push_back(target);
        }
    }

    for (TravelNode* other : hasExit ? others : std::vector<TravelNode*>())
    {
        RemoveWalk(entrance, other);
    }
}

void TravelNodeMap::RemoveUselessWalks(uint32 mapId, std::set<NodeLink> const* newLinks)
{
    std::vector<TravelNode*> const mapNodes = getNodes(WorldPosition(mapId, 1, 1));
    std::unordered_map<TravelNode*, std::size_t> numbers;
    LinkNet net;
    for (TravelNode* node : mapNodes)
    {
        // No journey goes on behind the entrance of a dungeon.
        bool const isEntrance = node->getAreaTriggerId() != 0;
        numbers[node] = net.AddNode(!isEntrance);
        if (isEntrance && !newLinks)
        {
            RemoveWalksOfEntrance(node);
        }
    }

    std::vector<NodeLink> links;
    for (TravelNode* node : mapNodes)
    {
        for (auto const& [target, path] : *node->getLinks())
        {
            // Once for both directions.
            bool const isOneWay = !HasWalkTo(target, node);
            if (path->getPathType() == TravelNodePathType::walk && numbers.contains(target) &&
                (node < target || isOneWay))
            {
                links.emplace_back(node, target);
            }
        }
    }

    // The links that always stay come first.
    auto const firstNew =
        std::ranges::stable_partition(
            links, [newLinks](NodeLink const& link)
            { return newLinks && !newLinks->contains(link) && !newLinks->contains({link.second, link.first}); })
            .begin();
    for (auto const& [node, target] : links)
    {
        net.AddLink(numbers[node], numbers[target],
                    walkWays.at(mapId)->GetPrice(node, target, node->getPathTo(target)->GetPath()),
                    !HasWalkTo(target, node));
    }

    std::size_t const oldCount = firstNew - links.begin();
    std::vector<std::size_t> const useless = net.RemoveUseless(oldCount);
    for (std::size_t const number : useless)
    {
        RemoveWalk(links[number].first, links[number].second);
    }

    LOG_INFO("playerbots", ">> Map {}: {} of {} links on foot are needed.", mapId,
             links.size() - oldCount - useless.size(), links.size() - oldCount);
}

void TravelNodeMap::ShapeWalk(TravelNode* from, TravelNode* to)
{
    if (!HasShapedWalk(from, to))
    {
        return;
    }

    std::vector<WorldPosition> way = walkWays.at(from->GetMapId())->GetShapedWay(from, to);
    for (auto const& [start, end] : {NodeLink(from, to), NodeLink(to, from)})
    {
        if (HasWalkTo(start, end))
        {
            start->getPathTo(end)->setPath(way);
            start->getPathTo(end)->calculateCost(true);
        }

        std::reverse(way.begin(), way.end());
    }
}

void TravelNodeMap::ShapeWalks()
{
    std::map<uint32, std::vector<TravelNodeWays::NodePair>> pairs;
    for (TravelNode* node : getNodes())
    {
        for (auto const& [target, path] : *node->getLinks())
        {
            // Once for both directions. A link can also go only one way.
            if (path->getPathType() == TravelNodePathType::walk && (node < target || !HasWalkTo(target, node)))
            {
                pairs[node->GetMapId()].emplace_back(node, target);
            }
        }
    }

    uint32 count = 0;
    for (auto const& [mapId, ways] : walkWays)
    {
        ways->ShapeAll(pairs[mapId], std::max<uint32>(1, std::thread::hardware_concurrency()));
        for (auto const& [node, target] : pairs[mapId])
        {
            ShapeWalk(node, target);
            ++count;
        }
    }

    LOG_INFO("playerbots", ">> Gave {} ways the shape of a walk.", count);
}

void TravelNodeMap::SearchWalks(uint32 mapId, std::vector<TravelNode*> const& mapNodes)
{
    auto const ways = walkWays.find(mapId);
    if (ways == walkWays.end())
    {
        return;
    }

    std::vector<TravelNodeWays::NodePair> pairs;
    for (TravelNode* from : mapNodes)
    {
        if (from->GetMapId() != mapId)
        {
            continue;
        }

        for (TravelNode* to : getNodes(*from->getPosition(), GetGenerationLinkRange()))
        {
            bool const isStop = (from->isTransport() && from->isLinked()) || (to->isTransport() && to->isLinked());
            if (from != to && to->GetMapId() == mapId && !isStop)
            {
                pairs.emplace_back(from, to);
            }
        }
    }

    // The continents are made at the same time, and no map runs yet.
    ways->second->SearchAll(pairs, std::max<uint32>(1, std::thread::hardware_concurrency() / walkWays.size()));
}

void TravelNodeMap::generateWalkPathMap(uint32 mapId)
{
    SearchWalks(mapId, getNodes(WorldPosition(mapId, 1, 1)));
    for (auto& startNode : TravelNodeMap::instance().getNodes(WorldPosition(mapId, 1, 1)))
    {
        if (startNode->isLinked())
        {
            continue;
        }

        for (auto& endNode : TravelNodeMap::instance().getNodes(*startNode->getPosition(), GetGenerationLinkRange()))
        {
            // A linked transport node already has its paths.
            if (endNode->isTransport() && endNode->isLinked())
            {
                continue;
            }

            if (startNode == endNode)
            {
                continue;
            }

            if (startNode->hasCompletePathTo(endNode))
            {
                continue;
            }

            if (startNode->GetMapId() != endNode->GetMapId())
            {
                continue;
            }

            startNode->BuildPath(endNode, nullptr, false);
        }

        startNode->setLinked(true);
    }
}

void TravelNodeMap::generateWalkPaths()
{
    std::set<uint32> nodeMaps;
    for (TravelNode* node : getNodes())
    {
        nodeMaps.insert(node->GetMapId());
    }

    // As in cmangos, each map has its own thread. A walk link stays on its map, so two threads never use the same node,
    // grid or navmesh query.
    std::vector<std::future<void>> calculations;
    for (uint32 mapId : nodeMaps)
    {
        calculations.push_back(std::async(std::launch::async, [this, mapId] { generateWalkPathMap(mapId); }));
    }

    for (std::future<void>& calculation : calculations)
    {
        calculation.get();
    }

    LOG_INFO("playerbots", ">> Generated paths for {} nodes.", getNodes().size());
}

void TravelNodeMap::generateTaxiPaths()
{
    // The server only starts a flight at the own taxi node of a flight master (Player::ActivateTaxiPathTo). The other
    // paths belong to quests or are old. A bot cannot take them, and one of them replaced a link that works: the orb up
    // the Duskwither Spire.
    std::unordered_set<uint32> flightMasterNodes;
    for (auto const& [spawnId, creatureData] : sObjectMgr->GetAllCreatureData())
    {
        CreatureTemplate const* cInfo = sObjectMgr->GetCreatureTemplate(creatureData.id);
        if (!cInfo || !(cInfo->npcflag & UNIT_NPC_FLAG_FLIGHTMASTER))
        {
            continue;
        }

        WorldPosition const flightMaster(creatureData.mapid, creatureData.posX, creatureData.posY, creatureData.posZ);
        for (TeamId const team : {TEAM_ALLIANCE, TEAM_HORDE})
        {
            uint32 const nodeId = sObjectMgr->GetNearestTaxiNode(flightMaster, team);
            TaxiNodesEntry const* node = sTaxiNodesStore.LookupEntry(nodeId);
            if (node && flightMaster.GetExactDist(node->x, node->y, node->z) < TAXI_NODE_RANGE)
            {
                flightMasterNodes.insert(nodeId);
            }
        }
    }

    for (uint32 i = 0; i < sTaxiPathStore.GetNumRows(); ++i)
    {
        TaxiPathEntry const* taxiPath = sTaxiPathStore.LookupEntry(i);

        if (!taxiPath || !flightMasterNodes.contains(taxiPath->from))
        {
            continue;
        }

        TaxiNodesEntry const* startTaxiNode = sTaxiNodesStore.LookupEntry(taxiPath->from);

        if (!startTaxiNode)
        {
            continue;
        }

        TaxiNodesEntry const* endTaxiNode = sTaxiNodesStore.LookupEntry(taxiPath->to);

        if (!endTaxiNode)
        {
            continue;
        }

        TaxiPathNodeList const& nodes = sTaxiPathNodesByPath[taxiPath->ID];

        if (nodes.empty())
        {
            continue;
        }

        WorldPosition startPos(startTaxiNode->map_id, startTaxiNode->x, startTaxiNode->y, startTaxiNode->z);
        WorldPosition endPos(endTaxiNode->map_id, endTaxiNode->x, endTaxiNode->y, endTaxiNode->z);

        TravelNode* startNode = TravelNodeMap::instance().getNode(startPos, nullptr, TAXI_NODE_RANGE);
        TravelNode* endNode = TravelNodeMap::instance().getNode(endPos, nullptr, TAXI_NODE_RANGE);

        if (!startNode || !endNode)
        {
            continue;
        }

        std::vector<WorldPosition> ppath;

        // The taxi path starts near the flight master, not on it. Add the node positions, so the bot can
        // reach the first point and start the flight.
        WorldPosition const firstTaxiPos(nodes.front()->mapid, nodes.front()->x, nodes.front()->y, nodes.front()->z,
                                         0.0f);
        if (startNode->fDist(firstTaxiPos) > TAXI_PATH_NODE_TOLERANCE)
        {
            ppath.push_back(*startNode->getPosition());
        }

        for (auto& n : nodes)
        {
            ppath.push_back(WorldPosition(n->mapid, n->x, n->y, n->z, 0.0));
        }

        if (endNode->fDist(ppath.back()) > TAXI_PATH_NODE_TOLERANCE)
        {
            ppath.push_back(*endNode->getPosition());
        }

        float const length = GetPathLengthSameMap(ppath);
        TravelNodePath travelPath(length, length / TAXI_FLIGHT_SPEED, (uint8)TravelNodePathType::flightPath, i, true);
        travelPath.setPath(ppath);

        // Two nodes have one link. A flight takes the place of a walk (cmangos), but not of the only way on foot. Look
        // at the link and not at the path: a walk that was tried has a path, also when it got no link.
        std::optional<TravelNodePath> oldLink;
        if (startNode->hasLinkTo(endNode))
        {
            oldLink = *startNode->getPathTo(endNode);
        }

        if (oldLink && oldLink->getPathType() != TravelNodePathType::walk)
        {
            continue;
        }

        startNode->setPathTo(endNode, travelPath);
        // Without a bot a route has no flights.
        if (oldLink && GetNodeRoute(startNode, endNode, nullptr).isEmpty())
        {
            startNode->setPathTo(endNode, *oldLink);
        }
    }
}

TravelNodeMap::OldLinks TravelNodeMap::RemoveLinks()
{
    OldLinks removed;
    for (TravelNode* node : getNodes())
    {
        for (auto& [target, path] : *node->getPaths())
        {
            if (node->hasLinkTo(target))
            {
                (path.getPathType() == TravelNodePathType::walk ? removed.walks : removed.others)
                    .push_back({node, target, path});
            }
        }

        node->getLinks()->clear();
        node->getPaths()->clear();
        node->clearRoutes();
        node->setLinked(false);
    }

    return removed;
}

void TravelNodeMap::RestoreManualLinks(std::vector<OldLink> const& oldLinks)
{
    std::set<std::pair<TravelNodePathType, uint32>> objects;
    for (TravelNode* node : getNodes())
    {
        for (auto const& [target, path] : *node->getLinks())
        {
            objects.emplace(path->getPathType(), path->getPathObject());
        }
    }

    uint32 count = 0;
    // The links between a stop and its dock have no number, and they come last: without a ride nobody needs them.
    for (bool const isDockLink : {false, true})
    {
        for (OldLink const& link : oldLinks)
        {
            TravelNodePathType const type = link.path.getPathType();
            uint32 const object = link.path.getPathObject();
            if ((type == TravelNodePathType::transport && !object) != isDockLink ||
                (isDockLink && !link.from->HasRide() && !link.to->HasRide()))
            {
                continue;
            }

            // The flights all come from the game data, at the end of the generation.
            if (type == TravelNodePathType::flightPath || (!link.from->IsManual() && !link.to->IsManual()) ||
                link.from->hasPathTo(link.to) || (object && objects.contains({type, object})))
            {
                continue;
            }

            link.from->setPathTo(link.to, link.path);
            ++count;
        }
    }

    for (TravelNode* node : getNodes())
    {
        if (node->IsTransportStop())
        {
            node->setLinked(true);
        }
    }

    LOG_INFO("playerbots",
             ">> Kept {} of the {} old portals, rides and flights: they belong to a manual node, and the "
             "game data does not have them.",
             count, oldLinks.size());
}

std::vector<WorldPosition> TravelNodeMap::GetWayOfOldLink(OldLink const& link)
{
    std::vector<WorldPosition> way = link.path.GetPath();
    if (way.size() < 2)
    {
        return {};
    }

    for (size_t i = 1; i < way.size(); ++i)
    {
        if (way[i].GetExactDist2d(&way[i - 1]) > OLD_WAY_MAX_JUMP ||
            std::fabs(way[i].GetPositionZ() - way[i - 1].GetPositionZ()) > OLD_WAY_MAX_CLIMB)
        {
            return {};
        }
    }

    // A node can have moved. Then a walk from its new place to the old way, and from the old way to it.
    WorldPosition const& start = *link.from->getPosition();
    if (!start.isPathTo({way.front()}, OLD_WAY_END_RANGE))
    {
        std::vector<WorldPosition> const walk = way.front().getPathFromPath({start}, nullptr);
        if (!way.front().isPathTo(walk, OLD_WAY_END_RANGE))
        {
            return {};
        }

        way.insert(way.begin(), walk.begin(), walk.end());
    }

    WorldPosition& end = *link.to->getPosition();
    if (!end.isPathTo(way, OLD_WAY_END_RANGE))
    {
        way = end.getPathFromPath(way, nullptr);
    }

    return end.isPathTo(way, OLD_WAY_END_RANGE) ? way : std::vector<WorldPosition>();
}

void TravelNodeMap::RestoreNeededLinks(std::vector<OldLink> const& oldLinks)
{
    PrecomputeReachability();

    uint32 count = 0;
    uint32 broken = 0;
    for (OldLink const& link : oldLinks)
    {
        // Without a bot the route has no flights: not every bot has the money or knows the flight master.
        if (link.from->hasLinkTo(link.to) || !GetNodeRoute(link.from, link.to, nullptr).isEmpty())
        {
            continue;
        }

        // A portal goes one way. In the stock data a few of them have a walk link back, straight through the world.
        if (link.to->hasPathTo(link.from) && link.to->getPathTo(link.from)->getPathType() != TravelNodePathType::walk)
        {
            continue;
        }

        // A way that does not arrive is worse than none: a bot walks all of it, and stands still at the end.
        std::vector<WorldPosition> const way = GetWayOfOldLink(link);
        if (way.empty())
        {
            ++broken;
            continue;
        }

        TravelNodePath path;
        path.setPath(way);
        path.setComplete(true);
        path.calculateCost(true);
        link.from->setPathTo(link.to, path);
        PrecomputeReachability();
        ++count;
    }

    LOG_INFO("playerbots",
             ">> Kept {} of the {} old walk links: there is no other way between their nodes. {} do not "
             "arrive and are gone.",
             count, oldLinks.size(), broken);
}

void TravelNodeMap::RemoveDoubleNodes(std::unordered_set<TravelNode*> const& oldNodes)
{
    // The walk links are not there yet: a node with a link now is a portal, its exit, or the stop of a transport.
    std::unordered_set<TravelNode*> linkedNodes;
    // Not the old nodes that the game data still has at the same place: those are taken.
    std::unordered_multimap<std::string, TravelNode*> oldNames;
    for (TravelNode* node : getNodes())
    {
        for (auto const& link : *node->getLinks())
        {
            linkedNodes.insert({node, link.first});
        }

        if (oldNodes.contains(node) && !foundNodes.contains(node))
        {
            oldNames.emplace(GetPlainName(node->getName()), node);
        }
    }

    struct Pair
    {
        float distance;
        TravelNode* newNode;
        TravelNode* oldNode;
        bool isMiddle;
    };
    std::vector<Pair> pairs;
    for (TravelNode* node : getNodes())
    {
        if (oldNodes.contains(node) || linkedNodes.contains(node))
        {
            continue;
        }

        // The spawns that decide on the middle of an area are not the same in each database.
        bool const isMiddle = IsMiddleOfArea(node);
        float const maxDistance = isMiddle ? std::numeric_limits<float>::max() : DOUBLE_NODE_RANGE;
        auto const [first, last] = oldNames.equal_range(GetPlainName(node->getName()));
        for (auto itr = first; itr != last; ++itr)
        {
            if (float const distance = itr->second->getDistance(*node->getPosition());
                itr->second->GetMapId() == node->GetMapId() && distance < maxDistance)
            {
                pairs.push_back({distance, node, itr->second, isMiddle});
            }
        }
    }

    // An old node takes the place of one new node, the nearest. A town can have two flight masters with the same name.
    std::ranges::stable_sort(pairs, {}, &Pair::distance);
    std::unordered_set<TravelNode*> doubles;
    uint32 moved = 0;
    for (Pair const& pair : pairs)
    {
        if (doubles.contains(pair.newNode) || !foundNodes.insert(pair.oldNode).second)
        {
            continue;
        }

        doubles.insert(pair.newNode);

        // The innkeeper or the entrance is at another place now. The middle of an area stays, as nobody is there, but
        // not where no bot can go. And where a creature flies is no place to walk to.
        WorldPosition const newPos = *pair.newNode->getPosition();
        WorldPosition const oldPos = *pair.oldNode->getPosition();
        bool const isBetter =
            IsOnFloor(newPos) && (!pair.isMiddle || !IsOnFloor(oldPos) || (!HasWayOut(oldPos) && HasWayOut(newPos)));
        if (!pair.oldNode->IsManual() && isBetter)
        {
            pair.oldNode->SetPosition(*pair.newNode->getPosition());
            ++moved;
        }
    }

    for (TravelNode* node : doubles)
    {
        removeNode(node);
    }

    LOG_INFO("playerbots", ">> Kept {} nodes, moved {} of them, added {}, and skipped {} doubles.", oldNodes.size(),
             moved, getNodes().size() - oldNodes.size(), doubles.size());
}

void TravelNodeMap::RemoveStaleNodes(std::unordered_set<TravelNode*>& oldNodes, OldLinks& oldLinks)
{
    std::unordered_set<TravelNode*> staleNodes;

    // The middle of an area is not a thing in the game data. It depends on the spawns, and those are not the same in
    // each database. But other nodes have links to it, so it stays. Not when it is no place for a bot.
    auto const isNeededMiddle = [&staleNodes, this](TravelNode* node)
    {
        if (!IsMiddleOfArea(node) || !IsOnFloor(*node->getPosition()))
        {
            return false;
        }

        return std::ranges::none_of(getNodes(*node->getPosition(), MIDDLE_OF_AREA_RANGE),
                                    [&](TravelNode* other)
                                    {
                                        return other != node && !staleNodes.contains(other) &&
                                               GetPlainName(other->getName()) == GetPlainName(node->getName());
                                    });
    };

    for (TravelNode* node : getNodes())
    {
        if (oldNodes.contains(node) && !node->IsManual() && !foundNodes.contains(node) && !isNeededMiddle(node))
        {
            staleNodes.insert(node);
        }
    }

    for (std::vector<OldLink>* links : {&oldLinks.walks, &oldLinks.others})
    {
        std::erase_if(*links, [&staleNodes](OldLink const& link)
                      { return staleNodes.contains(link.from) || staleNodes.contains(link.to); });
    }

    for (TravelNode* node : staleNodes)
    {
        LOG_INFO("playerbots", "Travel node {} on map {} is not in the game data any more.", node->getName(),
                 node->GetMapId());
        oldNodes.erase(node);
        removeNode(node);
    }

    LOG_INFO("playerbots", ">> Removed {} generated nodes that are not in the game data any more.", staleNodes.size());
}

void TravelNodeMap::removeLowNodes(std::unordered_set<TravelNode*> const& oldNodes)
{
    // The flights get their links after this (generateTaxiPaths). In a village on a plateau a flight can be the only
    // way out, so a group with a flight master stays. A group with a node that was there before the generation stays as
    // well: it can be a node that a player added. cmangos removes both.
    std::unordered_set<TravelNode*> flightNodes;
    for (uint32 i = 0; i < sTaxiPathStore.GetNumRows(); ++i)
    {
        TaxiPathEntry const* taxiPath = sTaxiPathStore.LookupEntry(i);
        TaxiNodesEntry const* from = taxiPath ? sTaxiNodesStore.LookupEntry(taxiPath->from) : nullptr;
        TaxiNodesEntry const* to = taxiPath ? sTaxiNodesStore.LookupEntry(taxiPath->to) : nullptr;
        if (!from || !to)
        {
            continue;
        }

        TravelNode* fromNode =
            getNode(WorldPosition(from->map_id, from->x, from->y, from->z), nullptr, TAXI_NODE_RANGE);
        TravelNode* toNode = getNode(WorldPosition(to->map_id, to->x, to->y, to->z), nullptr, TAXI_NODE_RANGE);
        if (fromNode && toNode)
        {
            flightNodes.insert({fromNode, toNode});
        }
    }

    std::vector<TravelNode*> goodNodes;
    std::vector<TravelNode*> remNodes;
    for (auto& node : TravelNodeMap::instance().getNodes())
    {
        if (!node->getPosition()->isOverworld())
        {
            continue;
        }

        if (std::find(goodNodes.begin(), goodNodes.end(), node) != goodNodes.end())
        {
            continue;
        }

        if (std::find(remNodes.begin(), remNodes.end(), node) != remNodes.end())
        {
            continue;
        }

        std::vector<TravelNode*> nodes = node->getNodeMap(true);

        bool const keep = std::any_of(nodes.begin(), nodes.end(), [&](TravelNode* other)
                                      { return flightNodes.contains(other) || oldNodes.contains(other); });
        if (nodes.size() < 5 && !keep)
        {
            remNodes.insert(remNodes.end(), nodes.begin(), nodes.end());
        }
        else
        {
            goodNodes.insert(goodNodes.end(), nodes.begin(), nodes.end());
        }
    }

    for (auto& node : remNodes)
    {
        TravelNodeMap::instance().removeNode(node);
    }
}

// Not in cmangos. Without a link no bot can use a node.
void TravelNodeMap::RemoveNodesWithoutLinks()
{
    auto const isRide = [](TravelNodePath* path)
    { return path->getPathType() == TravelNodePathType::transport && path->getPathObject(); };

    std::unordered_set<TravelNode*> stops;
    for (TravelNode* node : getNodes())
    {
        for (auto const& [target, path] : *node->getLinks())
        {
            if (isRide(path))
            {
                stops.insert({node, target});
            }
        }
    }

    // The link between a stop and its dock is no use when no ship goes from there.
    std::unordered_set<TravelNode*> linkedNodes;
    for (TravelNode* node : getNodes())
    {
        for (auto const& [target, path] : *node->getLinks())
        {
            if (path->getPathType() != TravelNodePathType::transport || stops.contains(node) || stops.contains(target))
            {
                linkedNodes.insert({node, target});
            }
        }
    }

    uint32 count = 0;
    for (TravelNode* node : getNodes())
    {
        if (!node->IsManual() && !linkedNodes.contains(node))
        {
            removeNode(node);
            ++count;
        }
    }

    LOG_INFO("playerbots", ">> Removed {} generated nodes without a link.", count);
}

void TravelNodeMap::removeUselessPaths()
{
    // Clean up node links
    for (auto& startNode : TravelNodeMap::instance().getNodes())
    {
        for (auto& path : *startNode->getPaths())
        {
            if (path.second.getComplete() && startNode->hasLinkTo(path.first))
            {
                ASSERT(true);
            }
        }
    }
    uint32 it = 0;
    while (true)
    {
        uint32 rem = 0;
        // Clean up node links
        for (auto& startNode : TravelNodeMap::instance().getNodes())
        {
            if (!walkWays.contains(startNode->GetMapId()) && startNode->cropUselessLinks())
            {
                rem++;
            }
        }

        // The removed links change the routes. Each pass starts with new route caches (cmangos).
        for (auto& startNode : TravelNodeMap::instance().getNodes())
        {
            startNode->clearRoutes();
        }

        if (!rem)
        {
            break;
        }

        hasToSave = true;
        it++;

        LOG_INFO("playerbots", "Iteration {}, removed {}", it, rem);
    }
}

void TravelNodeMap::calculatePathCosts()
{
    for (auto& startNode : TravelNodeMap::instance().getNodes())
    {
        for (auto& path : *startNode->getLinks())
        {
            TravelNodePath* nodePath = path.second;

            if (path.second->getPathType() != TravelNodePathType::walk)
            {
                continue;
            }

            if (nodePath->getCalculated())
            {
                continue;
            }

            nodePath->calculateCost();
        }
    }

    LOG_INFO("playerbots", ">> Calculated pathcost for {} nodes.", TravelNodeMap::instance().getNodes().size());
}

void TravelNodeMap::CheckWalks(std::vector<OldLink> const& oldLinks)
{
    // A few are right: over a jump, or from the open sea.
    constexpr uint32 MAX_PER_THOUSAND = 5;
    // Up or down by more yards than this, and steeper than 60 degrees: nobody walks there.
    constexpr float MIN_CLIFF = 4.0f;
    constexpr float CLIFF_SLOPE = 1.73f;
    uint32 steps = 0;
    uint32 longSteps = 0;
    uint32 cliffs = 0;
    for (TravelNode* node : getNodes())
    {
        for (auto const& [target, path] : *node->getLinks())
        {
            std::vector<WorldPosition> way =
                path->getPathType() == TravelNodePathType::walk ? path->GetPath() : std::vector<WorldPosition>();
            for (std::size_t i = 1; i < way.size(); ++i)
            {
                float const climb = std::fabs(way[i].GetPositionZ() - way[i - 1].GetPositionZ());
                ++steps;
                longSteps += way[i].sqDistance(way[i - 1]) > TravelPath::MAX_HOP_SQ;
                cliffs += climb > MIN_CLIFF && climb > CLIFF_SLOPE * way[i].GetExactDist2d(&way[i - 1]);
            }
        }
    }

    float oldLength = 0.0f;
    float newLength = 0.0f;
    for (OldLink const& link : oldLinks)
    {
        TravelNodeRoute route = GetNodeRoute(link.from, link.to, nullptr);
        if (!route.isEmpty())
        {
            oldLength += link.from->getPosition()->getPathLength(link.path.GetPath());
            newLength += route.getTotalDistance();
        }
    }

    LOG_INFO("playerbots",
             ">> Check: {} steps on foot, {} too long, {} over a cliff. The ways between old neighbours: {:.0f}%.",
             steps, longSteps, cliffs, oldLength > 0.0f ? 100.0f * newLength / oldLength : 100.0f);
    if ((longSteps + cliffs) * 1000 > steps * MAX_PER_THOUSAND)
    {
        LOG_ERROR("playerbots",
                  "A bot cannot walk too many steps of the ways between travel nodes. Look for the mistake in the "
                  "generator, and do not use these links.");
    }
}

// Same order as cmangos TravelNodeMap::generatePaths: mark the mob areas first so the walk paths
// route around mob camps, then always remove the nodes and links that the new paths made useless.
void TravelNodeMap::generatePaths(std::unordered_set<TravelNode*> const& oldNodes, std::vector<OldLink> const& oldLinks)
{
    LOG_INFO("playerbots", "-Applying the marks for roads, steep ground and mobs");
    PrepareWalks(getNodes());

    LOG_INFO("playerbots", "-Calculating walkable paths");
    generateWalkPaths();

    LOG_INFO("playerbots", "-Removing useless nodes");
    removeLowNodes(oldNodes);

    LOG_INFO("playerbots", "-Removing useless paths");
    for (auto const& [mapId, ways] : walkWays)
    {
        RemoveUselessWalks(mapId);
    }

    hasToSave = true;
    removeUselessPaths();

    LOG_INFO("playerbots", "-Restoring the old links that are still needed");
    RestoreNeededLinks(oldLinks);

    LOG_INFO("playerbots", "-Shaping the paths that stay");
    ShapeWalks();
    walkWays.clear();
    CheckWalks(oldLinks);

    LOG_INFO("playerbots", "-Calculating path costs");
    calculatePathCosts();
    LOG_INFO("playerbots", "-Generating taxi paths");
    generateTaxiPaths();
    RemoveNodesWithoutLinks();
}

void TravelNodeMap::LoadMaps(std::vector<TravelNode*> const& mapNodes)
{
    // Path generation uses grids all over the map, also on another thread than the map thread. The
    // grids are created here first: a path that reaches a grid that is not created ends at its border.
    // Only the terrain, the vmap and the navmesh tile load; no creatures spawn.
    std::set<uint32> mapIds;
    for (TravelNode* node : mapNodes)
    {
        mapIds.insert(node->GetMapId());
    }

    for (uint32 mapId : mapIds)
    {
        Map* map = sMapMgr->CreateBaseMap(mapId);
        if (!map)
        {
            continue;
        }

        for (int32 gridX = 0; gridX < MAX_NUMBER_OF_GRIDS; ++gridX)
        {
            for (int32 gridY = 0; gridY < MAX_NUMBER_OF_GRIDS; ++gridY)
            {
                if (GridTerrainLoader::ExistMap(mapId, gridX, gridY) || HasNavMeshTile(mapId, gridX, gridY))
                {
                    map->EnsureGridCreated(GridCoord(gridX, gridY));
                }
            }
        }
    }

    LOG_INFO("playerbots", ">> Created the grids of {} maps for travel node generation.", mapIds.size());
}

bool TravelNodeMap::RequestGeneration()
{
    // One request is enough.
    ClearGenerationRequest();

    PlayerbotsDatabasePreparedStatement* stmt = PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_INS_RANDOM_BOTS);
    stmt->SetData(0, 0);
    stmt->SetData(1, 0);
    stmt->SetData(2, static_cast<uint32>(GameTime::GetGameTime().count()));
    stmt->SetData(3, 0);  // it does not expire
    stmt->SetData(4, GENERATION_REQUEST_EVENT);
    stmt->SetData(5, 1);
    stmt->SetData(6);  // no data
    PlayerbotsDatabase.DirectExecute(stmt);

    return HasGenerationRequest();
}

void TravelNodeMap::Init()
{
    // Route planning reads the grids of all maps from each map thread. That is safe only when the server
    // creates every grid at startup.
    if (!sWorld->getBoolConfig(CONFIG_PRELOAD_ALL_NON_INSTANCED_MAP_GRIDS))
    {
        LOG_ERROR("playerbots",
                  "PreloadAllNonInstancedMapGrids is off. Set it to 1 in worldserver.conf: the travel node "
                  "paths need all map grids at startup.");
    }

    InitTaxiGraph();

    LoadNodeStore();
    calcMapOffset();

    // The cross-map distances come from the map transfers. Without them each position on another map
    // is at the same large distance, and the route search has no direction.
    sTravelMgr.loadMapTransfers();

    // As in cmangos, nodes without links get them at the server start, but the links between the other nodes stay as
    // they are. cmangos cleans up all links then: on the stock nodes that removes one in ten. A full generation runs
    // only on request (.playerbots travel generatenode); in cmangos also for an empty table.
    if (TakeGenerationRequest())
    {
        LOG_INFO("playerbots",
                 "Full travel node generation: the manual nodes stay, the generated nodes follow the "
                 "game data, and the walk links are new.");

        std::vector<TravelNode*> const loadedNodes = getNodes();
        std::unordered_set<TravelNode*> oldNodes(loadedNodes.begin(), loadedNodes.end());

        OldLinks oldLinks = RemoveLinks();
        generating = true;
        generateNodes();
        RemoveDoubleNodes(oldNodes);
        RemoveStaleNodes(oldNodes, oldLinks);
        RestoreManualLinks(oldLinks.others);
        foundNodes.clear();
        // Again, with the new portals and ships (cmangos).
        sTravelMgr.loadMapTransfers();

        LoadMaps(getNodes());
        generatePaths(oldNodes, oldLinks.walks);
        generating = false;
        // As cmangos generateAll. Without this the result is saved only when a link was removed.
        hasToSave = true;
        // When the server stops before all is saved, its next start makes the links again.
        RequestGeneration();
        saveNodeStore();
        ClearGenerationRequest();
    }
    else if (hasToFullGen)
    {
        LOG_ERROR("playerbots",
                  "The travel node tables are empty: bots have no node routes. Use "
                  "'.playerbots travel generatenode' and restart the server.");
    }
    else if (hasToGen)
    {
        LinkNewNodes();
    }

    BotPathGenerator::EndTravelNodeGeneration();
    hasToGen = false;
    hasToFullGen = false;

    BuildZoneIndex();
    PrecomputeReachability();
}

void TravelNodeMap::printMap()
{
    if (!sPlayerbotAIConfig.HasLog("travelNodes.csv") && !sPlayerbotAIConfig.HasLog("travelPaths.csv"))
    {
        return;
    }

    printf("\r [Qgis] \r\x3D");
    fflush(stdout);

    sPlayerbotAIConfig.OpenLog("travelNodes.csv", "w");
    sPlayerbotAIConfig.OpenLog("travelPaths.csv", "w");

    std::vector<TravelNode*> anodes = getNodes();

    // uint32 nr = 0; //not used, line marked for removal.

    for (auto& node : anodes)
    {
        node->print(false);
    }
}

void TravelNodeMap::printNodeStore()
{
    std::string const nodeStore = "TravelNodeStore.h";

    if (!sPlayerbotAIConfig.HasLog(nodeStore))
    {
        return;
    }

    printf("\r [Map] \r\x3D");
    fflush(stdout);

    sPlayerbotAIConfig.OpenLog(nodeStore, "w");

    std::unordered_map<TravelNode*, uint32> saveNodes;

    std::vector<TravelNode*> anodes = getNodes();

    sPlayerbotAIConfig.Log(nodeStore, "#pragma once");
    sPlayerbotAIConfig.Log(nodeStore, "#include \"TravelMgr.h\"");
    sPlayerbotAIConfig.Log(nodeStore, "class TravelNodeStore");
    sPlayerbotAIConfig.Log(nodeStore, "    {");
    sPlayerbotAIConfig.Log(nodeStore, "    public:");
    sPlayerbotAIConfig.Log(nodeStore, "    static void loadNodes()");
    sPlayerbotAIConfig.Log(nodeStore, "    {");
    sPlayerbotAIConfig.Log(nodeStore, "        TravelNode** nodes = new TravelNode*[%zu];", anodes.size());

    for (uint32 i = 0; i < anodes.size(); i++)
    {
        TravelNode* node = anodes[i];

        std::ostringstream out;

        std::string name = node->getName();
        name.erase(remove(name.begin(), name.end(), '\"'), name.end());

        //        struct addNode {uint32 node; WorldPosition point; std::string const name; bool isPortal; bool
        //        isTransport; uint32 transportId; };
        out << std::fixed << std::setprecision(2) << "        addNodes.push_back(addNode{" << i << ",";
        out << "WorldPosition(" << node->GetMapId() << ", " << node->getX() << "f, " << node->getY() << "f, "
            << node->getZ() << "f, " << node->getO() << "f),";
        out << "\"" << name << "\"";
        if (node->isTransport())
        {
            out << "," << (node->isTransport() ? "true" : "false") << "," << node->getTransportId();
        }
        out << "});";

        /*
                out << std::fixed << std::setprecision(2) << "        nodes[" << i << "] =
           TravelNodeMap::instance().addNode(&WorldPosition(" << node->GetMapId() << "," << node->getX() << "f," <<
           node->getY()
           << "f," << node->getZ() << "f,"<< node->getO() <<"f), \""
                    << name << "\", " << (node->isImportant() ? "true" : "false") << ", true";
                if (node->isTransport())
                    out << "," << (node->isTransport() ? "true" : "false") << "," << node->getTransportId();

                out << ");";
                */
        sPlayerbotAIConfig.Log(nodeStore, "%s", out.str().c_str());

        saveNodes.insert(std::make_pair(node, i));
    }

    for (uint32 i = 0; i < anodes.size(); i++)
    {
        TravelNode* node = anodes[i];

        for (auto& Link : *node->getLinks())
        {
            std::ostringstream out;

            //        struct linkNode { uint32 node1; uint32 node2; float distance; float extraCost; bool isPortal; bool
            //        isTransport; uint32 maxLevelMob; uint32 maxLevelAlliance; uint32 maxLevelHorde; float
            //        swimDistance; };

            out << std::fixed << std::setprecision(2) << "        linkNodes3.push_back(linkNode3{" << i << ","
                << saveNodes.find(Link.first)->second << ",";
            out << Link.second->print() << "});";

            // out << std::fixed << std::setprecision(1) << "        nodes[" << i << "]->setPathTo(nodes[" <<
            // saveNodes.find(Link.first)->second << "],TravelNodePath("; out << Link.second->print() << "), true);";
            sPlayerbotAIConfig.Log(nodeStore, "%s", out.str().c_str());
        }
    }

    sPlayerbotAIConfig.Log(nodeStore, "    }");
    sPlayerbotAIConfig.Log(nodeStore, "};");

    printf("\r [Done] \r\x3D");
    fflush(stdout);
}

void TravelNodeMap::saveNodeStore()
{
    if (!hasToSave)
    {
        return;
    }

    hasToSave = false;

    std::vector<NodeLink> links;
    std::vector<TravelNode*> anodes = TravelNodeMap::instance().getNodes();

    // The old ones go and the new ones come in one transaction (SaveLinks). So nobody loses the nodes that they added,
    // also when the server stops right here.
    PlayerbotsDatabaseTransaction trans = PlayerbotsDatabase.BeginTransaction();
    trans->Append(PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_DEL_TRAVELNODE));
    trans->Append(PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_DEL_TRAVELNODE_LINK));
    trans->Append(PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_DEL_TRAVELNODE_PATH));
    for (uint32 i = 0; i < anodes.size(); i++)
    {
        TravelNode* node = anodes[i];
        node->SetId(i);
        trans->Append(GetInsertStatement(node));

        for (auto const& link : *node->getLinks())
        {
            links.emplace_back(node, link.first);
        }
    }

    SaveLinks(links, trans);
    LOG_INFO("playerbots", ">> Saved {} travelNodes.", anodes.size());
}

void TravelNodeMap::SaveLinks(std::vector<NodeLink> const& links, PlayerbotsDatabaseTransaction trans)
{
    for (auto const& [node, toNode] : links)
    {
        TravelNodePath* path = node->getPathTo(toNode);

        PlayerbotsDatabasePreparedStatement* stmt =
            PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_INS_TRAVELNODE_LINK);
        stmt->SetData(0, node->GetId());
        stmt->SetData(1, toNode->GetId());
        stmt->SetData(2, static_cast<uint8>(path->getPathType()));
        stmt->SetData(3, path->getPathObject());
        stmt->SetData(4, path->getDistance());
        stmt->SetData(5, path->getSwimDistance());
        stmt->SetData(6, path->getExtraCost());
        stmt->SetData(7, path->getCalculated());
        stmt->SetData(8, path->getMaxLevelCreature()[0]);
        stmt->SetData(9, path->getMaxLevelCreature()[1]);
        stmt->SetData(10, path->getMaxLevelCreature()[2]);
        trans->Append(stmt);
    }

    constexpr uint32 ROWS_PER_INSERT = 500;
    constexpr uint32 INSERTS_PER_COMMIT = 20;
    uint32 points = 0;
    uint32 rows = 0;
    uint32 inserts = 0;
    std::ostringstream sql;
    auto const appendInsert = [&]()
    {
        if (!rows)
        {
            return;
        }

        std::string statement = sql.str();
        statement.back() = ';';  // Replace trailing comma
        trans->Append(statement.c_str());
        sql.str("");
        rows = 0;
        ++inserts;
    };

    // The first transaction also has the points of the portals, rides and flights: a generation does not make all of
    // those again. The points of the walks are more than a million, too many for one transaction.
    for (bool const isWalk : {false, true})
    {
        for (auto const& [node, toNode] : links)
        {
            TravelNodePath* path = node->getPathTo(toNode);
            if ((path->getPathType() == TravelNodePathType::walk) != isWalk)
            {
                continue;
            }

            uint32 nr = 0;
            for (WorldPosition const& point : path->GetPath())
            {
                if (!rows)
                {
                    sql << "INSERT INTO `playerbots_travelnode_path` "
                           "(`node_id`,`to_node_id`,`nr`,`map_id`,`x`,`y`,`z`) VALUES ";
                }

                sql << std::fixed << std::setprecision(4) << "(" << node->GetId() << "," << toNode->GetId() << ","
                    << nr++ << "," << point.GetMapId() << "," << point.GetPositionX() << "," << point.GetPositionY()
                    << "," << point.GetPositionZ() << "),";
                ++points;

                if (++rows < ROWS_PER_INSERT)
                {
                    continue;
                }

                appendInsert();
                if (isWalk && inserts >= INSERTS_PER_COMMIT)
                {
                    PlayerbotsDatabase.DirectCommitTransaction(trans);
                    trans = PlayerbotsDatabase.BeginTransaction();
                    inserts = 0;
                }
            }
        }

        appendInsert();
        PlayerbotsDatabase.DirectCommitTransaction(trans);
        trans = PlayerbotsDatabase.BeginTransaction();
        inserts = 0;
    }

    LOG_INFO("playerbots", ">> Saved {} travelNode Paths, {} points.", links.size(), points);
}

void TravelNodeMap::LoadNodeStore()
{
    std::unordered_map<uint32, TravelNode*> saveNodes;

    {
        if (PreparedQueryResult result =
                PlayerbotsDatabase.Query(PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_SEL_TRAVELNODE)))
        {
            do
            {
                Field* fields = result->Fetch();

                TravelNode* node = addNode(WorldPosition(fields[2].Get<uint32>(), fields[3].Get<float>(),
                                                         fields[4].Get<float>(), fields[5].Get<float>()),
                                           fields[1].Get<std::string>(), true, false);

                node->SetId(fields[0].Get<uint32>());

                if (fields[6].Get<bool>())
                {
                    node->setLinked(true);
                }
                else
                {
                    hasToGen = true;
                }

                if (fields[7].Get<std::string>() == ORIGIN_MANUAL)
                {
                    node->SetManual();
                }

                saveNodes.insert(std::make_pair(fields[0].Get<uint32>(), node));

            } while (result->NextRow());

            LOG_INFO("playerbots", ">> Loaded {} travelNodes.", saveNodes.size());
        }
        else
        {
            hasToFullGen = true;
            LOG_ERROR("playerbots", ">> Error loading travelNodes.");
        }
    }

    {
        if (PreparedQueryResult result =
                PlayerbotsDatabase.Query(PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_SEL_TRAVELNODE_LINK)))
        {
            uint32 uncalculated = 0;
            do
            {
                Field* fields = result->Fetch();

                auto startIt = saveNodes.find(fields[0].Get<uint32>());
                auto endIt = saveNodes.find(fields[1].Get<uint32>());

                if (startIt == saveNodes.end() || endIt == saveNodes.end())
                {
                    continue;
                }

                TravelNode* startNode = startIt->second;
                TravelNode* endNode = endIt->second;

                startNode->setPathTo(
                    endNode,
                    TravelNodePath(fields[4].Get<float>(), fields[6].Get<float>(), fields[2].Get<uint8>(),
                                   fields[3].Get<uint32>(), fields[7].Get<bool>(),
                                   {fields[8].Get<uint8>(), fields[9].Get<uint8>(), fields[10].Get<uint8>()},
                                   fields[5].Get<float>()),
                    true);

                if (!fields[7].Get<bool>())
                {
                    ++uncalculated;
                }

            } while (result->NextRow());

            if (uncalculated)
            {
                LOG_WARN("playerbots",
                         "{} travel node links have no costs. Use '.playerbots travel generatenode' and "
                         "restart the server to make them new.",
                         uncalculated);
            }

            LOG_INFO("playerbots", ">> Loaded {} travelNode paths.", result->GetRowCount());
        }
        else
        {
            LOG_ERROR("playerbots", ">> Error loading travelNode links.");
        }
    }

    {
        if (PreparedQueryResult result =
                PlayerbotsDatabase.Query(PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_SEL_TRAVELNODE_PATH)))
        {
            do
            {
                Field* fields = result->Fetch();

                auto startIt = saveNodes.find(fields[0].Get<uint32>());
                auto endIt = saveNodes.find(fields[1].Get<uint32>());

                if (startIt == saveNodes.end() || endIt == saveNodes.end())
                {
                    continue;
                }

                TravelNode* startNode = startIt->second;
                TravelNode* endNode = endIt->second;

                if (!startNode->hasPathTo(endNode))
                {
                    continue;
                }

                TravelNodePath* path = startNode->getPathTo(endNode);

                std::vector<WorldPosition> ppath = path->GetPath();
                ppath.push_back(WorldPosition(fields[3].Get<uint32>(), fields[4].Get<float>(), fields[5].Get<float>(),
                                              fields[6].Get<float>()));

                path->setPath(ppath);

                if (path->getCalculated())
                {
                    path->setComplete(true);
                }

            } while (result->NextRow());

            LOG_INFO("playerbots", ">> Loaded {} travelNode paths points.", result->GetRowCount());
        }
        else
        {
            LOG_ERROR("playerbots", ">> Error loading travelNode paths.");
        }
    }

    RepairLoadedPaths();
}

// The stored link paths come from older exports. This function repairs their known defects in memory
// after each load. It does not mark the store for save.
void TravelNodeMap::RepairLoadedPaths()
{
    uint32 reversed = 0;
    uint32 extended = 0;
    uint32 trimmed = 0;
    uint32 misplaced = 0;
    uint32 lifts = 0;
    uint32 recosted = 0;
    uint32 deadTriggers = 0;

    for (TravelNode* node : nodes)
    {
        // A bot would stand in such a trigger without end, and a generation would take the link for a short way and
        // remove the walk links next to it.
        std::vector<TravelNode*> deadLinks;
        for (auto& [endNode, path] : *node->getPaths())
        {
            if (path.getPathType() == TravelNodePathType::portal && path.getPathObject() &&
                !HasTriggerTeleport(path.getPathObject()))
            {
                deadLinks.push_back(endNode);
            }
        }

        for (TravelNode* endNode : deadLinks)
        {
            node->removeLinkTo(endNode, true);
        }

        deadTriggers += deadLinks.size();

        WorldPosition const startPos = *node->getPosition();

        for (auto& [endNode, path] : *node->getPaths())
        {
            WorldPosition const endPos = *endNode->getPosition();
            std::vector<WorldPosition> points = path.GetPath();

            // In older exports many lifts have no points in one direction, and stay at the same stop in the other. The
            // path of the bot then has no ride or a wrong exit, and the bot walks into the shaft. A lift goes from stop
            // to stop, as in a new generation (generateElevatorNodes).
            if (path.getPathType() == TravelNodePathType::transport && path.getPathObject())
            {
                GameObjectTemplate const* goInfo = sObjectMgr->GetGameObjectTemplate(path.getPathObject());
                if (points.size() < 2 || (goInfo && goInfo->type == GAMEOBJECT_TYPE_TRANSPORT))
                {
                    points = {startPos, endPos};
                    path.setPath(points);
                    ++lifts;
                }
            }

            if (points.empty())
            {
                continue;
            }

            bool changed = false;

            switch (path.getPathType())
            {
                case TravelNodePathType::transport:
                    // cmangos load hotfix. Some transport paths are stored from the end node to the start
                    // node. The bot then waits for the transport at the wrong dock.
                    if (points.front() != startPos && points.back() != endPos && points.front() == endPos &&
                        points.back() == startPos)
                    {
                        std::reverse(points.begin(), points.end());
                        ++reversed;
                        changed = true;
                    }
                    break;
                case TravelNodePathType::flightPath:
                    // cmangos load hotfix. A taxi path starts near the flight master, not on it. The bot
                    // starts the flight only when it is in interaction range of the first point.
                    if (points.front() != startPos && points.back() != endPos)
                    {
                        points.insert(points.begin(), startPos);
                        points.push_back(endPos);
                        ++extended;
                        changed = true;
                    }
                    break;
                case TravelNodePathType::walk:
                    // A stored path that does not start at its node or does not end at the other node
                    // belongs to other node positions (an import of nodes from another graph). The route
                    // must not follow it: mark the link incomplete, so that the bot paths that leg live
                    // (TravelNodeRoute::buildPath).
                    if (points.front().sqDistance(startPos) > TravelPath::MAX_HOP_SQ ||
                        points.back().sqDistance(endPos) > TravelPath::MAX_HOP_SQ)
                    {
                        path.setComplete(false);
                        ++misplaced;
                        break;
                    }

                    // A node position can be off the navmesh, for example above the ground. The stored path
                    // then jumps from the node to its first navmesh point. Remove the node position, so the
                    // bot is not sent to a point that it cannot reach.
                    if (points.size() > 2 && points[0].sqDistance(points[1]) > TravelPath::MAX_HOP_SQ)
                    {
                        points.erase(points.begin());
                        ++trimmed;
                        changed = true;
                    }

                    if (points.size() > 2 &&
                        points[points.size() - 2].sqDistance(points.back()) > TravelPath::MAX_HOP_SQ)
                    {
                        points.pop_back();
                        ++trimmed;
                        changed = true;
                    }
                    break;
                default:
                    break;
            }

            if (changed)
            {
                path.setPath(points);
            }

            if (RepairRideCost(path))
            {
                ++recosted;
            }
        }
    }

    LOG_INFO("playerbots",
             ">> Repaired travelNode paths: {} transport paths reversed, {} flight paths extended, {} walk path ends "
             "trimmed, {} walk paths away from their nodes pathed live, {} lifts from stop to stop, {} flights and "
             "rides with a new length and time, {} links through a trigger without a teleport removed.",
             reversed, extended, trimmed, misplaced, lifts, recosted, deadTriggers);
}

void TravelNodeMap::calcMapOffset()
{
    mapOffsets.push_back(std::make_pair(0, WorldPosition(0, 0, 0, 0, 0)));
    mapOffsets.push_back(std::make_pair(1, WorldPosition(1, -3680.0, 13670.0, 0, 0)));
    mapOffsets.push_back(std::make_pair(530, WorldPosition(530, 15000.0, -20000.0, 0, 0)));
    mapOffsets.push_back(std::make_pair(571, WorldPosition(571, 10000.0, 5000.0, 0, 0)));

    std::vector<uint32> mapIds;

    for (auto& node : nodes)
    {
        if (!node->getPosition()->isOverworld())
        {
            if (std::find(mapIds.begin(), mapIds.end(), node->GetMapId()) == mapIds.end())
            {
                mapIds.push_back(node->GetMapId());
            }
        }
    }

    std::sort(mapIds.begin(), mapIds.end());

    std::vector<WorldPosition> min, max;

    for (auto& mapId : mapIds)
    {
        bool doPush = true;
        for (auto& node : nodes)
        {
            if (node->GetMapId() != mapId)
            {
                continue;
            }

            if (doPush)
            {
                min.push_back(*node->getPosition());
                max.push_back(*node->getPosition());
                doPush = false;
            }
            else
            {
                min.back().setX(std::min(min.back().GetPositionX(), node->getX()));
                min.back().setY(std::min(min.back().GetPositionY(), node->getY()));
                max.back().setX(std::max(max.back().GetPositionX(), node->getX()));
                max.back().setY(std::max(max.back().GetPositionY(), node->getY()));
            }
        }
    }

    WorldPosition curPos = WorldPosition(0, -13000, -13000, 0, 0);
    WorldPosition endPos = WorldPosition(0, 3000, -13000, 0, 0);

    uint32 i = 0;
    float maxY = 0;
    //+X -> -Y
    for (auto& mapId : mapIds)
    {
        mapOffsets.push_back(std::make_pair(mapId, WorldPosition(mapId, curPos.GetPositionX() - min[i].GetPositionX(),
                                                                 curPos.GetPositionY() - max[i].GetPositionY(), 0, 0)));

        maxY = std::max(maxY, (max[i].GetPositionY() - min[i].GetPositionY() + 500));
        curPos.setX(curPos.GetPositionX() + (max[i].GetPositionX() - min[i].GetPositionX() + 500));

        if (curPos.GetPositionX() > endPos.GetPositionX())
        {
            curPos.setY(curPos.GetPositionY() - maxY);
            curPos.setX(-13000);
        }

        i++;
    }
}

WorldPosition TravelNodeMap::getMapOffset(uint32 mapId)
{
    for (auto& offset : mapOffsets)
    {
        if (offset.first == mapId)
        {
            return offset.second;
        }
    }

    return WorldPosition(mapId, 0, 0, 0, 0);
}

// TravelNodeMap taxi graph (BFS-based flight path lookup)
void TravelNodeMap::InitTaxiGraph()
{
    BuildTaxiGraph();
    ComputeAllPaths();
}

std::vector<uint32> TravelNodeMap::FindTaxiPath(uint32 fromNode, uint32 toNode)
{
    if (fromNode == toNode)
    {
        return {};
    }

    TaxiNodesEntry const* startNode = sTaxiNodesStore.LookupEntry(fromNode);
    TaxiNodesEntry const* endNode = sTaxiNodesStore.LookupEntry(toNode);

    if (!startNode || !endNode)
    {
        return {};
    }

    auto cacheItr = m_taxiPathCache.find(fromNode);
    if (cacheItr == m_taxiPathCache.end())
    {
        return {};
    }

    auto toNodeItr = cacheItr->second.find(toNode);
    if (toNodeItr == cacheItr->second.end())
    {
        return {};
    }

    return toNodeItr->second;
}

void TravelNodeMap::BuildTaxiGraph()
{
    m_taxiGraph.clear();
    std::unordered_map<uint32, std::unordered_set<uint32>> tempGraph;
    for (uint32 i = 0; i < sTaxiPathStore.GetNumRows(); ++i)
    {
        TaxiPathEntry const* path = sTaxiPathStore.LookupEntry(i);
        if (!path)
        {
            continue;
        }

        if (path->to == 0 || path->to == uint32(-1))
        {
            continue;
        }

        tempGraph[path->from].insert(path->to);
    }
    for (auto const& [node, neighbors] : tempGraph)
    {
        m_taxiGraph[node] = std::vector<uint32>(neighbors.begin(), neighbors.end());
    }
}

void TravelNodeMap::ComputeAllPaths()
{
    std::set<uint32> allNodes;
    for (auto const& [source, neighbors] : m_taxiGraph)
    {
        allNodes.insert(source);
        allNodes.insert(neighbors.begin(), neighbors.end());
    }

    for (uint32 source : allNodes)
    {
        auto parentMap = BFS(source);

        for (uint32 target : allNodes)
        {
            if (source == target)
            {
                continue;
            }

            auto path = BuildPath(source, target, parentMap);
            if (!path.empty())
            {
                m_taxiPathCache[source][target] = path;
            }
        }
    }
}

std::unordered_map<uint32, uint32> TravelNodeMap::BFS(uint32 fromNode)
{
    std::queue<uint32> workQueue;
    std::unordered_set<uint32> visited;
    std::unordered_map<uint32, uint32> parentMap;

    workQueue.push(fromNode);
    visited.insert(fromNode);
    parentMap[fromNode] = 0;

    while (!workQueue.empty())
    {
        uint32 current = workQueue.front();
        workQueue.pop();

        auto graphItr = m_taxiGraph.find(current);
        if (graphItr == m_taxiGraph.end())
        {
            continue;
        }

        for (uint32 next : graphItr->second)
        {
            if (visited.count(next))
            {
                continue;
            }

            visited.insert(next);
            parentMap[next] = current;
            workQueue.push(next);
        }
    }
    return parentMap;
}

std::vector<uint32> TravelNodeMap::BuildPath(uint32 fromNode, uint32 toNode,
                                             std::unordered_map<uint32, uint32> const& parentMap)
{
    if (!parentMap.count(toNode))
    {
        return {};  // unreachable
    }

    std::vector<uint32> path;
    uint32 current = toNode;
    while (current != fromNode)
    {
        path.push_back(current);
        auto it = parentMap.find(current);
        if (it == parentMap.end() || it->second == 0)
        {
            break;
        }
        current = it->second;
    }

    path.push_back(fromNode);
    std::reverse(path.begin(), path.end());
    return path;
}

void TravelNodeMap::BuildZoneIndex()
{
    m_zoneIndex.clear();
    m_mapIndex.clear();

    for (auto* node : nodes)
    {
        if (node)
        {
            AddToZoneIndex(node);
        }
    }
}

void TravelNodeMap::AddToZoneIndex(TravelNode* node)
{
    WorldPosition* pos = node->getPosition();
    m_mapIndex[pos->GetMapId()].push_back(node);

    uint32 zoneId = sMapMgr->GetZoneId(PHASEMASK_NORMAL, *pos);
    if (zoneId)
    {
        m_zoneIndex[zoneId].push_back(node);
    }
}

std::vector<TravelNode*> const& TravelNodeMap::GetNodesInZone(uint32 zoneId) const
{
    static std::vector<TravelNode*> const empty;
    auto it = m_zoneIndex.find(zoneId);
    if (it == m_zoneIndex.end())
    {
        return empty;
    }
    return it->second;
}

void TravelNodeMap::PrecomputeReachability()
{
    // Links are one-directional, so a BFS over outgoing links with one
    // global visited set is order-dependent: a node whose only edge
    // into the already-visited part of the graph is one-way gets
    // stranded in a singleton component, and hasRouteTo then rejects
    // genuinely routable pairs — route selection falls back to raw
    // probes that walk into terrain the graph would route around.
    // Compute components over the UNDIRECTED edge closure instead:
    // false negatives disappear; the occasional false positive (a
    // one-way-unreachable pair marked routable) is harmless because
    // the A* itself is the ground truth and returns empty for it.
    std::unordered_map<TravelNode*, std::vector<TravelNode*>> reverseLinks;
    for (auto* node : nodes)
    {
        if (!node)
        {
            continue;
        }
        for (auto const& link : *node->getLinks())
        {
            if (link.first)
            {
                reverseLinks[link.first].push_back(node);
            }
        }
    }

    std::unordered_set<TravelNode*> visited;
    std::vector<std::vector<TravelNode*>> components;

    for (auto* node : nodes)
    {
        if (!node || visited.count(node))
        {
            continue;
        }

        // BFS from this node, expanding along both edge directions.
        std::vector<TravelNode*> component;
        std::queue<TravelNode*> q;
        q.push(node);
        visited.insert(node);

        while (!q.empty())
        {
            TravelNode* current = q.front();
            q.pop();
            component.push_back(current);

            for (auto const& link : *current->getLinks())
            {
                TravelNode* neighbor = link.first;
                if (neighbor && !visited.count(neighbor))
                {
                    visited.insert(neighbor);
                    q.push(neighbor);
                }
            }

            auto revItr = reverseLinks.find(current);
            if (revItr != reverseLinks.end())
            {
                for (TravelNode* neighbor : revItr->second)
                {
                    if (neighbor && !visited.count(neighbor))
                    {
                        visited.insert(neighbor);
                        q.push(neighbor);
                    }
                }
            }
        }

        components.push_back(std::move(component));
    }

    // Every node in a component can reach every other node in the same component. A number for each component is
    // enough: a list of all reachable nodes for each node had more than 19 million entries.
    uint32 group = 0;
    for (auto const& comp : components)
    {
        ++group;
        for (auto* node : comp)
        {
            node->clearRoutes();
            node->SetRouteGroup(group);
        }
    }
}
