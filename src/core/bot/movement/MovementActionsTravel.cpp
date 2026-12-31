/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

// The long trips of MovementAction: the route over the travel nodes, flights, ships, lifts and portals, and flying on
// the own mount. MovementActions.cpp has the short moves.

#include "MovementActions.h"
#include "BotEventCounter.h"
#include "BotMovementFlags.h"
#include "BotPathGenerator.h"
#include "DBCStores.h"
#include "Event.h"
#include "FlightPath.h"
#include "GameObject.h"
#include "GridDefines.h"
#include "Group.h"
#include "LastMovementValue.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "MoveSpline.h"
#include "NewRpgHelpers.h"
#include "ObjectDefines.h"
#include "ObjectGuid.h"
#include "PathGenerator.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "Position.h"
#include "SharedDefines.h"
#include "Timer.h"
#include "Transport.h"
#include "TransportMgr.h"
#include "TravelNode.h"
#include "Unit.h"
#include "Vehicle.h"
#include "WithinAreaTrigger.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "G3D/Vector3.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace
{
// A path that ends nearer than NO_PROGRESS_DISTANCE to the bot does not move it. This is a failure
// only when the trip is longer than NO_PROGRESS_MIN_TRIP.
constexpr float NO_PROGRESS_DISTANCE = 1.0f;
constexpr float NO_PROGRESS_MIN_TRIP = 2.0f;

// A navmesh path for a short trip that ends farther than this from the destination did not arrive; the
// node route is tried (the accept distance of the probe in TravelNodeMap::getFullPath).
constexpr float DIRECT_PATH_REACH_DISTANCE = 10.0f;

// DispatchMovement checks this many points of the clipped path: the end, then halfway back, and so on.
constexpr uint32 DISPATCH_PROBE_ATTEMPTS = 4;

// A search across a gap in the path arrives when it ends this near to the point on the other side.
constexpr float GAP_ARRIVE_DISTANCE = 5.0f;
// As TravelNodeMap::getFullPath (PARTIAL_PATH_MIN_GAIN).
constexpr float MIN_PARTIAL_GAIN = 10.0f;

// A bot that leaves a lift goes at least this far from the middle of it.
constexpr float LIFT_LEAVE_RANGE = 10.0f;

// A bot that waits at a dock checks again after this time.
constexpr uint32 TRANSPORT_WAIT_CHECK_MS = 1 * IN_MILLISECONDS;

// The spell of the hearthstone, the entry of a teleport leg (NODE_TELEPORT) of a route.
constexpr uint32 SPELL_HEARTHSTONE = 8690;

// A creature to click for a flight (UseTaxi) is searched in this range around the bot.
constexpr float SPELL_CLICK_SEARCH_RANGE = INTERACTION_DISTANCE * 3;

/// True when a transport with this entry is at the stop: within interaction distance in 2D, the boarding
/// test of cmangos MovementAction::UseTransport.
bool IsTransportAtStop(uint32 entry, WorldPosition stop)
{
    for (Transport* transport : stop.getTransports(entry))
    {
        if (transport->GetMapId() == stop.GetMapId() &&
            stop.sqDistance2d(WorldPosition(transport)) < INTERACTION_DISTANCE * INTERACTION_DISTANCE)
        {
            return true;
        }
    }

    return false;
}

using PathPointIterator = std::vector<PathNodePoint>::const_iterator;

/// Where a bot gets off a transport that stands at `stop`: the first point of its way that is not on the platform of a
/// lift. The height does not count, because the platform moves up and down. A ship has its dock on land, so there the
/// first point is good. The way over another transport is skipped, a flight or a portal is not.
PathPointIterator FindTransportExit(PathPointIterator point, PathPointIterator end, WorldPosition const& stop,
                                    GameObjectTemplate const* transport)
{
    float size = 0.0f;
    if (transport && transport->type == GAMEOBJECT_TYPE_TRANSPORT)
    {
        size = LIFT_LEAVE_RANGE;
        if (GameObjectDisplayInfoEntry const* model = sGameObjectDisplayInfoStore.LookupEntry(transport->displayId))
        {
            float const sizeX = std::max(std::fabs(model->minX), std::fabs(model->maxX));
            float const sizeY = std::max(std::fabs(model->minY), std::fabs(model->maxY));
            size = std::max(size, std::hypot(sizeX, sizeY) * transport->size);
        }
    }

    PathPointIterator exitPoint = end;
    for (; point != end; ++point)
    {
        if (point->type == PathNodeType::NODE_TRANSPORT)
        {
            continue;
        }

        if (!point->isWalkable() && exitPoint != end)
        {
            break;
        }

        exitPoint = point;
        if (!point->isWalkable() || point->point.GetMapId() != stop.GetMapId() ||
            point->point.GetExactDist2d(&stop) > size)
        {
            break;
        }
    }

    return exitPoint;
}

/// Conform a teleport destination's Z to the live ground when resolvable, and
/// REJECT an unresolved / out-of-bounds Z before it reaches Player::TeleportTo. A
/// baked travel-node position can carry Z = VMAP_INVALID_HEIGHT_VALUE (-200000),
/// which UpdateAllowedPositionZ cannot re-resolve; teleporting to it makes the
/// core log "invalid coordinates". Returns false (caller skips the teleport this
/// tick and re-paths) when the Z cannot be made valid.
/// With `savesPet`, a pet that would be far behind goes into the database and comes out again, as for a player.
bool SafeBotTeleport(Player* bot, WorldPosition dst, float orientation, bool savesPet = true)
{
    float z = dst.GetPositionZ();
    // UpdateAllowedPositionZ reads the ground of the map the bot is on now. For another map keep the
    // stored Z, as cmangos does.
    if (dst.GetMapId() == bot->GetMapId())
    {
        bot->UpdateAllowedPositionZ(dst.GetPositionX(), dst.GetPositionY(), z);
    }
    if (z <= -2000.0f || !Acore::IsValidMapCoord(dst.GetPositionX(), dst.GetPositionY(), z))
    {
        return false;
    }

    // As in cmangos, the pet goes along when it would be more than 50 yards behind. The core takes it along only when
    // it would be out of sight, so at a lift the pet followed its owner through the air.
    uint32 options = 0;
    Pet* pet = bot->GetPet();
    bool const isPetFar = pet && !pet->IsWithinDist3d(dst.GetPositionX(), dst.GetPositionY(), z, 50.0f);
    if (isPetFar)
    {
        options |= savesPet ? TELE_TO_WITH_PET : TELE_TO_NOT_UNSUMMON_PET;
    }

    if (!bot->TeleportTo(dst.GetMapId(), dst.GetPositionX(), dst.GetPositionY(), z, orientation, options))
    {
        return false;
    }

    if (isPetFar && !savesPet)
    {
        pet->NearTeleportTo(dst.GetPositionX(), dst.GetPositionY(), z, orientation);
    }

    return true;
}

/// One line for each ship, lift, portal, flight and teleport spell that a bot uses on its way.
void LogTravel(Player* bot, BotEvent event, char const* kind, std::string const& name, uint32 toMapId)
{
    sBotEventCounter.Add(bot, event);
    LOG_DEBUG("playerbots", "[Travel] {} takes {} \"{}\": map {} to {}", bot->GetName(), kind, name, bot->GetMapId(),
              toMapId);
}
}  // namespace

bool MovementAction::UseTaxi(PlayerbotAI* botAI, uint32 entry, bool needNpc)
{
    Player* bot = botAI->GetBot();
    AiObjectContext* context = botAI->GetAiObjectContext();  // for AI_VALUE("nearest npcs")

    TaxiPathEntry const* tEntry = sTaxiPathStore.LookupEntry(entry);

    if (!tEntry)
    {
        bot->CleanupAfterTaxiFlight();
        // Unit::Dismount clears only the mount display; the mount aura must go too.
        bot->RemoveAurasByType(SPELL_AURA_MOUNTED);

        // cmangos: without a taxi path the entry is a creature to click, such as the gryphons between
        // Acherus and the Scarlet Enclave. The spell click checks its own conditions. It reports
        // success when it tried a spell, so check that the flight really starts.
        Creature* clickee = bot->FindNearestCreature(entry, SPELL_CLICK_SEARCH_RANGE);
        if (!clickee)
        {
            return false;
        }

        // See PlayerbotAI::StartTaxi.
        bot->GetMotionMaster()->Clear();
        if (!clickee->HandleSpellClick(bot))
        {
            return false;
        }

        return bot->IsInFlight() || bot->HasUnitState(UNIT_STATE_CASTING);
    }

    Creature* unit = nullptr;

    if (needNpc)
    {
        GuidVector npcs = AI_VALUE(GuidVector, "nearest npcs");
        for (auto i = npcs.begin(); i != npcs.end(); ++i)
        {
            unit = bot->GetNPCIfCanInteractWith(*i, UNIT_NPC_FLAG_FLIGHTMASTER);
            if (unit)
            {
                break;
            }
        }

        if (!unit)
        {
            return false;
        }

        if (unit && !bot->m_taxi.IsTaximaskNodeKnown(tEntry->from))
        {
            bot->GetSession()->SendLearnNewTaxiNode(unit);
            unit->SetFacingTo(unit->GetAngle(bot));
        }
    }

    bot->CleanupAfterTaxiFlight();

    // A shapeshift form blocks the taxi; Unit::Dismount clears only the mount display, so the mount aura
    // must go too.
    botAI->RemoveShapeshift();
    bot->RemoveAurasByType(SPELL_AURA_MOUNTED);

    bool goTaxi = botAI->StartTaxi({tEntry->from, tEntry->to}, unit, 1);

    if (goTaxi)
    {
        LogTravel(bot, BotEvent::FLIGHT_MASTER, "flight", unit->GetName(), bot->GetMapId());
    }

    return goTaxi;
}

/// On the last yards of a flight, straight down to the place that it chose.
static bool IsLanding(Player const* bot, WorldPosition const& landing)
{
    if (bot->movespline->Finalized() || landing.GetMapId() != bot->GetMapId() ||
        bot->GetExactDist2d(&landing) > FlightPath::STEP)
    {
        return false;
    }

    G3D::Vector3 const end = bot->movespline->FinalDestination();
    return landing.GetExactDist(end.x, end.y, end.z) < NO_PROGRESS_DISTANCE;
}

// Port of cmangos FlyDirect: a bot on a flying mount flies to a far destination (FlightPath has the differences).
bool MovementAction::FlyDirect(WorldPosition const& startPosition, WorldPosition const& endPosition,
                               TravelPath lastPath, bool noWayOnFoot)
{
    NewRpgInfo& info = botAI->rpgInfo;
    info.lastFlight = "no flying mount";
    if (!bot->IsFreeFlying() || bot->InBattleground())
    {
        return false;
    }

    WorldPosition startPos = startPosition;
    // On its way down the bot can pass the edge of a roof or a tree. It took that for the ground, and walked on there.
    if (IsLanding(bot, info.flightLanding))
    {
        info.lastFlight = "yes";
        WaitForReach(startPos.distance(info.flightLanding));
        return true;
    }

    bool const airborne = botAI->IsAirborne(BotMovementFlags::LANDED_HEIGHT);
    bool const isFar = noWayOnFoot || startPos.GetMapId() != endPosition.GetMapId() ||
                       startPos.distance(endPosition) > sPlayerbotAIConfig.ReactDistance;

    if (!airborne)
    {
        // Not worth the start.
        info.lastFlight = "short way";
        if (!isFar)
        {
            return false;
        }

        // JourneyTo teleports a paused bot along its way. Without a way it has to fly, and in the air it is active.
        info.lastFlight = "paused";
        if (!noWayOnFoot && !botAI->AllowActivity(DETAILED_MOVE_ACTIVITY, true))
        {
            return false;
        }

        info.lastFlight = "not under the open sky";
        if (!FlightPath::IsUnderOpenSky(bot, startPos))
        {
            return false;
        }
    }

    WorldPosition landing;
    bool const isSameGoal = info.flightGoal.GetMapId() == endPosition.GetMapId() &&
                            info.flightGoal.GetExactDist(&endPosition) < NewRpgInfo::MOVE_FAR_SAME_DEST_RANGE;
    if (FlightPath::FindLanding(bot, startPos, endPosition, lastPath, landing))
    {
        if (!isSameGoal)
        {
            info.flightSide = 0.0f;
        }

        info.flightGoal = endPosition;
        info.flightLanding = landing;
    }
    else if (airborne && isSameGoal)
    {
        landing = info.flightLanding;
    }
    else
    {
        info.lastFlight = "no landing place";
        if (!airborne)
        {
            return false;
        }

        // No place to fly to: down, and on foot from there.
        return botAI->LandMount();
    }

    info.lastFlight = "yes";

    // The way from the landing place to a destination in a cave or a house. The bot is there already.
    float const distance = startPos.GetExactDist2d(&landing);
    if (!airborne && distance < (noWayOnFoot ? FlightPath::STEP : sPlayerbotAIConfig.ReactDistance))
    {
        return false;
    }

    // The bot is there, but that is still in the air, for example at a creature that flies.
    if (startPos.distance(landing) < NO_PROGRESS_DISTANCE)
    {
        return botAI->LandMount();
    }

    FlightPath const path(bot, startPos, landing, info.flightSide);

    // No way around: go on foot.
    if (!airborne && !path.IsAllowed())
    {
        info.lastFlight = "through a no-fly zone";
        return false;
    }

    BotMovementFlags::TakeOff(bot);
    if (!bot->IsStandState())
    {
        bot->SetStandState(UNIT_STAND_STATE_STAND);
    }

    Movement::PointsArray points = path.GetPoints();
    MotionMaster* motionMaster = bot->GetMotionMaster();
    motionMaster->Clear();
    motionMaster->MoveSplinePath(&points, FORCED_MOVEMENT_FLY);

    sBotEventCounter.Add(bot, BotEvent::FLIGHT_ON_MOUNT);
    LOG_DEBUG("playerbots",
              "[Travel] {} flies {:.0f} of {:.0f} yards from ({:.0f},{:.0f},{:.0f}) to "
              "({:.0f},{:.0f},{:.0f}) map {}{}",
              bot->GetName(), path.GetGroundLength(), distance, startPos.GetPositionX(), startPos.GetPositionY(),
              startPos.GetPositionZ(), landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ(),
              bot->GetMapId(), path.IsLanding() ? ", lands" : "");
    EmitDebugMove("Fly", path.IsLanding() ? "land" : "fly", landing.GetPositionX(), landing.GetPositionY(),
                  landing.GetPositionZ());

    // WaitForReach counts with the speed on the ground.
    WaitForReach(path.GetLength() * bot->GetSpeed(MOVE_RUN) / std::max(1.0f, bot->GetSpeed(MOVE_FLIGHT)));
    return true;
}

Unit* MovementAction::GetMover(Player* bot)
{
    // Resolve the controlling unit: the bot, or the vehicle it controls.
    if (Vehicle* botVehicle = bot->GetVehicle())
    {
        if (Unit* vehicle = botVehicle->GetBase())
        {
            VehicleSeatEntry const* seat = botVehicle->GetSeatForPassenger(bot);
            if (!seat || !seat->CanControl())
            {
                return bot;
            }
            return vehicle;
        }
    }
    return bot;
}

TravelPath MovementAction::ResolveMovePath(WorldPosition const& startPosition, WorldPosition const& endPosition,
                                           Unit* mover, LastMovement& lastMove)
{
    // Non-const working copies: distance()/getPathTo() are non-const in the
    // target's WorldPosition.
    WorldPosition startPos = startPosition;
    WorldPosition endPos = endPosition;

    float totalDistance = startPos.distance(endPos);
    float maxDistChange = totalDistance * 0.1f;

    // Last long path still leads to roughly the same destination — reuse it.
    if (!lastMove.lastPath.empty() && lastMove.lastPath.getBack().distance(endPos) < maxDistChange)
    {
        // Make reuse visible: without this line the debug log shows only
        // MoveFar+Dispatch pairs and a stale path being re-ridden is
        // indistinguishable from a fresh resolution.
        EmitDebugMove("Resolve", "reuse", lastMove.lastPath.getBack().GetPositionX(),
                      lastMove.lastPath.getBack().GetPositionY(), lastMove.lastPath.getBack().GetPositionZ());
        return lastMove.lastPath;
    }

    bool needsLongPath = false;

    if (startPos.GetMapId() != endPos.GetMapId())
    {
        needsLongPath = true;
    }
    // As in cmangos: above the sight distance.
    else if (totalDistance > sPlayerbotAIConfig.SightDistance)
    {
        needsLongPath = true;
    }
    // Acherus: The Ebon Hold (DK start, map 609) is a floating citadel; large
    // vertical moves cross elevator/platform Z-stratification that navmesh-only
    // pathing cannot resolve, so force the node graph there.
    else if (startPos.GetMapId() == 609 && std::fabs(startPos.GetPositionZ() - endPos.GetPositionZ()) > 20.0f)
    {
        needsLongPath = true;
    }

    TravelPath outMovePath;
    bool const usesNodes = needsLongPath && sTravelNodeMap.HasNodes() && !bot->InBattleground();

    // The rest of a way that something interrupted (LastMovement::KeepTrip). It is used one time: a way that fails is
    // not tried again. A ghost leaves it for the time after its corpse run.
    bool const hasTrip = bot->IsAlive() && !bot->InBattleground() && lastMove.IsTripTo(endPos, maxDistChange);
    auto const rejoinTrip = [&]
    {
        if (!hasTrip || !lastMove.tripPath.Rejoin(startPos, bot))
        {
            return false;
        }

        outMovePath = std::exchange(lastMove.tripPath, TravelPath());
        EmitDebugMove("Resolve", "rejoin", outMovePath.getFront().GetPositionX(), outMovePath.getFront().GetPositionY(),
                      outMovePath.getFront().GetPositionZ());
        return true;
    };

    if (usesNodes && rejoinTrip())
    {
        return outMovePath;
    }

    // The trip can go on after this one, for example to a quest giver on the way. The way to a corpse is not worth it.
    if (bot->IsAlive() && !hasTrip)
    {
        lastMove.KeepTrip(startPos);
    }

    if (usesNodes)
    {
        NewRpgInfo& info = botAI->rpgInfo;
        bool const prefersFlight = info.prefersFlight && endPos.GetMapId() == info.moveFarPos.GetMapId() &&
                                   endPos.distance(info.moveFarPos) <= NewRpgInfo::MOVE_FAR_SAME_DEST_RANGE;
        outMovePath = sTravelNodeMap.getFullPath(startPos, endPos, bot, prefersFlight);  // Pathfind using nodes.
        if (prefersFlight)
        {
            // The walk is faster, or the flight is behind the bot: do not look for one again on this trip.
            info.prefersFlight = outMovePath.UsesFlight();
            LOG_DEBUG("playerbots", "[Travel] {} looks for a flight for {:.0f} yards on map {}: {}", bot->GetName(),
                      totalDistance, startPos.GetMapId(), info.prefersFlight ? "found" : "walks");
        }

        // Diagnostic: with `debug move` on, say whether the graph
        // produced a route that actually reaches the destination or
        // we're following a raw partial probe (missing coverage /
        // failed route selection) — the difference between "walks the
        // node path" and "walks into a mountain" is invisible in-game.
        // On failure, append getRoute's per-stage fail counters.
        if (!outMovePath.empty())
        {
            float const endGap = outMovePath.getBack().distance(endPos);
            bool const reached = endGap < totalDistance * 0.1f;
            char const* const route = outMovePath.UsesNodes() ? "node-route" : "navmesh-route";
            EmitDebugMove("Resolve", reached ? route : "partial-fallback", outMovePath.getBack().GetPositionX(),
                          outMovePath.getBack().GetPositionY(), outMovePath.getBack().GetPositionZ(),
                          reached ? nullptr : TravelNodeMap::GetLastRouteFailReason().c_str());
        }
        else
        {
            EmitDebugMove("Resolve", "no-route", endPos.GetPositionX(), endPos.GetPositionY(), endPos.GetPositionZ(),
                          TravelNodeMap::GetLastRouteFailReason().c_str());
        }
    }
    else
    {
        std::vector<WorldPosition> path = startPos.getPathTo(endPos, bot);  // Navmesh pathfinding only.
        outMovePath.addPath(path);

        // Short trips had no resolution logging at all — failures under
        // the node threshold were invisible in the debug stream.
        if (!outMovePath.empty())
        {
            float const endGap = outMovePath.getBack().distance(endPos);
            EmitDebugMove("Resolve", "direct", outMovePath.getBack().GetPositionX(),
                          outMovePath.getBack().GetPositionY(), outMovePath.getBack().GetPositionZ(),
                          endGap > 5.0f ? "short (did not arrive)" : nullptr);
        }
        else
        {
            EmitDebugMove("Resolve", "direct-none", endPos.GetPositionX(), endPos.GetPositionY(),
                          endPos.GetPositionZ());
        }

        bool const directReached =
            !outMovePath.empty() && outMovePath.getBack().distance(endPos) <= DIRECT_PATH_REACH_DISTANCE;
        // The way into a mine below the bot is long, and no direct path finds it.
        if (!directReached && rejoinTrip())
        {
            return outMovePath;
        }
    }

    // A "path" that goes nowhere is no path. Pathfinding failure returns
    // its seed point(s) — getPathFromPath yields the start on zero
    // progress — and dispatching that produces an endless stream of
    // zero-length splines: the bot hovers/jitters in place and no
    // recovery ever fires because the path is technically non-empty.
    // Treat no-progress results as EMPTY so JourneyTo's recovery path
    // (unstick / no-path / caller fallbacks) runs instead.
    if (!outMovePath.empty())
    {
        bool const noProgress =
            outMovePath.getPointPath().size() < 2 ||
            (startPos.distance(outMovePath.getBack()) < NO_PROGRESS_DISTANCE && totalDistance > NO_PROGRESS_MIN_TRIP);
        if (noProgress)
        {
            outMovePath.clear();
        }
    }

    if (!lastMove.lastPath.empty() && !outMovePath.empty() &&
        lastMove.lastPath.getBack().distance(endPos) <= outMovePath.getBack().distance(endPos))
    {
        outMovePath = lastMove.lastPath;
    }

    // As in cmangos: without a path the destination itself is the path when it is near. JourneyTo tries to walk
    // there, and fails when that is not possible. To a far destination or another map there is no path: the bot
    // stops, and JourneyTo fails at once, so the caller counts it and chooses something else. cmangos draws the line
    // at 3 times the sight distance. Here it is ReactDistance, because makeShortCut drops a point beyond that, and
    // JourneyTo would then report success for a bot that stands still.
    if (outMovePath.empty())
    {
        if (startPosition.GetMapId() != endPosition.GetMapId() ||
            (!bot->InBattleground() && totalDistance > sPlayerbotAIConfig.ReactDistance))
        {
            mover->StopMoving();
            return outMovePath;
        }

        outMovePath.addPoint(endPosition);
    }

    return outMovePath;
}

// A bot does not ride a transport: HandleSpecialMovement takes it across with a teleport. It can still become a
// passenger, for example when a lift comes up under it. Then it cannot walk, and it gets off with a teleport too.
bool MovementAction::LeaveTransport(TravelPath& path)
{
    // A player on the same transport decides for the own bots, and the script of a battleground or dungeon for a ship
    // in it.
    if ((botAI->HasGameClientMaster() && botAI->GetMaster()->GetTransport() == bot->GetTransport()) ||
        bot->GetMap()->Instanceable())
    {
        return false;
    }

    // The path can begin behind the bot, on the other side of the transport.
    std::vector<PathNodePoint> const& points = path.getPath();
    auto start = points.begin();
    float startDistance = FLT_MAX;
    for (auto point = points.begin(); point != points.end(); ++point)
    {
        if (!point->isWalkable() || point->point.GetMapId() != bot->GetMapId())
        {
            continue;
        }

        float const distance = bot->GetExactDist(&point->point);
        if (distance < startDistance)
        {
            startDistance = distance;
            start = point;
        }
    }

    Transport* transport = bot->GetTransport();
    auto const exitPoint = FindTransportExit(start, points.end(), WorldPosition(transport), transport->GetGOInfo());
    if (exitPoint == points.end())
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[Travel] {} leaves transport {} ({:.0f},{:.0f},{:.0f}) -> ({:.0f},{:.0f},{:.0f}) map {}",
              bot->GetName(), transport->GetEntry(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
              exitPoint->point.GetPositionX(), exitPoint->point.GetPositionY(), exitPoint->point.GetPositionZ(),
              exitPoint->point.GetMapId());

    // As in cmangos (MoveOffTransport): off the transport first, then the teleport.
    transport->RemovePassenger(bot, true);
    return SafeBotTeleport(bot, exitPoint->point, bot->GetOrientation());
}

bool MovementAction::HandleSpecialMovement(TravelPath& path)
{
    PathNodePoint currentPoint = path.getPath().front();
    PathNodePoint nextPoint;
    if (path.getPath().size() > 1)
    {
        nextPoint = *std::next(path.getPath().begin());
    }

    // Game object portals (a GO that casts a teleport spell on its user).
    if (currentPoint.type == PathNodeType::NODE_STATIC_PORTAL && currentPoint.entry)
    {
        GameObjectTemplate const* goInfo = sObjectMgr->GetGameObjectTemplate(currentPoint.entry);
        if (!goInfo || !TravelNodeMap::GetPortalSpell(goInfo))
        {
            return false;
        }

        if (bot->IsMounted())
        {
            if (botAI->IsAirborne())
            {
                return false;
            }

            bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
        }

        GuidVector gos = AI_VALUE(GuidVector, "nearest game objects");
        for (auto i = gos.begin(); i != gos.end(); ++i)
        {
            GameObject* go = botAI->GetGameObject(*i);
            if (!go || go->GetEntry() != currentPoint.entry)
            {
                continue;
            }

            if (!bot->GetGameObjectIfCanInteractWith(go->GetGUID(), go->GetGoType()))
            {
                continue;
            }

            WorldPacket packet(CMSG_GAMEOBJ_USE);
            packet << *i;
            bot->GetSession()->QueuePacket(new WorldPacket(packet));
            LogTravel(bot, BotEvent::PORTAL, "portal", goInfo->name, nextPoint.point.GetMapId());
            return true;
        }

        return false;
    }

    if (currentPoint.type == PathNodeType::NODE_AREA_TRIGGER)
    {
        if (currentPoint.entry)
        {
            AreaTrigger const* at = sObjectMgr->GetAreaTrigger(currentPoint.entry);
            if (!at)
            {
                return false;
            }

            // The bot is in the trigger: the "within area trigger" trigger uses it on the next tick.
            if (WithinAreaTrigger::IsPointInAreaTriggerZone(at, bot->GetMapId(), bot->GetPositionX(),
                                                            bot->GetPositionY(), bot->GetPositionZ(), 0.5f))
            {
                AI_VALUE(LastMovement&, "last area trigger").lastAreaTrigger = currentPoint.entry;
                return true;
            }

            // The bot stands above it, and jumps in (TravelPath::UpcommingSpecialMovement).
            AreaTriggerTeleport const* teleport = sObjectMgr->GetAreaTriggerTeleport(currentPoint.entry);
            if (!teleport || teleport->target_mapId != bot->GetMapId())
            {
                return false;
            }

            return SafeBotTeleport(bot,
                                   WorldPosition(teleport->target_mapId, teleport->target_X, teleport->target_Y,
                                                 teleport->target_Z, teleport->target_Orientation),
                                   teleport->target_Orientation);
        }

        // A teleport without a trigger needs its exit point.
        if (path.getPath().size() < 2)
        {
            return false;
        }

        return SafeBotTeleport(bot, nextPoint.point, nextPoint.point.GetOrientation());
    }

    // Transport leg. The bot is at the dock (TravelPath::UpcommingSpecialMovement).
    if (currentPoint.type == PathNodeType::NODE_TRANSPORT || nextPoint.type == PathNodeType::NODE_TRANSPORT)
    {
        std::vector<PathNodePoint> const& points = path.getPath();
        auto const isTransportPoint = [](PathNodePoint const& point)
        { return point.type == PathNodeType::NODE_TRANSPORT; };
        auto legFirst = std::find_if(points.begin(), points.end(), isTransportPoint);
        auto const legEnd = std::find_if_not(legFirst, points.end(), isTransportPoint);

        LastMovement& lastMove = AI_VALUE(LastMovement&, "last movement");

        // The route ends on the transport. There is no position on land to go to.
        if (legEnd == points.end())
        {
            lastMove.setPath(TravelPath());
            return false;
        }

        // A ship stop has a dock node on land. The link between them is a transport link without an
        // entry, so the leg can start and end with such points: dock, stop, ..., stop, dock. The entry
        // of the transport is on the points of the transport itself, starting at the first stop.
        auto const firstStop =
            std::find_if(legFirst, legEnd, [](PathNodePoint const& point) { return point.entry != 0; });
        uint32 const entry = firstStop != legEnd ? firstStop->entry : 0;

        // The last stop: the way on begins there. On the platform of a lift the bot would become a passenger, and
        // above the shaft it would fall.
        auto lastStop = legEnd;
        while (lastStop != legFirst && (--lastStop)->entry == 0)
        {
        }
        auto const exitPoint =
            FindTransportExit(legEnd, points.end(), lastStop->point, sObjectMgr->GetGameObjectTemplate(entry));

        // This core has no navmesh on a transport, so the bot never goes on it. For a ship or a zeppelin
        // (it has a transport template) in mode 0 and 1, the bot waits at the dock until the transport
        // is at its stop, then teleports to the far side. An elevator is not in the transport list of
        // the map, so the bot cannot see it: it goes across at once, as in mode 2.
        bool const waitsForTransport =
            sPlayerbotAIConfig.TransportTeleportType < 2 && sTransportMgr->GetTransportTemplate(entry);
        bool crossNow = !waitsForTransport;

        if (waitsForTransport)
        {
            uint32 const waited = GetMSTimeDiffToNow(lastMove.transportWaitSince);

            if (IsTransportAtStop(entry, firstStop->point))
            {
                crossNow = true;
            }
            else if (lastMove.transportWaitEntry != entry || waited > 2 * TRANSPORT_MAX_WAIT_MS)
            {
                // A new wait. A wait older than two times the limit is from an earlier visit.
                lastMove.transportWaitEntry = entry;
                lastMove.transportWaitSince = getMSTime();
            }
            else if (waited > TRANSPORT_MAX_WAIT_MS)
            {
                // The transport did not come to the stored stop position. Do not wait without end.
                crossNow = true;
            }
        }

        if (crossNow)
        {
            lastMove.transportWaitEntry = 0;
            GameObjectTemplate const* transport = sObjectMgr->GetGameObjectTemplate(entry);
            bool const isLift = !transport || transport->type != GAMEOBJECT_TYPE_MO_TRANSPORT;
            LogTravel(bot, isLift ? BotEvent::LIFT : BotEvent::SHIP, isLift ? "lift" : "ship",
                      transport ? transport->name : "", exitPoint->point.GetMapId());
            EmitDebugMove("Special", "transport-teleport", exitPoint->point.GetPositionX(),
                          exitPoint->point.GetPositionY(), exitPoint->point.GetPositionZ());
            return SafeBotTeleport(bot, exitPoint->point, bot->GetOrientation());
        }

        // Check the dock again in a second.
        botAI->SetNextCheckDelay(TRANSPORT_WAIT_CHECK_MS);
        return true;
    }

    if (nextPoint.type == PathNodeType::NODE_FLIGHTPATH && nextPoint.entry)
    {
        return UseTaxi(botAI, nextPoint.entry, true);
    }

    if (nextPoint.type == PathNodeType::NODE_TELEPORT && nextPoint.entry)
    {
        EmitDebugMove("Special", "teleport-spell", nextPoint.point.GetPositionX(), nextPoint.point.GetPositionY(),
                      nextPoint.point.GetPositionZ());

        if (nextPoint.entry == SPELL_HEARTHSTONE)
        {
            if (botAI->DoSpecificAction("hearthstone", Event("move action"), true))
            {
                LogTravel(bot, BotEvent::TELEPORT_SPELL, "hearthstone", "", nextPoint.point.GetMapId());
                return true;
            }
        }
        else if (!bot->IsFlying() && !bot->GetSpellHistory()->HasCooldown(nextPoint.entry) &&
                 AI_VALUE2(uint32, "has reagents for", std::to_string(nextPoint.entry)))
        {
            if (bot->isMoving())
            {
                bot->StopMoving();
            }

            bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
            botAI->RemoveShapeshift();

            if (botAI->CastSpell(nextPoint.entry, bot))
            {
                LogTravel(bot, BotEvent::TELEPORT_SPELL, "teleport spell", std::to_string(nextPoint.entry),
                          nextPoint.point.GetMapId());
                return true;
            }
        }

        // The spell did not start. Find a new path on the next call.
        AI_VALUE(LastMovement&, "last movement").setPath(TravelPath());
        return false;
    }

    return false;
}

// As in cmangos the step is a teleport, where no player sees it. cmangos also takes ships and flights with it; here the
// bot wakes up for them and does the same as any other bot.
bool MovementAction::MinimalMove(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    // The members of a group would lose each other.
    if (!sPlayerbotAIConfig.EnableMinimalMove || bot->IsInCombat() || bot->GetVehicle() || bot->GetGroup())
    {
        return false;
    }

    if (!bot->movespline->Finalized())
    {
        return true;
    }

    if (bot->IsInFlight() || bot->GetTransport() || botAI->IsAirborne())
    {
        botAI->WakeUp();
        return true;
    }

    LastMovement& lastMove = botAI->GetAiObjectContext()->GetValue<LastMovement&>("last movement")->Get();
    std::vector<PathNodePoint>& path = lastMove.lastPath.getPath();
    if (!botAI->CanMove() || BotMovementFlags::IsFloating(bot))
    {
        return false;
    }

    // The bot gets active now and then to choose something to do, or the rest of its trip (NO_PATH in BotActivity).
    if (path.empty())
    {
        return false;
    }

    // A step takes as long as the walk.
    time_t const now = time(nullptr);
    if (lastMove.nextTeleport > now)
    {
        return true;
    }

    // The part of the way without a gap or a special step, such as a portal.
    auto last = path.begin();
    while (last != path.end() && last->isWalkable() && last->point.GetMapId() == bot->GetMapId() &&
           (last == path.begin() || last->point.sqDistance(std::prev(last)->point) <= TravelPath::MAX_HOP_SQ))
    {
        ++last;
    }

    WorldPosition const botPos(bot);
    auto const isNearer = [&botPos](PathNodePoint const& first, PathNodePoint const& second)
    { return first.point.GetExactDistSq(&botPos) < second.point.GetExactDistSq(&botPos); };
    auto step = std::min_element(path.begin(), last, isNearer);
    if (step != last && step->point.GetExactDist(&botPos) > sPlayerbotAIConfig.ReactDistance)
    {
        path.clear();
        return false;
    }

    float const speed = std::max(1.0f, bot->GetSpeed(bot->isSwimming() ? MOVE_SWIM : MOVE_RUN));
    // A paused bot does not come here more often than an active one thinks.
    uint32 const waitTime =
        std::max(sPlayerbotAIConfig.ReactDelayWhenBotInactive, sPlayerbotAIConfig.ReactDelayWhenBotActive);
    float const maxDistance = speed * float(waitTime) / float(IN_MILLISECONDS);
    float distance = 0.0f;
    for (; step != last && std::next(step) != last && distance < maxDistance; ++step)
    {
        distance += step->point.GetExactDist(&std::next(step)->point);
    }

    if (step != last && distance > 0.0f)
    {
        WorldPosition point = step->point;
        if (botAI->HasPlayerNearby() || botAI->HasPlayerNearby(&point))
        {
            return true;
        }

        if (!SafeBotTeleport(bot, point, botPos.GetAngle(&point), false))
        {
            path.clear();
            return false;
        }

        lastMove.nextTeleport = now + time_t(distance / speed);
    }

    // At a step that is not a walk, such as a portal, the bot has to do something itself.
    bool const isAtEnd = step != last && std::next(step) == path.end();
    if (!isAtEnd && (step == last || std::next(step) == last) && botAI->HasRested())
    {
        botAI->WakeUp();
    }

    path.erase(path.begin(), isAtEnd ? path.end() : step);
    return true;
}

bool MovementAction::DispatchMovement(TravelPath movePath, bool generatePath, bool masterWalking)
{
    MotionMaster& mm = *bot->GetMotionMaster();

    std::vector<WorldPosition> path = movePath.getPointPath();
    if (path.empty())
    {
        return false;
    }

    WorldPosition movePosition = path.back();
    float size = WorldPosition().getPathLength(path);

    ForcedMovement moveMode = masterWalking ? FORCED_MOVEMENT_WALK : FORCED_MOVEMENT_RUN;
    if (bot->IsFlying())
    {
        moveMode = FORCED_MOVEMENT_RUN;  // AC ForcedMovement has no FLIGHT mode.
    }

    if (!generatePath)
    {
        // Bounded hop: target the furthest resolved waypoint within
        // reactDistance instead of the path end. The point generator's
        // internal pathfinder can straight-line to an invalid poly (the
        // NOT_USING_PATH shortcut for player movers), so a full-length
        // hop from shallow water toward a land target hundreds of yards
        // away walks the bot through the air the whole way; a bounded
        // hop self-corrects on the next dispatch, where the bot is
        // usually out of the water and back on the spline branch.
        WorldPosition botPos(bot);
        WorldPosition hopPosition = path.front();
        for (auto& p : path)
        {
            if (botPos.distance(p) > sPlayerbotAIConfig.ReactDistance)
            {
                break;
            }
            hopPosition = p;
        }

        mm.Clear();
        mm.MovePoint(hopPosition.GetMapId(),
                     Position(hopPosition.GetPositionX(), hopPosition.GetPositionY(), hopPosition.GetPositionZ(), 0.f),
                     moveMode, bot->IsFlying() ? bot->GetSpeed(MOVE_FLIGHT) : 0.f, bot->IsFlying());
        EmitDebugMove("Dispatch", "movepoint", hopPosition.GetPositionX(), hopPosition.GetPositionY(),
                      hopPosition.GetPositionZ());

        // Wait for the bounded hop, not the full path.
        size = botPos.distance(hopPosition);
    }
    else
    {
        if (path.empty())
        {
            return false;
        }

        // cmangos DispatchMovement: send only the end point of the clipped path and let the core find
        // the path from where the bot stands now. The travel path is the route to follow, not a
        // spline to replay: replaying it leaves the leg from the bot to the first point unchecked, and
        // never tests the stored node paths against the live navmesh and the mob area costs.
        // forceDestination must be false: with it the core replaces an incomplete path with a
        // straight line to the destination.
        //
        // Check the move first. Where its path search finds no path, the core moves the bot in a
        // straight line through the geometry, and a path that ends where the bot stands does not move
        // it. Try the end of the clipped path, then earlier points of it, and send the bot to the first
        // one that it reaches. The way into a mine goes around the hill, and its end can be right below the bot: a
        // search for that end stops on the hill. Without such a point, the first path that makes progress is good.
        //
        // Where the path has a gap in front of the bot (see ClipPath), the search has to arrive on the other side. A
        // search that stops before it takes the bot to a place below or above that side. The nearest point of the
        // path is then the start of the gap, and the bot walks between the two without end.
        WorldPosition const botPos(bot);
        bool const atGap = path.size() > 1 && path[0].sqDistance(path[1]) > TravelPath::MAX_HOP_SQ &&
                           botPos.GetExactDist(&path[0]) < sPlayerbotAIConfig.TooCloseDistance;

        // The destination itself stands for a path that was not found (ResolveMovePath). A move that hardly brings the
        // bot nearer is a failure. Otherwise a bot under a place that it cannot reach walks up and down for minutes.
        auto const getsNearer = [&](WorldPosition const& point, G3D::Vector3 const& end)
        {
            float const left = point.GetExactDist(end.x, end.y, end.z);
            float const distance = botPos.GetExactDist(&point);
            return path.size() > 1 || left <= GAP_ARRIVE_DISTANCE ||
                   distance - left >= std::min(MIN_PARTIAL_GAIN, distance / 2.0f);
        };

        bool found = false;
        bool arrives = false;
        size_t candidate = path.size() - 1;
        for (uint32 attempt = 0; attempt < DISPATCH_PROBE_ATTEMPTS; ++attempt)
        {
            WorldPosition const& point = path[candidate];
            PathGenerator probe(bot);
            probe.CalculatePath(point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), false);

            PathType const type = probe.GetPathType();
            G3D::Vector3 const& end = probe.GetActualEndPosition();
            bool const usable =
                !(type & (PATHFIND_NOPATH | PATHFIND_SHORT)) && type != PATHFIND_SHORTCUT && type != PATHFIND_BLANK &&
                botPos.GetExactDist(end.x, end.y, end.z) >= NO_PROGRESS_DISTANCE &&
                (!atGap || point.GetExactDist(end.x, end.y, end.z) <= GAP_ARRIVE_DISTANCE) && getsNearer(point, end);
            arrives = usable && point.GetExactDist(end.x, end.y, end.z) <= GAP_ARRIVE_DISTANCE;
            if (arrives || (usable && !found))
            {
                movePosition = WorldPosition(point.GetMapId(), end.x, end.y, end.z);
                size = probe.getPathLength();
                found = true;
            }

            if (arrives || candidate == 0)
            {
                break;
            }

            candidate /= 2;
        }

        if (!found)
        {
            EmitDebugMove("Dispatch", "no-reachable-point", path.back().GetPositionX(), path.back().GetPositionY(),
                          path.back().GetPositionZ());
            return false;
        }

        mm.Clear();
        mm.MovePoint(movePosition.GetMapId(), movePosition.GetPositionX(), movePosition.GetPositionY(),
                     movePosition.GetPositionZ(), moveMode, bot->IsFlying() ? bot->GetSpeed(MOVE_FLIGHT) : 0.f, 0.f,
                     !bot->IsFlying(), false);
        EmitDebugMove("Dispatch", "movepoint-path", movePosition.GetPositionX(), movePosition.GetPositionY(),
                      movePosition.GetPositionZ());
    }

    // An attack stops a movement with a lower priority than a fight (AttackAction). Without this the priority of the
    // last fight stays, and the bot runs on along its trip and only turns to its new target.
    AI_VALUE(LastMovement&, "last movement").priority = MovementPriority::MOVEMENT_NORMAL;

    WaitForReach(size);
    return true;
}

bool MovementAction::JourneyTo(WorldPosition const& endPos, bool idle, bool react, bool noPath)
{
    // Non-const working copy: several WorldPosition predicates
    // (IsValid/isInWater/isUnderWater) are non-const in the target.
    WorldPosition endPosNc = endPos;

    if (!endPosNc.IsValid())
    {
        return false;
    }

    if (!botAI->CanMove() || BotMovementFlags::IsFloating(bot))
    {
        return false;
    }

    Unit* mover = GetMover(bot);

    LastMovement& lastMove = AI_VALUE(LastMovement&, "last movement");

    bool detailedMove = botAI->AllowActivity(DETAILED_MOVE_ACTIVITY, true);
    if (!detailedMove && lastMove.nextTeleport)
    {
        time_t now = time(nullptr);
        if (lastMove.nextTeleport > now)
        {
            botAI->SetNextCheckDelay((uint32)((lastMove.nextTeleport - now) * 1000));
            return true;
        }
    }
    else
    {
        lastMove.nextTeleport = 0;
    }

    WorldPosition startPos(bot);
    float totalDistance = startPos.distance(endPos);

    if (totalDistance < sPlayerbotAIConfig.TargetPosRecalcDistance)
    {
        if (!lastMove.lastPath.empty() && lastMove.lastPath.getBack().distance(endPos) <= totalDistance)
        {
            lastMove.clear();
        }

        if (mover == bot)
        {
            bot->StopMoving();
        }
        else
        {
            mover->StopMoving();
        }

        return false;
    }

    if (FlyDirect(startPos, endPos, lastMove.lastPath))
    {
        return true;
    }

    TravelPath movePath = ResolveMovePath(startPos, endPos, mover, lastMove);
    float const reachDistance = std::max(DIRECT_PATH_REACH_DISTANCE, totalDistance * 0.1f);
    bool const isWhole = !movePath.empty() && movePath.getBack().GetMapId() == endPos.GetMapId() &&
                         movePath.getBack().distance(endPos) <= reachDistance;

    lastMove.setPath(movePath, isWhole);

    if (movePath.empty())
    {
        // A ledge or a plateau: a bot on a flying mount gets there, or away from it, also when it is near.
        if (FlyDirect(startPos, endPos, TravelPath(), true))
        {
            return true;
        }

        // No path: fail, as cmangos MoveTo2 does. Do not step to the nearest poly in a straight line;
        // that move is not validated by the navmesh. The caller handles the failure.
        EmitDebugMove("JourneyTo", "no-path", endPos.GetPositionX(), endPos.GetPositionY(), endPos.GetPositionZ());
        return false;
    }

    if (!bot->GetTransport())
    {
        movePath.makeShortCut(startPos, sPlayerbotAIConfig.ReactDistance, bot);
    }

    if (movePath.empty())
    {
        lastMove.setPath(movePath, isWhole);
        return true;  // Path collapsed — will rebuild next tick.
    }

    bool specialMovement =
        movePath.UpcommingSpecialMovement(startPos, sPlayerbotAIConfig.ReactDistance, bot->GetTransport());

    if (specialMovement)
    {
        PathNodeType const type = movePath.getPath().front().type;
        if (HandleSpecialMovement(movePath))
        {
            return true;
        }

        char const* const step = type == PathNodeType::NODE_TRANSPORT       ? "transport failed"
                                 : type == PathNodeType::NODE_AREA_TRIGGER  ? "area trigger failed"
                                 : type == PathNodeType::NODE_STATIC_PORTAL ? "portal failed"
                                 : type == PathNodeType::NODE_FLIGHTPATH    ? "flight failed"
                                                                            : "failed";
        EmitDebugMove("Special", step, endPos.GetPositionX(), endPos.GetPositionY(), endPos.GetPositionZ());
        lastMove.setPath(TravelPath());
        return false;
    }

    if (bot->GetTransport())  // Transports needed to be handled before now.
    {
        return LeaveTransport(movePath);
    }

    if (!movePath.empty())
    {
        lastMove.setPath(movePath, isWhole);
    }

    movePath.ClipPath(mover);

    if (movePath.empty())
    {
        EmitDebugMove("JourneyTo", "nothing left to walk", endPos.GetPositionX(), endPos.GetPositionY(),
                      endPos.GetPositionZ());
        lastMove.setPath(TravelPath());
        return false;
    }

    // The clipped path ends where the bot stands, but the destination is not reached. A dispatch does not
    // move the bot. Fail and drop the path, so the caller counts the failure and the next call finds a
    // new path.
    if (totalDistance > NO_PROGRESS_MIN_TRIP && startPos.distance(movePath.getBack()) < NO_PROGRESS_DISTANCE)
    {
        EmitDebugMove("JourneyTo", "no-progress", endPos.GetPositionX(), endPos.GetPositionY(), endPos.GetPositionZ());
        lastMove.setPath(TravelPath());
        return false;
    }

    // An object on the sea floor often lies a little below it, where this core sees no water. The path ends above it.
    if (bot->GetMapId() == endPosNc.GetMapId())
    {
        endPosNc.setZ(BotPathGenerator::RaiseToSeaFloor(
                          bot, G3D::Vector3(endPosNc.GetPositionX(), endPosNc.GetPositionY(), endPosNc.GetPositionZ()))
                          .z);
    }

    // cmangos MoveTo2: the bot swims at the water surface, unless the destination is under water. This
    // also applies to the end point of the move and to the teleport below.
    bool const divesTo = endPosNc.GetMapId() == bot->GetMapId() && endPosNc.isUnderWater();
    if (divesTo && startPos.distance(endPosNc) < sPlayerbotAIConfig.SightDistance)
    {
        BotMovementFlags::EndWaterWalking(bot);
    }

    if (!divesTo)
    {
        // Only points on the map of the bot: the liquid data of another map belongs to its own thread.
        for (PathNodePoint& pathPoint : movePath.getPath())
        {
            if (pathPoint.point.GetMapId() == bot->GetMapId() && pathPoint.point.isUnderWater())
            {
                pathPoint.point.setAtWaterSurface();
            }
        }
    }

    if (!react)
    {
        float fullPathDist = startPos.getPathLength(movePath.getPointPath());
        float waitDist = (totalDistance > sPlayerbotAIConfig.ReactDistance) ? fullPathDist - 10.0f : fullPathDist;
        WaitForReach(waitDist);
    }

    if (bot == mover)
    {
        bot->ClearEmoteState();
        if (!bot->IsStandState())
        {
            bot->SetStandState(UNIT_STAND_STATE_STAND);
        }

        // A move interrupts the cast (PlayerbotAI::InterruptSpell was removed upstream).
        if (bot->IsNonMeleeSpellCast(true, false, true))
        {
            bot->InterruptNonMeleeSpells(true);
        }
    }

    if (totalDistance > sPlayerbotAIConfig.ReactDistance && !detailedMove && !bot->GetVehicle())
    {
        WorldPosition teleportPosition = movePath.getBack();
        if (!botAI->HasPlayerNearby(&teleportPosition))
        {
            time_t now = time(nullptr);
            // Resolve + validate Z first; skip (re-path next tick) rather than
            // teleport to an unresolved -200000 node Z. Throttle only on success.
            if (!SafeBotTeleport(bot, teleportPosition, startPos.getAngleTo(teleportPosition), false))
            {
                return false;
            }
            lastMove.nextTeleport = now + (time_t)MoveDelay(startPos.distance(teleportPosition));
            return true;
        }
    }

    bool masterWalking = false;
    if (sPlayerbotAIConfig.WalkDistance)
    {
        if (Player* master = botAI->GetMaster(); botAI->IsSafe(master))
        {
            if (bot->IsFriendlyTo(master) && master->HasUnitMovementFlag(MOVEMENTFLAG_WALKING) &&
                bot->GetExactDist2d(master) < sPlayerbotAIConfig.WalkDistance)
            {
                masterWalking = true;
            }
        }
    }

    // A bot in the water also uses the pathfinder: headless navigation moves in a straight line only
    // through the water itself, where the navmesh has no polys (PathGenerator::BuildPolyPath).
    // On a flying mount it does so too when it is on the ground. In the air there is no navmesh.
    bool generatePath = !noPath && !botAI->IsAirborne(BotMovementFlags::LANDED_HEIGHT);

    if (!DispatchMovement(movePath, generatePath, masterWalking))
    {
        // No point of the clipped path can be reached. Fly, or fail and find a new path on the next call.
        lastMove.setPath(TravelPath());
        return FlyDirect(startPos, endPos, TravelPath(), true);
    }

    if (!idle)
    {
        ClearIdleState();
    }

    return true;
}

bool MovementAction::JourneyTo(uint32 mapId, float x, float y, float z, bool idle, bool react, bool noPath)
{
    return JourneyTo(WorldPosition(mapId, x, y, z), idle, react, noPath);
}
