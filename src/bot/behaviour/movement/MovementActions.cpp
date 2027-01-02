/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "MovementActions.h"
#include "AoeValues.h"
#include "AttackersValue.h"
#include "BotEventCounter.h"
#include "BotMovementFlags.h"
#include "BotPathGenerator.h"
#include "Containers.h"
#include "Corpse.h"
#include "EncounterHelpers.h"
#include "Event.h"
#include "FleeManager.h"
#include "GameObject.h"
#include "GenericTriggers.h"
#include "Group.h"
#include "LastMovementValue.h"
#include "LastSpellCastValue.h"
#include "LootObjectStack.h"
#include "Map.h"
#include "ModelIgnoreFlags.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "MoveSpline.h"
#include "NewRpgHelpers.h"
#include "ObjectDefines.h"
#include "ObjectGuid.h"
#include "PathGenerator.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotRepository.h"
#include "Playerbots.h"
#include "PlayerMovementMgr.h"
#include "Position.h"
#include "PositionValue.h"
#include "Random.h"
#include "ServerFacade.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "StringFormat.h"
#include "Timer.h"
#include "Transport.h"
#include "TravelNode.h"
#include "Unit.h"
#include "Vehicle.h"
#include "WaypointMovementGenerator.h"
#include "G3D/Vector3.h"
#include "World.h"
#include "WorldConfig.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace
{
// How far the floor of a platform without a navmesh may be from the goal of a move.
constexpr float PLATFORM_FLOOR_RANGE = 5.0f;

// A bot on its way thinks again after this distance.
constexpr float LOOK_AROUND_DISTANCE = 20.0f;
}  // namespace

MovementAction::MovementAction(PlayerbotAI* botAI, std::string const name) : Action(botAI, name)
{
    bot = botAI->GetBot();
}

void MovementAction::EmitDebugMove(char const* method, char const* generator, float x, float y, float z,
                                   char const* extra)
{
    botAI->rpgInfo.lastMoveStep = method;
    botAI->rpgInfo.lastMoveResult = generator;
    botAI->rpgInfo.lastMoveTime = getMSTime();

    if (!botAI->HasStrategy("debug move", BOT_STATE_NON_COMBAT))
    {
        return;
    }

    // The status and the goal come from the RPG code. The name of the action comes first: a bot with a quest can also
    // move for a fight.
    NewRpgHelpers::GoalText const goal = NewRpgHelpers::DescribeGoal(botAI);
    std::ostringstream out;
    out << "[M] | " << getName() << " | " << method << " | " << (generator && *generator ? generator : "-") << " | "
        << goal.status << " | step " << std::fixed << std::setprecision(1) << bot->GetExactDist(x, y, z) << "y | "
        << (goal.name.empty() ? "-" : goal.name);
    if (goal.distance >= 0.0f)
    {
        out << " @" << goal.distance << "y";
    }

    if (extra && *extra)
    {
        out << " | " << extra;
    }
    botAI->TellMasterNoFacing(out);
}

void MovementAction::CreateWp(Player* wpOwner, float x, float y, float z, float o, uint32 entry, bool important)
{
    float dist = wpOwner->GetDistance(x, y, z);
    float delay = IN_MILLISECONDS * dist / wpOwner->GetSpeed(MOVE_RUN) + sPlayerbotAIConfig.ReactDelay;

    Creature* wpCreature = wpOwner->SummonCreature(entry, x, y, z - 1, o, TEMPSUMMON_TIMED_DESPAWN, delay);
    botAI->GetBot()->AddAura(246, wpCreature);

    if (!important)
    {
        wpCreature->SetObjectScale(0.5f);
    }
}

bool MovementAction::JumpTo(uint32 mapId, float x, float y, float z, MovementPriority priority)
{
    if (!IsMovingAllowed())
    {
        return false;
    }

    if (IsDuplicateMove(x, y, z))
    {
        return false;
    }

    if (IsWaitingForLastMove(priority))
    {
        return false;
    }

    float speed = bot->GetSpeed(MOVE_RUN);
    MotionMaster& mm = *bot->GetMotionMaster();
    mm.Clear();
    mm.MoveJump(x, y, z, speed, speed, 1);
    AI_VALUE(LastMovement&, "last movement").Set(mapId, x, y, z, bot->GetOrientation(), 1000, priority);
    return true;
}

namespace
{
constexpr float JUMP_MIN_DROP = 2.5f;
constexpr float JUMP_GOAL_RANGE = 150.0f;
// The part of the health in % that the bot must keep.
constexpr float JUMP_MIN_HEALTH_LEFT = 30.0f;
// A bot that does not get to the edge in this time forgets the jump.
constexpr uint32 JUMP_PLAN_TIME = 15 * IN_MILLISECONDS;
constexpr uint32 NO_JUMP_TIME = 3 * IN_MILLISECONDS;
constexpr float JUMP_EDGE_RANGE = 30.0f;
// cmangos IsJumpFasterThanWalking: the walk is longer than this, and two times as long as the way after the jump.
constexpr float JUMP_MIN_WALK = 20.0f;

/// The damage of a fall in % of the full health (Player::HandleFall).
float GetFallDamagePct(JumpArc const& arc)
{
    if (arc.IsInLiquid())
    {
        return 0.0f;
    }

    return std::max(0.0f, 1.8f * arc.GetFallHeight() - 24.26f) * sWorld->getFloatConfig(RATE_DAMAGE_FALL);
}
}  // namespace

float MovementAction::GetWalkLength(WorldPosition const& start, WorldPosition const& end) const
{
    BotPathGenerator path(bot);
    path.CalculatePath(start.GetPositionX(), start.GetPositionY(), start.GetPositionZ(), end.GetPositionX(),
                       end.GetPositionY(), end.GetPositionZ(), false);
    Movement::PointsArray const& points = path.GetPath();
    if (!(path.GetPathType() & PATHFIND_NORMAL) || (path.GetPathType() & PATHFIND_NOT_USING_PATH) || points.empty())
    {
        return std::numeric_limits<float>::max();
    }

    float length = 0.0f;
    for (size_t i = 1; i < points.size(); ++i)
    {
        length += (points[i] - points[i - 1]).length();
    }

    return length;
}

// From cmangos JumpAction. There it is for following and chasing; here also for a trip that finds no way.
bool MovementAction::JumpDown(WorldPosition const& dest, MovementPriority priority)
{
    WorldPosition const botPos(bot);
    if (dest.GetMapId() != bot->GetMapId() || botPos.GetPositionZ() - dest.GetPositionZ() < JUMP_MIN_DROP ||
        botPos.GetExactDist2d(&dest) > JUMP_GOAL_RANGE || !bot->IsAlive() || bot->IsFlying() || botAI->TouchesWater() ||
        bot->IsFalling() || bot->GetVehicle() || bot->GetTransport() || bot->HasUnitState(UNIT_STATE_NOT_MOVE) ||
        bot->IsNonMeleeSpellCast(false))
    {
        return false;
    }

    LastMovement::JumpPlan& jump = AI_VALUE(LastMovement&, "last movement").jump;
    if (!IsJumpPlanned(dest))
    {
        // A search for a jump takes up to 12 path searches. Without a result it would come again with each think.
        bool const isSameGoal = jump.noneFor.GetMapId() == dest.GetMapId() &&
                                jump.noneFor.GetExactDist(&dest) < sPlayerbotAIConfig.TooCloseDistance;
        if (jump.noneTime && GetMSTimeDiffToNow(jump.noneTime) < NO_JUMP_TIME && isSameGoal)
        {
            return false;
        }

        if (!PlanJump(dest))
        {
            jump.noneFor = dest;
            jump.noneTime = getMSTime();
            return false;
        }
    }

    if (botPos.GetExactDist(&jump.edge) > sPlayerbotAIConfig.ContactDistance)
    {
        return bot->isMoving() || MoveTo(jump.edge.GetMapId(), jump.edge.GetPositionX(), jump.edge.GetPositionY(),
                                         jump.edge.GetPositionZ(), false, false, false, false, priority);
    }

    JumpArc const arc = jump.arc;
    jump = LastMovement::JumpPlan();
    if (!IsMovingAllowed() || IsWaitingForLastMove(priority))
    {
        return false;
    }

    WorldPosition const& landing = arc.GetLanding();
    bot->GetMotionMaster()->Clear();
    arc.Fly(bot, JumpArc::Facing::AHEAD);
    AI_VALUE(LastMovement&, "last movement")
        .Set(landing.GetMapId(), landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ(),
             bot->GetOrientation(), bot->movespline->Duration(), priority);

    float const damagePct = GetFallDamagePct(arc);
    LOG_DEBUG("playerbots",
              "[Jump] {} jumps from ({:.0f},{:.0f},{:.0f}) down to ({:.0f},{:.0f},{:.0f}) map {}, goal "
              "({:.0f},{:.0f},{:.0f}), damage {:.0f}%",
              bot->GetName(), botPos.GetPositionX(), botPos.GetPositionY(), botPos.GetPositionZ(),
              landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ(), bot->GetMapId(),
              dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), damagePct);
    EmitDebugMove("Jump", "down", landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ());
    return true;
}

// A travel link can lead over such a place, and a fight or a restart stops the bot there. With other walking maps than
// those of the link, a rock on its way can be an island.
bool MovementAction::JumpOffSmallPlace()
{
    G3D::Vector3 const start(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    G3D::Vector3 ground;
    return BotPathGenerator(bot).FindGroundBelow(start, JUMP_MIN_DROP, sPlayerbotAIConfig.JumpHeightLimit, ground) &&
           JumpDown(WorldPosition(bot->GetMapId(), ground.x, ground.y, ground.z));
}

bool MovementAction::IsJumpPlanned(WorldPosition const& dest)
{
    LastMovement::JumpPlan const& jump = AI_VALUE(LastMovement&, "last movement").jump;
    return jump.time && GetMSTimeDiffToNow(jump.time) < JUMP_PLAN_TIME && jump.goal.GetMapId() == dest.GetMapId() &&
           jump.goal.GetExactDist(&dest) < sPlayerbotAIConfig.ReactDistance / 10.0f;
}

// Look for a jump from here, or from the edge in the direction of the goal. The lowest height is the best.
bool MovementAction::PlanJump(WorldPosition const& dest)
{
    // Deep under water there is no navmesh. The way ends above the goal, on the surface.
    WorldPosition wayEnd = dest;
    wayEnd.setAtWaterSurface();

    WorldPosition const botPos(bot);
    float const walk = GetWalkLength(botPos, wayEnd);
    if (walk < JUMP_MIN_WALK)
    {
        return false;
    }

    std::vector<WorldPosition> edges = {botPos};
    BotPathGenerator toEdge(bot);
    toEdge.SetUseRaycast(true);
    toEdge.CalculatePath(wayEnd.GetPositionX(), wayEnd.GetPositionY(), wayEnd.GetPositionZ(), false);
    if (!(toEdge.GetPathType() & PATHFIND_NOPATH) && toEdge.GetPath().size() > 1)
    {
        G3D::Vector3 const& edge = toEdge.GetPath().back();
        float const distance = botPos.GetExactDist(edge.x, edge.y, edge.z);
        if (distance > sPlayerbotAIConfig.ContactDistance && distance < JUMP_EDGE_RANGE)
        {
            edges.emplace_back(bot->GetMapId(), edge.x, edge.y, edge.z);
        }
    }

    LastMovement::JumpPlan& jump = AI_VALUE(LastMovement&, "last movement").jump;
    float lowest = sPlayerbotAIConfig.JumpHeightLimit;
    constexpr std::array<float, 5> TURNS = {0.0f, 0.25f, -0.25f, 0.5f, -0.5f};
    for (WorldPosition const& edge : edges)
    {
        for (float const turn : TURNS)
        {
            float const angle = edge.GetAngle(dest.GetPositionX(), dest.GetPositionY()) + turn * float(M_PI);
            JumpArc const arc =
                JumpArc::Jump(bot, edge, angle, bot->GetSpeed(MOVE_RUN), sPlayerbotAIConfig.JumpHeightLimit);
            float const drop = edge.GetPositionZ() - arc.GetLanding().GetPositionZ();
            if (arc.IsEmpty() || drop < JUMP_MIN_DROP || drop >= lowest ||
                bot->GetHealthPct() - GetFallDamagePct(arc) < JUMP_MIN_HEALTH_LEFT ||
                GetWalkLength(arc.GetLanding(), wayEnd) > walk / 2.0f)
            {
                continue;
            }

            lowest = drop;
            jump.edge = edge;
            jump.arc = arc;
            jump.goal = dest;
            jump.time = getMSTime();
        }
    }

    return lowest < sPlayerbotAIConfig.JumpHeightLimit;
}

bool MovementAction::MoveNear(uint32 mapId, float x, float y, float z, float distance, MovementPriority priority)
{
    float angle = GetFollowAngle();
    EmitDebugMove("MoveNear", "mmap", x, y, z);
    return MoveTo(mapId, x + cos(angle) * distance, y + sin(angle) * distance, z, false, false, false, false, priority);
}

bool MovementAction::MoveNear(WorldObject* target, float distance, MovementPriority priority)
{
    if (!target)
    {
        return false;
    }

    // Still on its way: MoveTo would refuse each of the places below.
    if (target->GetMapId() == bot->GetMapId() && IsWaitingForLastMove(priority))
    {
        return false;
    }

    distance += target->GetCombatReach();

    float followAngle = GetFollowAngle();

    for (float angle = followAngle; angle <= followAngle + static_cast<float>(2 * M_PI);
         angle += static_cast<float>(M_PI / 4.f))
    {
        float x = target->GetPositionX() + cos(angle) * distance;
        float y = target->GetPositionY() + sin(angle) * distance;
        float z = target->GetPositionZ();
        // Clamp Z to the terrain under the offset point so we don't
        // hand PointMovementGenerator a Z that matches the target's
        // floor but not the sampled (x,y) — avoids straight-line
        // fallbacks through geometry.
        bot->UpdateAllowedPositionZ(x, y, z);

        if (!bot->IsWithinLOS(x, y, z))
        {
            continue;
        }

        bool moved = MoveTo(target->GetMapId(), x, y, z, false, false, false, false, priority);
        if (moved)
        {
            return true;
        }
    }

    return false;
}

bool MovementAction::MoveTo(uint32 mapId, float x, float y, float z, bool /*idle*/, bool /*react*/,
                            bool /*normal_only*/, bool exact_waypoint, MovementPriority priority, bool lessDelay,
                            bool backwards)
{
    // In cmangos each move is a trip. Here only one to another map: on its own map the bot would go to the same
    // coordinates.
    if (mapId != bot->GetMapId())
    {
        return !bot->GetMap()->Instanceable() && JourneyTo(WorldPosition(mapId, x, y, z));
    }

    if (!IsMovingAllowed())
    {
        return false;
    }
    if (IsDuplicateMove(x, y, z))
    {
        return false;
    }
    if (IsWaitingForLastMove(priority))
    {
        return false;
    }

    if (BotMovementFlags::IsFloating(bot) && !BotMovementFlags::CanFloatTo(bot, x, y, z))
    {
        return false;
    }

    // A swimmer goes through the bank without a path. The strategies of dungeons count on a straight line in the water.
    bool generatePath = !bot->IsFlying() && !(bot->isSwimming() && bot->GetMap()->IsDungeon());
    if (Vehicle* vehicle = bot->GetVehicle())
    {
        VehicleSeatEntry const* seat = vehicle->GetSeatForPassenger(bot);
        Unit* vehicleBase = vehicle->GetBase();
        generatePath = !vehicleBase || !vehicleBase->CanFly();
        if (!vehicleBase || !seat || !seat->CanControl())  // is passenger and cant move anyway
        {
            return false;
        }

        float distance = vehicleBase->GetExactDist(x, y, z);  // use vehicle distance, not bot
        if (distance > 0.01f)
        {
            DoMovePoint(vehicleBase, x, y, z, generatePath, backwards);
            float speed = backwards ? vehicleBase->GetSpeed(MOVE_RUN_BACK) : vehicleBase->GetSpeed(MOVE_RUN);
            float delay = IN_MILLISECONDS * (distance / speed);
            if (lessDelay)
            {
                delay -= botAI->GetReactDelay();
            }
            delay = std::max(.0f, delay);
            delay = std::min((float)sPlayerbotAIConfig.MaxWaitForMove, delay);
            AI_VALUE(LastMovement&, "last movement").Set(mapId, x, y, z, bot->GetOrientation(), delay, priority);
            return true;
        }
    }
    else
    {
        float const distance = bot->GetExactDist(x, y, z);
        if (distance > 0.01f)
        {
            // Without a path the engine moves the bot in a straight line, through the geometry. Refuse that move. Only
            // to an exact point that the bot sees the line is good: a platform without a navmesh (the gunships of
            // Icecrown Citadel). A partial path to a target that is far from the mesh is still a real navmesh path. A
            // path through deep water is a straight line that BotPathGenerator checked.
            uint32 const acceptMask = RELAXED_PATH_ACCEPT_MASK | (bot->isSwimming() ? PATHFIND_NOT_USING_PATH : 0);
            if (generatePath && !GeneratePath(x, y, z, acceptMask).reachable &&
                (!exact_waypoint || !bot->IsWithinLOS(x, y, z)))
            {
                return false;
            }

            if (bot->IsSitState())
            {
                bot->SetStandState(UNIT_STAND_STATE_STAND);
            }

            DoMovePoint(bot, x, y, z, generatePath, backwards);
            float delay = IN_MILLISECONDS * MoveDelay(distance, backwards);
            if (lessDelay)
            {
                delay -= botAI->GetReactDelay();
            }
            delay = std::max(.0f, delay);
            delay = std::min((float)sPlayerbotAIConfig.MaxWaitForMove, delay);
            AI_VALUE(LastMovement&, "last movement").Set(mapId, x, y, z, bot->GetOrientation(), delay, priority);
            return true;
        }
    }

    return false;
}

bool MovementAction::MoveTo(WorldObject* target, float distance, MovementPriority priority)
{
    if (!IsMovingAllowed(target))
    {
        return false;
    }

    float bx = bot->GetPositionX();
    float by = bot->GetPositionY();
    float bz = bot->GetPositionZ();

    float tz = target->GetPositionZ();

    float distanceToTarget = bot->GetDistance(target);
    float angle = bot->GetAngle(target);
    float needToGo = distanceToTarget - distance;

    float maxDistance = sPlayerbotAIConfig.SpellDistance;
    if (needToGo > 0 && needToGo > maxDistance)
    {
        needToGo = maxDistance;
    }
    else if (needToGo < 0 && needToGo < -maxDistance)
    {
        needToGo = -maxDistance;
    }

    float dx = cos(angle) * needToGo + bx;
    float dy = sin(angle) * needToGo + by;
    // Start from a seed Z between bot and target, then clamp to the
    // terrain under (dx,dy). Linear interpolation alone ignores hills
    // between the two units and fed PointMovementGenerator a Z that
    // could be well above/below ground, triggering straight-line
    // fallbacks through walls.
    float dz;
    if (distanceToTarget > CONTACT_DISTANCE)
    {
        dz = bz + (tz - bz) * (needToGo / distanceToTarget);
    }
    else
    {
        dz = tz;
    }
    bot->UpdateAllowedPositionZ(dx, dy, dz);
    return MoveTo(target->GetMapId(), dx, dy, dz, false, false, false, false, priority);
}

// Straight through the air. MoveTo refuses the place when the bot does not see it, and near the ground.
bool MovementAction::FloatTo(Unit* target, float distance, MovementPriority priority)
{
    float const farAway = bot->GetExactDist(target);
    if (farAway <= distance)
    {
        return false;
    }

    G3D::Vector3 const from(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
    G3D::Vector3 const to(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    G3D::Vector3 const place = from + (to - from) * (distance / farAway);
    return MoveTo(target->GetMapId(), place.x, place.y, place.z, false, false, false, false, priority);
}

/// The first place on a path where a bot is in range of its target and sees it. The end of the path when there is none.
static G3D::Vector3 GetPlaceInSight(Movement::PointsArray const& path, Player* bot, Unit* target, float distance)
{
    constexpr float STEP = 2.0f;
    constexpr uint32 MAX_STEPS = 50;

    uint32 steps = 0;
    for (std::size_t i = 1; i < path.size(); ++i)
    {
        G3D::Vector3 const line = path[i] - path[i - 1];
        float const length = line.length();
        for (float walked = STEP; walked < length && steps < MAX_STEPS; walked += STEP, ++steps)
        {
            G3D::Vector3 const place = path[i - 1] + line * (walked / length);
            if (target->GetExactDist(place.x, place.y, place.z) <= distance &&
                target->IsWithinLOS(place.x, place.y, place.z + bot->GetCollisionHeight(), VMAP::ModelIgnoreFlags::M2))
            {
                return place;
            }
        }
    }

    return path.back();
}

bool MovementAction::ReachCombatTo(Unit* target, float distance)
{
    if (!IsMovingAllowed(target))
    {
        return false;
    }

    float tx = target->GetPositionX();
    float ty = target->GetPositionY();
    float tz = target->GetPositionZ();

    float targetOrientation = target->GetOrientation();

    float deltaAngle = Position::NormalizeOrientation(targetOrientation - target->GetAngle(bot));
    if (deltaAngle > M_PI)
    {
        deltaAngle -= 2.0f * M_PI;  // -PI..PI
    }
    // if target is moving forward and moving far away, predict the position
    bool behind = fabs(deltaAngle) > M_PI_2;
    if (target->HasUnitMovementFlag(MOVEMENTFLAG_FORWARD) && behind)
    {
        float predictDis = std::min(3.0f, target->GetObjectSize() * 2);
        tx += cos(target->GetOrientation()) * predictDis;
        ty += sin(target->GetOrientation()) * predictDis;
        if (!target->GetMap()->CheckCollisionAndGetValidCoords(target, target->GetPositionX(), target->GetPositionY(),
                                                               target->GetPositionZ(), tx, ty, tz))
        {
            tx = target->GetPositionX();
            ty = target->GetPositionY();
            tz = target->GetPositionZ();
        }
    }
    float combatDistance = bot->GetCombatReach() + target->GetCombatReach();
    distance += combatDistance;

    bool const isInRange = bot->GetExactDist(tx, ty, tz) <= distance;
    // Still on its way: MoveTo would refuse the new move, after the search for a path. A caster asks this for each of
    // its spells. The way to the edge of a jump goes on (JumpDown).
    if (IsWaitingForLastMove(MovementPriority::MOVEMENT_COMBAT) && (isInRange || !IsJumpPlanned(target)))
    {
        return false;
    }

    // cmangos: a bot in range that does not see its target walks on until it does.
    if (isInRange && !AttackersValue::IsOutOfSight(target, bot))
    {
        return false;
    }

    if (BotMovementFlags::IsFloating(bot))
    {
        return FloatTo(target, distance, MovementPriority::MOVEMENT_COMBAT);
    }

    // With Water Walking the bot would stay on the surface above its enemy.
    if (!isInRange && bot->HasWaterWalkAura() && target->IsUnderWater())
    {
        BotMovementFlags::EndWaterWalking(bot);
    }

    PathGenerator path(bot);
    path.CalculatePath(tx, ty, tz, false);
    PathType type = path.GetPathType();
    // Not in dungeons and raids: a bot that jumps after its target there pulls the next group.
    if (sPlayerbotAIConfig.JumpChase && (type & (PATHFIND_INCOMPLETE | PATHFIND_NOPATH)) &&
        !bot->GetMap()->IsDungeon() && JumpDown(target, MovementPriority::MOVEMENT_COMBAT))
    {
        return true;
    }

    int typeOk = PATHFIND_NORMAL | PATHFIND_INCOMPLETE | PATHFIND_SHORTCUT;
    if (!(type & typeOk))
    {
        return false;
    }

    if (!isInRange)
    {
        float shortenTo = distance;

        // Avoid walking too far when moving towards each other
        float disToGo = bot->GetExactDist(tx, ty, tz) - distance;
        if (disToGo >= 6.0f)
        {
            shortenTo = disToGo / 2 + distance;
        }

        path.ShortenPathUntilDist(G3D::Vector3(tx, ty, tz), shortenTo);
    }

    G3D::Vector3 const endPos =
        isInRange ? GetPlaceInSight(path.GetPath(), bot, target, distance) : path.GetPath().back();
    bool moved = MoveTo(target->GetMapId(), endPos.x, endPos.y, endPos.z, false, false, false, false,
                        MovementPriority::MOVEMENT_COMBAT, true);
    // Only emit on a successful new commit — combat ticks call this
    // many times per second and MoveTo internally suppresses while a
    // prior spline is still playing. Emitting before the suppression
    // check produces per-tick whisper spam.
    if (moved)
    {
        EmitDebugMove("ReachCombatTo", "mmap", endPos.x, endPos.y, endPos.z);
    }
    return moved;
}

float MovementAction::GetFollowAngle()
{
    Player* master = GetMaster();
    Group* group = master ? master->GetGroup() : bot->GetGroup();
    if (!group)
    {
        return 0.0f;
    }

    // Prevent bots with orphaned raid groups from dividing by 0, which freezes the server.
    uint32 memberCount = group->GetMembersCount();
    if (memberCount <= 1)
    {
        return 0.0f;
    }

    uint32 index = 1;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        if (ref->GetSource() == master)
        {
            continue;
        }

        if (ref->GetSource() == bot)
        {
            return 2 * M_PI / (memberCount - 1) * index;
        }

        ++index;
    }

    return 0;
}

bool MovementAction::IsMovingAllowed(WorldObject* target)
{
    if (!target)
    {
        return false;
    }

    if (bot->GetMapId() != target->GetMapId())
    {
        return false;
    }

    return IsMovingAllowed();
}

bool MovementAction::IsDuplicateMove(float x, float y, float z)
{
    LastMovement& lastMove = *context->GetValue<LastMovement&>("last movement");

    // heuristic 5s
    if (GetMSTimeDiffToNow(lastMove.msTime) > sPlayerbotAIConfig.MaxWaitForMove ||
        lastMove.lastMoveShort.GetExactDist(x, y, z) > 0.01f)
    {
        return false;
    }

    return true;
}

bool MovementAction::IsWaitingForLastMove(MovementPriority priority)
{
    LastMovement& lastMove = *context->GetValue<LastMovement&>("last movement");

    if (priority > lastMove.priority)
    {
        return false;
    }

    if (priority < MovementPriority::MOVEMENT_COMBAT && IsHealingFromHere())
    {
        return true;
    }

    // heuristic 5s
    if (lastMove.lastdelayTime > GetMSTimeDiffToNow(lastMove.msTime))
    {
        return true;
    }

    return false;
}

bool MovementAction::IsHealingFromHere()
{
    constexpr time_t COOLDOWN = 2;

    ObjectGuid const castTarget = AI_VALUE(LastMovement&, "last movement").castTarget;
    if (!castTarget || std::time(nullptr) - AI_VALUE(LastSpellCast&, "last spell cast").timer > COOLDOWN)
    {
        return false;
    }

    Unit* hurt = AI_VALUE(Unit*, "party member to heal");
    return hurt && hurt->GetGUID() == castTarget && hurt->GetHealthPct() < sPlayerbotAIConfig.AlmostFullHealth;
}

bool MovementAction::IsMovingAllowed()
{
    return botAI->CanMove();
}

bool MovementAction::Follow(Unit* target)
{
    return Follow(target, botAI->GetRange("follow"), GetFollowAngle());
}

bool MovementAction::Follow(Unit* target, float distance, float angle)
{
    // From cmangos. The core keeps a list of followers in the target, and another thread uses the one on another map.
    if (!botAI->IsSafe(target))
    {
        return false;
    }

    // Move to target corpse if alive.
    if (!target->IsAlive() && bot->IsAlive() && target->GetGUID().IsPlayer())
    {
        Player* pTarget = (Player*)target;

        Corpse* corpse = pTarget->GetCorpse();

        if (corpse)
        {
            WorldPosition botPos(bot);
            WorldPosition cPos(corpse);

            if (botPos.fDist(cPos) > sPlayerbotAIConfig.SpellDistance)
            {
                return MoveTo(cPos.GetMapId(), cPos.GetPositionX(), cPos.GetPositionY(), cPos.GetPositionZ());
            }

            return false;
        }
    }

    if (ServerFacade::instance().IsDistanceGreaterOrEqualThan(ServerFacade::instance().GetDistance2d(bot, target),
                                                              sPlayerbotAIConfig.SightDistance))
    {
        EmitDebugMove("Follow", "mmap", target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());

        if (target->GetGUID().IsPlayer())
        {
            Player* pTarget = (Player*)target;

            PlayerbotAI* targetBotAI = GET_PLAYERBOT_AI(pTarget);
            if (targetBotAI)  // Try to move to where the bot is going if it is closer and in the same direction.
            {
                WorldPosition botPos(bot);
                WorldPosition tarPos(target);
                WorldPosition longMove;
                // The thread of another map uses the values of its bots at the same moment.
                if (target->FindMap() == bot->FindMap())
                {
                    longMove = targetBotAI->GetAiObjectContext()->GetValue<WorldPosition>("last long move")->Get();
                }

                if (longMove)
                {
                    float lDist = botPos.fDist(longMove);
                    float tDist = botPos.fDist(tarPos);
                    float ang = botPos.getAngleBetween(tarPos, longMove);
                    if ((lDist * 1.5 < tDist && ang < static_cast<float>(M_PI) / 2) ||
                        target->HasUnitState(UNIT_STATE_IN_FLIGHT))
                    {
                        return MoveTo(longMove.GetMapId(), longMove.GetPositionX(), longMove.GetPositionY(),
                                      longMove.GetPositionZ());
                    }
                }
            }
            else
            {
                // Move to where the player is flying to.
                if (pTarget->GetMotionMaster()->GetCurrentMovementGeneratorType() == FLIGHT_MOTION_TYPE)
                {
                    TaxiPathNodeList const& tMap =
                        static_cast<FlightPathMovementGenerator*>(pTarget->GetMotionMaster()->top())->GetPath();
                    if (!tMap.empty())
                    {
                        auto tEnd = tMap.back();
                        if (tEnd)
                        {
                            return MoveTo(tEnd->mapid, tEnd->x, tEnd->y, tEnd->z);
                        }
                    }
                }
            }
        }

        if (!target->HasUnitState(UNIT_STATE_IN_FLIGHT))
        {
            return MoveTo(target, botAI->GetRange("follow"));
        }
    }

    if (ServerFacade::instance().IsDistanceLessOrEqualThan(ServerFacade::instance().GetDistance2d(bot, target),
                                                           botAI->GetRange("follow")))
    {
        return false;
    }

    if (BotMovementFlags::IsFloating(bot))
    {
        return FloatTo(target, distance + target->GetCombatReach(), MovementPriority::MOVEMENT_NORMAL);
    }

    // From cmangos: a bot that cannot fly stays on the ground, below its player.
    if (BotMovementFlags::StaysBelow(bot, target))
    {
        return MoveNear(target, distance);
    }

    // Riders need more room. The angle is different for each bot, so they spread out.
    if (target->IsFriendlyTo(bot) && bot->IsMounted() && AI_VALUE(GuidVector, "all targets").empty())
    {
        distance += angle;
    }

    // The player jumped down.
    if (sPlayerbotAIConfig.JumpFollow && IsRealPlayer(target->ToPlayer()) && JumpDown(target))
    {
        return true;
    }

    bot->ClearEmoteState();

    if (bot->IsSitState())
    {
        bot->SetStandState(UNIT_STAND_STATE_STAND);
    }

    bot->CastStop();

    ClearIdleState();

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE)
    {
        Unit* currentTarget = ServerFacade::instance().GetChaseTarget(bot);
        if (currentTarget && currentTarget->GetGUID() == target->GetGUID())
        {
            return false;
        }
    }

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
    {
        bot->GetMotionMaster()->Clear();
    }

    EmitDebugMove("Follow", "follow", target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
    bot->GetMotionMaster()->MoveFollow(target, distance, angle);
    return true;
}

float MovementAction::MoveDelay(float distance, bool backwards)
{
    float speed;
    if (bot->isSwimming())
    {
        speed = backwards ? bot->GetSpeed(MOVE_SWIM_BACK) : bot->GetSpeed(MOVE_SWIM);
    }
    else if (bot->IsFlying())
    {
        speed = backwards ? bot->GetSpeed(MOVE_FLIGHT_BACK) : bot->GetSpeed(MOVE_FLIGHT);
    }
    else
    {
        speed = backwards ? bot->GetSpeed(MOVE_RUN_BACK) : bot->GetSpeed(MOVE_RUN);
    }
    float delay = distance / speed;
    return delay;
}

void MovementAction::WaitForReach(float distance)
{
    float delay = IN_MILLISECONDS * MoveDelay(distance) + sPlayerbotAIConfig.ReactDelay;

    // A bot sees the creatures on its way only when it thinks again, and it looks about 24 yards ahead
    // (GrindTargetValue::IsAboutToAttack). On foot this limit is 3 seconds, as in cmangos, on a mount half of it.
    float maxDelay = sPlayerbotAIConfig.MaxWaitForMove;
    if (bot->IsAlive() && !bot->IsFlying())
    {
        maxDelay = std::min(maxDelay, IN_MILLISECONDS * LOOK_AROUND_DISTANCE / bot->GetSpeed(MOVE_RUN));
    }

    if (delay > maxDelay)
    {
        delay = maxDelay;
    }

    // Not shorter while the bot has a target (cmangos has that switched off too): each new call would cancel the move
    // and send it again, and the bot would jitter on its way.
    if (delay < 0)
    {
        delay = 0;
    }

    botAI->SetNextCheckDelay((uint32)delay);
    if (IsReaction())
    {
        SetDuration((uint32)delay);
    }
}

// similiar to botAI->SetNextCheckDelay() but only stops movement
void MovementAction::SetNextMovementDelay(float delayMillis)
{
    AI_VALUE(LastMovement&, "last movement")
        .Set(bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetOrientation(),
             delayMillis, MovementPriority::MOVEMENT_FORCED);
}

// cmangos MovementAction::Flee: to a member of the group who can help, or else away from the target.
bool MovementAction::Flee(Unit* target)
{
    if (!target)
    {
        target = GetMaster();
    }

    // "runaway" is from the leader of the group. With one on another map the bot would travel there.
    if (!botAI->IsSafe(target))
    {
        target = AI_VALUE(Unit*, "current target");
    }

    if (!target)
    {
        return false;
    }

    EmitDebugMove("Flee", "flee", target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());

    if (!IsMovingAllowed())
    {
        botAI->TellError("I am stuck while fleeing");
        return false;
    }

    LastMovement& lastMove = AI_VALUE(LastMovement&, "last movement");
    uint32 const maxWait = std::max<uint32>(2, sPlayerbotAIConfig.ReturnDelay / IN_MILLISECONDS);
    time_t const now = time(nullptr);
    // From cmangos: one with "kite" that was stopped chooses its next place at once.
    if (lastMove.lastFlee && now - lastMove.lastFlee <= time_t(urand(2, maxWait)) &&
        (bot->isMoving() || !botAI->HasStrategy("kite", BOT_STATE_COMBAT)))
    {
        return bot->isMoving();
    }

    if (Unit* helper = FindFleeTarget(target); helper && MoveNear(helper))
    {
        lastMove.lastFlee = now;
        return true;
    }

    float const distance = botAI->GetRange("flee") * (bot->GetMap()->IsDungeon() && !target->IsPlayer() ? 1.0f : 2.0f);
    FleeManager manager(bot, distance, bot->GetAngle(target) + M_PI);
    if (!manager.isUseful())
    {
        return false;
    }

    float x, y, z;
    if (!manager.CalculateDestination(&x, &y, &z))
    {
        botAI->TellError("Nowhere to flee");
        return false;
    }

    if (!MoveTo(target->GetMapId(), x, y, z))
    {
        return false;
    }

    // From cmangos: one of 50 times it shouts.
    if (!urand(0, 50) && sPlayerbotAIConfig.RandomBotEmote)
    {
        botAI->PlayEmote(urand(0, 1) ? TEXT_EMOTE_FLEE : TEXT_EMOTE_INCOMING);
    }

    lastMove.lastFlee = now;
    return true;
}

// A tank for a bot that is attacked itself. Otherwise healers stay together, ranged stay together, and a bot that is
// hurt goes to a healer. Without any of them, the master.
Unit* MovementAction::FindFleeTarget(Unit* target)
{
    constexpr float MIN_DISTANCE = 5.0f;
    constexpr float MAX_DISTANCE_TO_TANK = 40.0f;

    Group* group = bot->GetGroup();
    if (!group)
    {
        return nullptr;
    }

    Unit* victim = target->CanHaveThreatList() ? target->GetThreatMgr().GetCurrentVictim() : target->GetVictim();
    bool const isTarget = victim == bot;
    bool const isHealer = PlayerbotAI::IsHeal(bot);
    bool const isRanged = PlayerbotAI::IsRanged(bot);
    bool const needsHealer = !isHealer && bot->HealthBelowPct(50);
    float const maxDistance = isTarget ? MAX_DISTANCE_TO_TANK : botAI->GetRange("spell") * 1.5f;
    float const minTargetDistance = botAI->GetRange("spell") / 2.0f + botAI->GetRange("follow");

    auto const isInRange = [&](Player* player)
    {
        if (!player->IsInWorld() || !player->IsAlive() || player->GetMap() != bot->GetMap())
        {
            return false;
        }

        // Not to somebody who stands in the fire.
        PlayerbotAI* playerAI = GET_PLAYERBOT_AI(player);
        if (playerAI && playerAI->GetAiObjectContext()->GetValue<bool>("has area debuff", "self target")->Get())
        {
            return false;
        }

        float const distance = bot->GetExactDist2d(player);
        return distance >= MIN_DISTANCE && distance <= maxDistance;
    };

    std::vector<Player*> helpers;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* player = ref->GetSource();
        if (!player || player == bot || player == GetMaster() || !isInRange(player))
        {
            continue;
        }

        if (isTarget)
        {
            if (PlayerbotAI::IsTank(player))
            {
                helpers.push_back(player);
            }

            continue;
        }

        bool const isWanted = PlayerbotAI::IsHeal(player) ? isHealer || needsHealer
                                                          : isRanged && !isHealer && PlayerbotAI::IsRanged(player);
        if (isWanted && player->GetExactDist2d(target) > minTargetDistance &&
            (needsHealer || player->IsWithinLOSInMap(target)))
        {
            helpers.push_back(player);
        }
    }

    if (!helpers.empty())
    {
        return Acore::Containers::SelectRandomContainerElement(helpers);
    }

    Player* master = GetMaster();
    if (master && master != bot && master != target && isInRange(master) && master->IsWithinLOSInMap(target) &&
        (!isRanged || master->GetExactDist2d(target) > minTargetDistance))
    {
        return master;
    }

    return nullptr;
}

void MovementAction::ClearIdleState()
{
    context->GetValue<time_t>("stay time")->Set(0);
    context->GetValue<PositionMap&>("position")->Get()["random"].Reset();
}

bool MovementAction::RunFromEnemies(Unit* target, bool onlyQuiet)
{
    // Still on its way: MoveTo would refuse the new move, after a look at hundreds of places.
    if (IsWaitingForLastMove(MovementPriority::MOVEMENT_COMBAT))
    {
        return false;
    }

    float const distance = 2.0f * botAI->GetRange("flee");
    FleeManager manager(bot, distance, bot->GetAngle(target) + M_PI);
    if (!manager.isUseful())
    {
        return false;
    }

    // Without a place that is farther from the enemies, the bot at least gets away from the target.
    float x, y, z;
    if (!manager.CalculateDestination(&x, &y, &z, onlyQuiet))
    {
        return !onlyQuiet && MoveAway(target, distance);
    }

    if (!MoveTo(bot->GetMapId(), x, y, z, false, false, false, false, MovementPriority::MOVEMENT_COMBAT))
    {
        return false;
    }

    EmitDebugMove("RunFromEnemies", "mmap", x, y, z);
    return true;
}

bool MovementAction::MoveAway(Unit* target, float distance, bool backwards)
{
    // Still on its way: MoveTo would refuse each of the places below.
    if (!target || (target->GetMapId() == bot->GetMapId() && IsWaitingForLastMove(MovementPriority::MOVEMENT_COMBAT)))
    {
        return false;
    }

    float init_angle = target->GetAngle(bot);
    for (float delta = 0; delta <= M_PI / 2; delta += M_PI / 8)
    {
        float angle = init_angle + delta;
        float dx = bot->GetPositionX() + cos(angle) * distance;
        float dy = bot->GetPositionY() + sin(angle) * distance;
        float dz = bot->GetPositionZ();
        bool exact = true;
        if (!bot->GetMap()->CheckCollisionAndGetValidCoords(bot, bot->GetPositionX(), bot->GetPositionY(),
                                                            bot->GetPositionZ(), dx, dy, dz))
        {
            // disable prediction if position is invalid
            dx = bot->GetPositionX() + cos(angle) * distance;
            dy = bot->GetPositionY() + sin(angle) * distance;
            dz = bot->GetPositionZ();
            exact = false;
        }
        if (MoveTo(target->GetMapId(), dx, dy, dz, false, false, true, exact, MovementPriority::MOVEMENT_COMBAT, false,
                   backwards))
        {
            // Only when the bot starts to move: the rule comes again on every tick.
            EmitDebugMove("MoveAway", backwards ? "backwards" : "mmap", dx, dy, dz);
            return true;
        }
        if (delta == 0)
        {
            continue;
        }
        exact = true;
        angle = init_angle - delta;
        dx = bot->GetPositionX() + cos(angle) * distance;
        dy = bot->GetPositionY() + sin(angle) * distance;
        dz = bot->GetPositionZ();
        if (!bot->GetMap()->CheckCollisionAndGetValidCoords(bot, bot->GetPositionX(), bot->GetPositionY(),
                                                            bot->GetPositionZ(), dx, dy, dz))
        {
            // disable prediction if position is invalid
            dx = bot->GetPositionX() + cos(angle) * distance;
            dy = bot->GetPositionY() + sin(angle) * distance;
            dz = bot->GetPositionZ();
            exact = false;
        }
        if (MoveTo(target->GetMapId(), dx, dy, dz, false, false, true, exact, MovementPriority::MOVEMENT_COMBAT, false,
                   backwards))
        {
            EmitDebugMove("MoveAway", backwards ? "backwards" : "mmap", dx, dy, dz);
            return true;
        }
    }
    return false;
}

// just calculates average position of group and runs away from that position
bool MovementAction::MoveFromGroup(float distance)
{
    if (Group* group = bot->GetGroup())
    {
        float closestDist = FLT_MAX;
        float x = 0.0f;
        float y = 0.0f;
        uint32 count = 0;

        for (GroupReference* gref = group->GetFirstMember(); gref; gref = gref->next())
        {
            Player* player = gref->GetSource();
            // Not one in another copy of the same dungeon.
            if (!botAI->IsSafe(player) || player == bot || !player->IsAlive())
            {
                continue;
            }
            float dist = bot->GetDistance2d(player);
            if (closestDist > dist)
            {
                closestDist = dist;
            }
            x += player->GetPositionX();
            y += player->GetPositionY();
            count++;
        }

        if (count && closestDist < distance)
        {
            x /= count;
            y /= count;
            // x and y are now average position of the group members
            float angle = bot->GetAngle(x, y) + M_PI;
            EmitDebugMove("MoveFromGroup", "mmap", x, y, bot->GetPositionZ());
            return Move(angle, distance - closestDist);
        }
    }
    return false;
}

bool MovementAction::Move(float angle, float distance)
{
    float x = bot->GetPositionX() + cos(angle) * distance;
    float y = bot->GetPositionY() + sin(angle) * distance;

    // TODO do we need GetMapWaterOrGroundLevel() if we're using CheckCollisionAndGetValidCoords() ?
    float z = bot->GetMapWaterOrGroundLevel(x, y, bot->GetPositionZ());
    if (z == -100000.0f || z == -200000.0f)
    {
        z = bot->GetPositionZ();
    }
    if (!bot->GetMap()->CheckCollisionAndGetValidCoords(bot, bot->GetPositionX(), bot->GetPositionY(),
                                                        bot->GetPositionZ(), x, y, z, false))
    {
        return false;
    }

    return MoveTo(bot->GetMapId(), x, y, z);
}

bool MovementAction::GetRandomPointInCone(Position const& origin, float orientation, float halfArc, float minDistance,
                                          float maxDistance, Position& out, float maxBelow, float maxAbove,
                                          uint8 attempts)
{
    constexpr float maxEndOffset = 2.0f;
    constexpr float eyeHeight = 2.0f;

    float const originX = origin.GetPositionX();
    float const originY = origin.GetPositionY();
    float const originZ = origin.GetPositionZ();
    float originGroundZ = originZ;
    bot->UpdateGroundPositionZ(originX, originY, originGroundZ);

    for (uint8 i = 0; i < attempts; ++i)
    {
        float const angle = Position::NormalizeOrientation(orientation + frand(-halfArc, halfArc));
        float const distance = frand(minDistance, maxDistance);
        float const x = originX + distance * std::cos(angle);
        float const y = originY + distance * std::sin(angle);
        float z = originZ;
        bot->UpdateGroundPositionZ(x, y, z);

        float const dz = z - originGroundZ;
        if (dz < -maxBelow || dz > maxAbove)
        {
            continue;
        }

        if (!bot->GetMap()->isInLineOfSight(originX, originY, originZ + eyeHeight, x, y, z + eyeHeight,
                                            bot->GetPhaseMask(), LINEOFSIGHT_ALL_CHECKS,
                                            VMAP::ModelIgnoreFlags::Nothing))
        {
            continue;
        }

        PathGenerator path(bot);
        path.CalculatePath(originX, originY, originZ, x, y, z, false);
        PathType const type = path.GetPathType();
        if (!(type & PATHFIND_NORMAL) ||
            (type & (PATHFIND_NOT_USING_PATH | PATHFIND_NOPATH | PATHFIND_SHORT | PATHFIND_INCOMPLETE)))
        {
            continue;
        }

        G3D::Vector3 const& end = path.GetActualEndPosition();
        if (std::hypot(end.x - x, end.y - y, end.z - z) > maxEndOffset)
        {
            continue;
        }

        out.Relocate(x, y, z);
        return true;
    }

    return false;
}

bool MovementAction::MoveInside(uint32 mapId, float x, float y, float z, float distance, MovementPriority priority)
{
    if (bot->GetDistance2d(x, y) <= distance)
    {
        return false;
    }
    EmitDebugMove("MoveInside", "mmap", x, y, z);
    return MoveNear(mapId, x, y, z, distance, priority);
}

PathResult MovementAction::GeneratePath(float x, float y, float z, uint32 acceptMask, bool forceDestination)
{
    PathResult result;
    PathGenerator gen(bot);
    gen.CalculatePath(x, y, z, forceDestination);
    result.pathType = gen.GetPathType();
    // A path that was not built (invalid coordinates) has the type BLANK and no points.
    result.reachable =
        result.pathType != PATHFIND_BLANK && !gen.GetPath().empty() && !(result.pathType & (~acceptMask));

    // Some platforms are objects without a navmesh: of the Lich King, of Malygos, the decks of the gunships. A straight
    // line is the only way to move there. In the open world such a line goes through hills and walls.
    if (!result.reachable && (result.pathType & PATHFIND_NOT_USING_PATH) && bot->GetMap()->Instanceable())
    {
        result.reachable =
            bot->IsWithinLOS(x, y, z) && std::fabs(bot->GetMapHeight(x, y, z) - z) < PLATFORM_FLOOR_RANGE;
    }

    result.points = gen.GetPath();
    result.actualEnd = gen.GetActualEndPosition();
    result.end = gen.GetEndPosition();
    return result;
}

void MovementAction::DoMovePoint(Unit* unit, float x, float y, float z, bool generatePath, bool backwards)
{
    if (!unit)
    {
        return;
    }

    MotionMaster* mm = unit->GetMotionMaster();
    if (!mm)
    {
        return;
    }

    mm->Clear();
    if (backwards)
    {
        mm->MovePointBackwards(
            /*id*/ 0,
            /*coords*/ x, y, z,
            /*generatePath*/ generatePath,
            /*forceDestination*/ false);
        return;
    }
    else
    {
        mm->MovePoint(
            /*id*/ 0,
            /*coords*/ x, y, z,
            /*forcedMovement*/ FORCED_MOVEMENT_NONE,
            /*speed*/ 0.f,
            /*orientation*/ 0.f,
            /*generatePath*/ generatePath,  // true => terrain path (2d mmap); false => straight spline (3d vmap)
            /*forceDestination*/ false);
    }
}

bool FleeAction::Execute(Event /*event*/)
{
    // From an enemy that is too close (EnemyTooCloseForSpellTrigger) the bot runs, as in cmangos: backwards it is a
    // third slower, and often not faster than a slowed enemy. It goes to the place that is the farthest from all
    // creatures. Where another one would join the fight, it stays and fights.
    Unit* target = AI_VALUE(Unit*, "current target");
    if (target && !bot->GetMap()->IsDungeon())
    {
        return RunFromEnemies(target, true);
    }

    bool const isAttacked = target && target->GetVictim() == bot;
    return MoveAway(target, sPlayerbotAIConfig.FleeDistance, !isAttacked);
}

bool FleeAction::isUseful()
{
    if (bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL) != nullptr)
    {
        return false;
    }

    // Outside a dungeon the bot keeps more distance than that.
    Unit* target = AI_VALUE(Unit*, "current target");
    if (target && target->IsInWorld() && bot->GetMap()->IsDungeon() && !bot->IsWithinMeleeRange(target))
    {
        return false;
    }

    return true;
}

bool FleeFromEnemiesAction::IsNextToTank() const
{
    constexpr float RANGE = 5.0f;
    Group* group = bot->GetGroup();
    for (GroupReference* ref = group ? group->GetFirstMember() : nullptr; ref; ref = ref->next())
    {
        if (Player* member = ref->GetSource())
        {
            if (member != bot && member->IsAlive() && bot->IsWithinDistInMap(member, RANGE) &&
                PlayerbotAI::IsTank(member))
            {
                return true;
            }
        }
    }

    return false;
}

// Not in cmangos: the action can wait some seconds behind a potion, a heal or Vanish. After that the bot is healthy
// again, or its enemies are gone, and it would only turn its back to the last one.
bool FleeFromEnemiesAction::isUseful()
{
    return PanicTrigger(botAI).IsActive() || OutnumberedTrigger(botAI).IsActive();
}

// cmangos MovementAction::Flee, the part for a bot without a group.
bool FleeFromEnemiesAction::Execute(Event event)
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target || !IsMovingAllowed())
    {
        return false;
    }

    LastMovement& lastMove = AI_VALUE(LastMovement&, "last movement");
    float const stepDistance = 2.0f * botAI->GetRange("flee");
    time_t const now = time(nullptr);

    // A hunter keeps its distance to a mob that attacks it, so it looks for the next place sooner.
    time_t const fleeDelay = bot->getClass() == CLASS_HUNTER && target->GetVictim() == bot
                                 ? 1
                                 : urand(2, std::max<uint32>(2, sPlayerbotAIConfig.ReturnDelay / IN_MILLISECONDS));
    if (lastMove.lastFlee && now - lastMove.lastFlee <= fleeDelay)
    {
        if (bot->isMoving())
        {
            return true;
        }

        // Stopped on the way: go on in the same direction.
        WorldPosition& fleeTo = lastMove.lastFleeTo;
        float const left = fleeTo && fleeTo.GetMapId() == bot->GetMapId() ? bot->GetExactDist2d(fleeTo) : 0.0f;
        if (left <= 5.0f)
        {
            return false;
        }

        float const x = bot->GetPositionX() + (fleeTo.GetPositionX() - bot->GetPositionX()) / left * stepDistance;
        float const y = bot->GetPositionY() + (fleeTo.GetPositionY() - bot->GetPositionY()) / left * stepDistance;
        return MoveTo(bot->GetMapId(), x, y, bot->GetPositionZ(), false, false, false, false,
                      MovementPriority::MOVEMENT_COMBAT);
    }

    // In a group to somebody who can help. Without one it stays in a dungeon: other creatures are everywhere.
    Unit* helper = bot->GetGroup() ? FindFleeTarget(target) : nullptr;
    // Next to its tank it is where it wants to be.
    if (!helper && IsNextToTank())
    {
        return false;
    }

    bool const isDungeon = bot->GetMap()->IsDungeon();
    if (!(helper && MoveNear(helper)) && (isDungeon || !RunFromEnemies(target)))
    {
        return false;
    }

    sBotEventCounter.Add(bot, BotEvent::RAN_AWAY);
    std::string enemies;
    for (ObjectGuid const guid : AI_VALUE(GuidVector, "attackers"))
    {
        if (Unit const* enemy = botAI->GetUnit(guid))
        {
            enemies += Acore::StringFormat(" {} (level {}, {:.0f}%)", enemy->GetName(), enemy->GetLevel(),
                                           enemy->GetHealthPct());
        }
    }

    LOG_DEBUG("playerbots", "[Flee] {} (level {}, {:.0f}% health) runs away, {}:{}", bot->GetName(), bot->GetLevel(),
              bot->GetHealthPct(), event.GetSource(), enemies);
    lastMove.lastFlee = now;
    lastMove.lastFleeTo =
        WorldPosition(bot->GetMapId(), lastMove.lastMoveToX, lastMove.lastMoveToY, lastMove.lastMoveToZ);
    return true;
}

bool FleeWithPetAction::Execute(Event /*event*/)
{
    if (bot->GetPet())
    {
        botAI->PetFollow();
    }

    return Flee(AI_VALUE(Unit*, "current target"));
}

bool AvoidAoeAction::isUseful()
{
    GuidVector traps = AI_VALUE(GuidVector, "nearest trap with damage");
    GuidVector triggers = AI_VALUE(GuidVector, "possible triggers");
    return AI_VALUE(Aura*, "area debuff") || !traps.empty() || !triggers.empty() || IsInRing(botAI);
}

bool AvoidAoeAction::Execute(Event /*event*/)
{
    // Case #1: Aura with dynamic object (e.g. rain of fire)
    // Case #2: Trap game object with spell (e.g. lava bomb)
    // Case #3: Trigger npc (e.g. Lesser shadow fissure)
    // Case #4: The cast of an enemy that hits everybody around it (e.g. Fire Nova)
    if (!AvoidAuraWithDynamicObj() && !AvoidGameObjectWithDamage() && !AvoidUnitWithDamageAura() && !AvoidRing())
    {
        return false;
    }

    // The core holds a point move while a cast prevents movement. A case returns false when its move fails, so a failed
    // move does not stop a cast.
    if (bot->IsMovementPreventedByCasting())
    {
        bot->CastStop();
    }

    return true;
}

namespace
{
constexpr float AREA_EXIT_MARGIN = 1.5f;
// Measured from the centre's angle to the bot, so each spot is a longer walk than the one before.
constexpr float AREA_EXIT_ANGLES[] = {0.0f,
                                      float(M_PI) / 4,
                                      -float(M_PI) / 4,
                                      float(M_PI) / 2,
                                      -float(M_PI) / 2,
                                      float(M_PI) * 3 / 4,
                                      -float(M_PI) * 3 / 4,
                                      float(M_PI)};

/// Forgets the oldest ones, and those older than 5 seconds.
void PruneFleeInfo(std::list<FleeInfo>& infoList)
{
    uint32 const curTS = getMSTime();
    while (!infoList.empty() && (infoList.size() > 10 || getMSTimeDiff(infoList.front().timestamp, curTS) > 5000))
    {
        infoList.pop_front();
    }
}
}  // namespace

bool AvoidAoeAction::IsAvoidable(Player* bot, Aura* aura)
{
    // The type: the owner may have changed since the value was calculated.
    if (!aura || aura->IsRemoved() || aura->IsExpired() || !aura->GetOwner() || !aura->GetOwner()->IsInWorld() ||
        aura->GetType() != DYNOBJ_AURA_TYPE ||
        sPlayerbotAIConfig.AoeAvoidSpellWhitelist.contains(aura->GetSpellInfo()->Id))
    {
        return false;
    }

    DynamicObject* area = aura->GetDynobjOwner();
    return area && area->IsInWorld() && area->GetRadius() &&
           area->GetRadius() <= sPlayerbotAIConfig.MaxAoeAvoidRadius && bot->GetDistance(area) <= area->GetRadius();
}

bool AvoidAoeAction::IsInRing(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    RingCast const ring = botAI->GetAiObjectContext()->GetValue<RingCast>("ring cast")->Get();
    Unit* caster = ring.caster ? botAI->GetUnit(ring.caster) : nullptr;
    Spell* spell = caster ? caster->GetCurrentSpell(CURRENT_GENERIC_SPELL) : nullptr;
    float const left = caster ? ring.range - bot->GetExactDist2d(caster) : 0.0f;
    if (left <= 0.0f || !spell || spell->GetSpellInfo()->Id != ring.spellId)
    {
        return false;
    }

    // On its way out it goes on.
    float const time = (left + AREA_EXIT_MARGIN) / bot->GetSpeed(MOVE_RUN) * IN_MILLISECONDS;
    return bot->isMoving() || time <= spell->GetCastTimeRemaining();
}

bool AvoidAoeAction::AvoidRing()
{
    if (!IsInRing(botAI) || !IsMovingAllowed() || IsWaitingForLastMove(MovementPriority::MOVEMENT_COMBAT))
    {
        return false;
    }

    RingCast const ring = AI_VALUE(RingCast, "ring cast");
    Unit const* caster = botAI->GetUnit(ring.caster);
    if (!caster || !StepOutOfArea(caster->GetPosition(), ring.range, {}, 1 * IN_MILLISECONDS, /*isAnyRange*/ true))
    {
        return false;
    }

    SpellInfo const* spell = sSpellMgr->GetSpellInfo(ring.spellId);
    LOG_DEBUG("playerbots", "[Ring] {} steps out of {} ({}) of {}, range {:.0f}", bot->GetName(),
              spell->SpellName[LOCALE_enUS], ring.spellId, caster->GetName(), ring.range);
    if (sPlayerbotAIConfig.TellWhenAvoidAoe && lastTellTimer < time(nullptr) - 10)
    {
        lastTellTimer = time(nullptr);
        bot->Say("I'm avoiding " + std::string(spell->SpellName[LOCALE_enUS]) + " - [Ring]", LANG_UNIVERSAL);
    }
    return true;
}

bool AvoidAoeAction::AvoidAuraWithDynamicObj()
{
    Aura* aura = AI_VALUE(Aura*, "area debuff");
    if (!IsAvoidable(bot, aura))
    {
        return false;
    }

    SpellInfo const* spellInfo = aura->GetSpellInfo();
    DynamicObject* dynOwner = aura->GetDynobjOwner();
    float radius = dynOwner->GetRadius();
    std::ostringstream name;
    name << spellInfo->SpellName[LOCALE_enUS];  // << "] (aura)";
    // Both moves below are refused while the last combat move still runs; skip their searches.
    if (!IsMovingAllowed() || IsWaitingForLastMove(MovementPriority::MOVEMENT_COMBAT))
    {
        return false;
    }
    // The same reach test as the in-cloud check above (GetDistance less both object sizes).
    float const edge = radius + bot->GetObjectSize() + dynOwner->GetObjectSize();
    std::vector<Position> const clouds = EncounterHelpers::GetDynamicObjectPositions(
        bot, bot->GetExactDist(dynOwner) + 2 * edge + AREA_EXIT_MARGIN, dynOwner->GetSpellId());
    if (StepOutOfArea(dynOwner->GetPosition(), edge, clouds) || FleePosition(dynOwner->GetPosition(), radius))
    {
        if (sPlayerbotAIConfig.TellWhenAvoidAoe && lastTellTimer < time(NULL) - 10)
        {
            lastTellTimer = time(NULL);
            std::ostringstream out;
            out << "I'm avoiding " << name.str() << " (" << spellInfo->Id << ")" << " Radius " << radius << " - [Aura]";
            bot->Say(out.str(), LANG_UNIVERSAL);
        }
        return true;
    }
    return false;
}

bool AvoidAoeAction::AvoidGameObjectWithDamage()
{
    GuidVector traps = AI_VALUE(GuidVector, "nearest trap with damage");
    if (traps.empty())
    {
        return false;
    }
    for (ObjectGuid& guid : traps)
    {
        GameObject* go = botAI->GetGameObject(guid);
        if (!go || !go->IsInWorld())
        {
            continue;
        }
        if (go->GetGoType() != GAMEOBJECT_TYPE_TRAP)
        {
            continue;
        }
        GameObjectTemplate const* goInfo = go->GetGOInfo();
        if (!goInfo)
        {
            continue;
        }
        // 0 trap with no despawn after cast. 1 trap despawns after cast. 2 bomb casts on spawn.
        if (goInfo->trap.type != 0)
        {
            continue;
        }

        uint32 spellId = goInfo->trap.spellId;
        if (!spellId)
        {
            continue;
        }

        if (sPlayerbotAIConfig.AoeAvoidSpellWhitelist.find(spellId) != sPlayerbotAIConfig.AoeAvoidSpellWhitelist.end())
        {
            continue;
        }

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (!spellInfo || spellInfo->IsPositive())
        {
            continue;
        }

        float radius = (float)goInfo->trap.diameter / 2 + go->GetCombatReach();
        if (!radius || radius > sPlayerbotAIConfig.MaxAoeAvoidRadius)
        {
            continue;
        }

        if (bot->GetDistance(go) > radius)
        {
            continue;
        }
        std::ostringstream name;
        name << spellInfo->SpellName[LOCALE_enUS];  // << "] (object)";
        if (FleePosition(go->GetPosition(), radius))
        {
            if (sPlayerbotAIConfig.TellWhenAvoidAoe && lastTellTimer < time(NULL) - 10)
            {
                lastTellTimer = time(NULL);
                std::ostringstream out;
                out << "I'm avoiding " << name.str() << " (" << spellInfo->Id << ")" << " Radius " << radius
                    << " - [Trap]";
                bot->Say(out.str(), LANG_UNIVERSAL);
            }
            return true;
        }
    }
    return false;
}

/// What a trigger creature casts again and again.
static std::vector<SpellInfo const*> GetPeriodicSpells(Unit const* unit)
{
    std::vector<SpellInfo const*> spells;
    for (AuraType const type : {SPELL_AURA_PERIODIC_TRIGGER_SPELL, SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE})
    {
        for (AuraEffect const* effect : unit->GetAuraEffectsByType(type))
        {
            if (SpellInfo const* spell =
                    sSpellMgr->GetSpellInfo(effect->GetSpellInfo()->Effects[effect->GetEffIndex()].TriggerSpell))
            {
                spells.push_back(spell);
            }
        }
    }

    return spells;
}

bool AvoidAoeAction::AvoidUnitWithDamageAura()
{
    for (ObjectGuid const guid : AI_VALUE(GuidVector, "possible triggers"))
    {
        Unit* unit = botAI->GetUnit(guid);
        if (!unit || !unit->IsInWorld() || !unit->HasUnitFlag(UNIT_FLAG_NOT_SELECTABLE))
        {
            continue;
        }

        // The bot stays in an area of the whitelist, but the next one can hurt it.
        std::vector<SpellInfo const*> const spells = GetPeriodicSpells(unit);
        if (std::ranges::any_of(spells, [](SpellInfo const* spell)
                                { return sPlayerbotAIConfig.AoeAvoidSpellWhitelist.contains(spell->Id); }))
        {
            continue;
        }

        for (SpellInfo const* spell : spells)
        {
            for (SpellEffectInfo const& effect : spell->Effects)
            {
                if (effect.Effect != SPELL_EFFECT_SCHOOL_DAMAGE)
                {
                    continue;
                }

                float const radius = effect.CalcRadius();
                if (!radius || radius > sPlayerbotAIConfig.MaxAoeAvoidRadius || bot->GetDistance(unit) > radius ||
                    !FleePosition(unit->GetPosition(), radius))
                {
                    continue;
                }

                if (sPlayerbotAIConfig.TellWhenAvoidAoe && lastTellTimer < time(nullptr) - 10)
                {
                    lastTellTimer = time(nullptr);
                    std::ostringstream out;
                    out << "I'm avoiding " << spell->SpellName[LOCALE_enUS] << " (" << spell->Id << ") Radius "
                        << radius << " - [Unit Trigger]";
                    bot->Say(out.str(), LANG_UNIVERSAL);
                }
                return true;
            }
        }
    }

    return false;
}

Position MovementAction::BestPositionForMeleeToFlee(Position pos, float radius)
{
    Unit* currentTarget = AI_VALUE(Unit*, "current target");
    std::vector<CheckAngle> possibleAngles;
    if (currentTarget)
    {
        // Normally, move to left or right is the best position
        bool isTanking =
            (!currentTarget->isFrozen() && !currentTarget->HasRootAura()) && (currentTarget->GetVictim() == bot);
        float angle = bot->GetAngle(currentTarget);
        float angleLeft = angle + (float)M_PI / 2;
        float angleRight = angle - (float)M_PI / 2;
        possibleAngles.push_back({angleLeft, false});
        possibleAngles.push_back({angleRight, false});
        possibleAngles.push_back({angle, true});
        if (isTanking)
        {
            possibleAngles.push_back({angle + (float)M_PI, false});
            possibleAngles.push_back({bot->GetAngle(&pos) - (float)M_PI, false});
        }
    }
    else
    {
        float angleTo = bot->GetAngle(&pos) - (float)M_PI;
        possibleAngles.push_back({angleTo, false});
    }
    float farestDis = 0.0f;
    Position bestPos;
    for (CheckAngle& checkAngle : possibleAngles)
    {
        float angle = checkAngle.angle;
        std::list<FleeInfo>& infoList = AI_VALUE(std::list<FleeInfo>&, "recently flee info");
        if (!CheckLastFlee(angle, infoList))
        {
            continue;
        }
        bool strict = checkAngle.strict;
        float fleeDis = std::min(radius + 1.0f, sPlayerbotAIConfig.FleeDistance);
        float dx = bot->GetPositionX() + cos(angle) * fleeDis;
        float dy = bot->GetPositionY() + sin(angle) * fleeDis;
        float dz = bot->GetPositionZ();
        if (!bot->GetMap()->CheckCollisionAndGetValidCoords(bot, bot->GetPositionX(), bot->GetPositionY(),
                                                            bot->GetPositionZ(), dx, dy, dz))
        {
            continue;
        }
        Position fleePos{dx, dy, dz};
        if (strict && currentTarget &&
            fleePos.GetExactDist(currentTarget) - currentTarget->GetCombatReach() >
                sPlayerbotAIConfig.TooCloseDistance &&
            bot->IsWithinMeleeRange(currentTarget))
        {
            continue;
        }
        if (pos.GetExactDist(fleePos) > farestDis)
        {
            farestDis = pos.GetExactDist(fleePos);
            bestPos = fleePos;
        }
    }
    if (farestDis > 0.0f)
    {
        return bestPos;
    }
    return Position();
}

Position MovementAction::BestPositionForRangedToFlee(Position pos, float radius)
{
    Unit* currentTarget = AI_VALUE(Unit*, "current target");
    std::vector<CheckAngle> possibleAngles;
    float angleToTarget = 0.0f;
    float angleFleeFromCenter = bot->GetAngle(&pos) - (float)M_PI;
    if (currentTarget)
    {
        // Normally, move to left or right is the best position
        angleToTarget = bot->GetAngle(currentTarget);
        float angleLeft = angleToTarget + (float)M_PI / 2;
        float angleRight = angleToTarget - (float)M_PI / 2;
        possibleAngles.push_back({angleLeft, false});
        possibleAngles.push_back({angleRight, false});
        possibleAngles.push_back({angleToTarget + (float)M_PI, true});
        possibleAngles.push_back({angleToTarget, true});
        possibleAngles.push_back({angleFleeFromCenter, true});
    }
    else
    {
        possibleAngles.push_back({angleFleeFromCenter, false});
    }
    float farestDis = 0.0f;
    Position bestPos;
    for (CheckAngle& checkAngle : possibleAngles)
    {
        float angle = checkAngle.angle;
        std::list<FleeInfo>& infoList = AI_VALUE(std::list<FleeInfo>&, "recently flee info");
        if (!CheckLastFlee(angle, infoList))
        {
            continue;
        }
        bool strict = checkAngle.strict;
        float fleeDis = std::min(radius + 1.0f, sPlayerbotAIConfig.FleeDistance);
        float dx = bot->GetPositionX() + cos(angle) * fleeDis;
        float dy = bot->GetPositionY() + sin(angle) * fleeDis;
        float dz = bot->GetPositionZ();
        if (!bot->GetMap()->CheckCollisionAndGetValidCoords(bot, bot->GetPositionX(), bot->GetPositionY(),
                                                            bot->GetPositionZ(), dx, dy, dz))
        {
            continue;
        }
        Position fleePos{dx, dy, dz};
        if (strict && currentTarget &&
            fleePos.GetExactDist(currentTarget) - currentTarget->GetCombatReach() > sPlayerbotAIConfig.SpellDistance)
        {
            continue;
        }
        if (strict && currentTarget &&
            fleePos.GetExactDist(currentTarget) - currentTarget->GetCombatReach() <
                (sPlayerbotAIConfig.TooCloseDistance))
        {
            continue;
        }

        if (pos.GetExactDist(fleePos) > farestDis)
        {
            farestDis = pos.GetExactDist(fleePos);
            bestPos = fleePos;
        }
    }
    if (farestDis > 0.0f)
    {
        return bestPos;
    }
    return Position();
}

bool MovementAction::FleePosition(Position pos, float radius, uint32 minInterval)
{
    std::list<FleeInfo>& infoList = AI_VALUE(std::list<FleeInfo>&, "recently flee info");

    if (!infoList.empty() && GetMSTimeDiffToNow(infoList.back().timestamp) < minInterval)
    {
        return false;
    }

    Position bestPos;
    if (PlayerbotAI::IsMelee(bot))
    {
        bestPos = BestPositionForMeleeToFlee(pos, radius);
    }
    else
    {
        bestPos = BestPositionForRangedToFlee(pos, radius);
    }
    if (bestPos != Position())
    {
        EmitDebugMove("FleePosition", "mmap", bestPos.GetPositionX(), bestPos.GetPositionY(), bestPos.GetPositionZ());
        if (MoveTo(bot->GetMapId(), bestPos.GetPositionX(), bestPos.GetPositionY(), bestPos.GetPositionZ(), false,
                   false, true, false, MovementPriority::MOVEMENT_COMBAT))
        {
            RecordFlee(pos, radius, bot->GetAngle(&bestPos));
            return true;
        }
    }
    return false;
}

bool MovementAction::StepOutOfArea(Position const& centre, float radius, std::vector<Position> const& otherAreas,
                                   uint32 minInterval, bool isAnyRange)
{
    // FleePosition steps at most 5 yd from the bot and never checks the spot against the area, so from
    // near the centre it often ends inside.
    std::list<FleeInfo>& infoList = AI_VALUE(std::list<FleeInfo>&, "recently flee info");
    if (!infoList.empty() && GetMSTimeDiffToNow(infoList.back().timestamp) < minInterval)
    {
        return false;
    }

    float const exitDistance = radius + AREA_EXIT_MARGIN;
    Unit* target = AI_VALUE(Unit*, "current target");
    bool const melee = PlayerbotAI::IsMelee(bot);
    // A tank backs away from its target, which follows it and keeps facing away from the group. A tank bot
    // counts even while it has lost aggro for a moment (a tank swap, a pet's taunt), so it never steps toward
    // the target; other melee count only while the target attacks them and can follow them.
    bool const tanking =
        target && melee &&
        (PlayerbotAI::IsTank(bot) || (target->GetVictim() == bot && !target->isFrozen() && !target->HasRootAura()));
    // On the centre every spot is the same walk; start away from the target instead of at angle 0.
    float const base = target && centre.GetExactDist2d(bot) < 0.5f ? target->GetAngle(bot) : centre.GetAngle(bot);

    auto const fits = [&](Position const& spot)
    {
        if (std::any_of(otherAreas.begin(), otherAreas.end(),
                        [&](Position const& other) { return other.GetExactDist(spot) < radius; }) ||
            !CheckLastFlee(bot->GetAngle(&spot), infoList))
        {
            return false;
        }

        if (target && melee)
        {
            // Melee take only spots on their side of the target: the tank doesn't walk through the boss and
            // turn it on the group, and melee behind it don't step round to its front.
            float turn = Position::NormalizeOrientation(target->GetAngle(&spot) - target->GetAngle(bot));
            if (turn > float(M_PI))
            {
                turn = 2 * float(M_PI) - turn;
            }
            if (turn > float(M_PI) / 2 + 0.01f)
            {
                return false;
            }
            // The tank also steps no closer to its target, which follows it; other melee stay in reach.
            return tanking ? spot.GetExactDist2d(target) >= bot->GetExactDist2d(target)
                           : spot.GetExactDist(target) <= bot->GetMeleeRange(target);
        }
        if (target)
        {
            float const reach = spot.GetExactDist(target) - target->GetCombatReach();
            return isAnyRange ||
                   (reach <= sPlayerbotAIConfig.SpellDistance && reach >= sPlayerbotAIConfig.TooCloseDistance);
        }
        return true;
    };

    for (float offset : AREA_EXIT_ANGLES)
    {
        float x = centre.GetPositionX() + std::cos(base + offset) * exitDistance;
        float y = centre.GetPositionY() + std::sin(base + offset) * exitDistance;
        float z = bot->GetPositionZ();
        Position spot(x, y, z);
        if (!fits(spot) || !bot->GetMap()->CheckCollisionAndGetValidCoords(
                               bot, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), x, y, z))
        {
            continue;
        }

        // The collision check follows the path mesh, which can run down a steep side past a cliff edge. A step
        // out of a cloud stays on the same ground: nothing steeper than 45 degrees up or down from the bot.
        if (std::abs(z - bot->GetPositionZ()) > bot->GetExactDist2d(x, y))
        {
            continue;
        }

        // A wall can cut the spot short, so check it again where it ended up.
        spot.Relocate(x, y, z);
        if (spot.GetExactDist(centre) < radius || !fits(spot))
        {
            continue;
        }

        if (MoveTo(bot->GetMapId(), x, y, z, false, false, true, false, MovementPriority::MOVEMENT_COMBAT))
        {
            RecordFlee(centre, radius, bot->GetAngle(&spot));
            return true;
        }
    }
    return false;
}

void MovementAction::RecordFlee(Position const& pos, float radius, float angle)
{
    std::list<FleeInfo>& infoList = AI_VALUE(std::list<FleeInfo>&, "recently flee info");
    PruneFleeInfo(infoList);
    infoList.push_back({pos, radius, angle, getMSTime()});
}

bool MovementAction::CheckLastFlee(float curAngle, std::list<FleeInfo>& infoList)
{
    uint32 curTS = getMSTime();
    curAngle = Position::NormalizeOrientation(curAngle);
    PruneFleeInfo(infoList);
    for (FleeInfo& info : infoList)
    {
        // more than 5 sec
        if (getMSTimeDiff(info.timestamp, curTS) > 5000)
        {
            continue;
        }
        // Back into the direction that the bot came from.
        float const turn = Position::NormalizeOrientation(info.angle + float(M_PI) - curAngle);
        if (std::min(turn, 2.0f * float(M_PI) - turn) < float(M_PI) / 4.0f)
        {
            return false;
        }
    }
    return true;
}

bool CombatFormationMoveAction::isUseful()
{
    // Else it walks to the better place and back to its own one, without an end.
    if (botAI->HasStrategy("stay", botAI->GetState()))
    {
        return false;
    }

    if (lastMoveTimer && GetMSTimeDiffToNow(uint32(lastMoveTimer)) < uint32(moveInterval))
    {
        return false;
    }

    if (bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL) != nullptr)
    {
        return false;
    }

    return true;
}

bool CombatFormationMoveAction::Execute(Event /*event*/)
{
    float dis = AI_VALUE(float, "disperse distance");
    if (dis <= 0.0f)
    {
        return false;
    }
    Player* playerToLeave = NearestGroupMember(dis);
    if (playerToLeave && bot->GetExactDist(playerToLeave) < dis)
    {
        if (FleePosition(playerToLeave->GetPosition(), dis))
        {
            lastMoveTimer = getMSTime();
        }
    }
    return false;
}

float CombatFormationMoveAction::AverageGroupAngle(Unit* from, bool ranged, bool self)
{
    Group* group = bot->GetGroup();
    if (!from || !group)
    {
        return 0.0f;
    }
    // float average = 0.0f;
    float sumX = 0.0f;
    float sumY = 0.0f;
    int cnt = 0;
    Group::MemberSlotList const& groupSlot = group->GetMemberSlots();
    for (Group::member_citerator itr = groupSlot.begin(); itr != groupSlot.end(); itr++)
    {
        Player* member = ObjectAccessor::FindPlayer(itr->guid);
        if (!botAI->IsSafe(member))
        {
            continue;
        }

        if (!self && member == bot)
        {
            continue;
        }

        if (ranged && !PlayerbotAI::IsRanged(member))
        {
            continue;
        }

        if (!member->IsAlive() || member->IsCharmed() ||
            ServerFacade::instance().GetDistance2d(bot, member) > sPlayerbotAIConfig.SightDistance)
        {
            continue;
        }

        cnt++;
        sumX += member->GetPositionX() - from->GetPositionX();
        sumY += member->GetPositionY() - from->GetPositionY();
    }
    if (cnt == 0)
    {
        return 0.0f;
    }

    return atan2(sumY, sumX);
}

Position CombatFormationMoveAction::GetNearestPosition(std::vector<Position> const& positions)
{
    return *std::min_element(positions.begin(), positions.end(), [this](Position const& left, Position const& right)
                             { return bot->GetExactDist(left) < bot->GetExactDist(right); });
}

// The distance for GetNearPoint, which adds the combat reach of the target.
float CombatFormationMoveAction::GetTurnDistance(Unit* target)
{
    float const meleeRange = bot->GetMeleeRange(target);
    float distance = bot->GetExactDist2d(target);

    // The straight walk around the target comes closer to it. Keep the distance of the point where the walk ends.
    if (bot->isMoving())
    {
        float const endDistance = target->GetExactDist2d(&AI_VALUE(LastMovement&, "last movement").lastMoveShort);
        if (endDistance <= meleeRange)
        {
            distance = std::max(distance, endDistance);
        }
    }

    // At less than half the melee range, the target moves backward.
    return std::max(distance, meleeRange / 2.0f) - target->GetCombatReach();
}

// Walks to the nearer of the two angles around the target, and keeps the distance.
bool CombatFormationMoveAction::MoveRoundTarget(Unit* target, float angle1, float angle2)
{
    float const distance = GetTurnDistance(target);
    std::list<FleeInfo>& infoList = AI_VALUE(std::list<FleeInfo>&, "recently flee info");
    std::vector<Position> places;
    for (float const angle : {angle1, angle2})
    {
        float x, y, z;
        target->GetNearPoint(bot, x, y, z, 0.0f, distance, angle);
        if (!bot->GetMap()->CheckCollisionAndGetValidCoords(bot, bot->GetPositionX(), bot->GetPositionY(),
                                                            bot->GetPositionZ(), x, y, z))
        {
            continue;
        }

        Position const place(x, y, z);
        if (CheckLastFlee(bot->GetAngle(&place), infoList))
        {
            places.push_back(place);
        }
    }

    if (places.empty())
    {
        return false;
    }

    Position const nearest = GetNearestPosition(places);
    // A duplicate means that the walk to this point goes on. Then "reach melee" must not replace it.
    return MoveTo(bot->GetMapId(), nearest.GetPositionX(), nearest.GetPositionY(), nearest.GetPositionZ(), false, false,
                  false, true, MovementPriority::MOVEMENT_COMBAT) ||
           (bot->isMoving() && IsDuplicateMove(nearest.GetPositionX(), nearest.GetPositionY(), nearest.GetPositionZ()));
}

Player* CombatFormationMoveAction::NearestGroupMember(float dis)
{
    float nearestDis = 10000.0f;
    Player* result = nullptr;
    Group* group = bot->GetGroup();
    if (!group)
    {
        return result;
    }
    Group::MemberSlotList const& groupSlot = group->GetMemberSlots();
    for (Group::member_citerator itr = groupSlot.begin(); itr != groupSlot.end(); itr++)
    {
        Player* member = ObjectAccessor::FindPlayer(itr->guid);
        if (!botAI->IsSafe(member) || !member->IsAlive() || member == bot || member->IsCharmed() ||
            ServerFacade::instance().GetDistance2d(bot, member) > dis)
        {
            continue;
        }
        if (nearestDis > bot->GetExactDist(member))
        {
            result = member;
            nearestDis = bot->GetExactDist(member);
        }
    }
    return result;
}

bool TankFaceAction::Execute(Event /*event*/)
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target)
    {
        return false;
    }

    if (!bot->GetGroup())
    {
        return false;
    }

    if (!bot->IsWithinMeleeRange(target) || target->isMoving())
    {
        return false;
    }

    if (!AI_VALUE2(bool, "has aggro", "current target"))
    {
        return false;
    }

    float averageAngle = AverageGroupAngle(target, true);

    if (averageAngle == 0.0f)
    {
        return false;
    }

    float deltaAngle = Position::NormalizeOrientation(averageAngle - target->GetAngle(bot));
    if (deltaAngle > M_PI)
    {
        deltaAngle -= 2.0f * M_PI;  // -PI..PI
    }

    float tolerable = M_PI_2;

    if (fabs(deltaAngle) > tolerable)
    {
        return false;
    }

    float goodAngle1 = Position::NormalizeOrientation(averageAngle + M_PI * 3 / 5);
    float goodAngle2 = Position::NormalizeOrientation(averageAngle - M_PI * 3 / 5);

    return MoveRoundTarget(target, goodAngle1, goodAngle2);
}

bool RearFlankAction::isUseful()
{
    Unit const* target = GetTarget();
    if (!target)
    {
        return false;
    }

    // Need to double the front angle check to account for mirrored angle.
    bool inFront = target->HasInArc(2.f * minAngle, bot);
    // Rear check does not need to double this angle as the logic is inverted
    // and we are subtracting from 2pi.
    bool inRear = !target->HasInArc((2.f * M_PI) - maxAngle, bot);

    return inFront || inRear;
}

bool RearFlankAction::Execute(Event /*event*/)
{
    Unit const* target = GetTarget();
    if (!target)
    {
        return false;
    }

    float angle = frand(minAngle, maxAngle);
    float baseDistance = bot->GetMeleeRange(target) * 0.5f;
    Position leftFlank = target->GetPosition();
    Position rightFlank = target->GetPosition();
    Position* destination = nullptr;
    leftFlank.RelocatePolarOffset(angle, baseDistance + distance);
    rightFlank.RelocatePolarOffset(-angle, baseDistance + distance);

    if (bot->GetExactDist2d(leftFlank) < bot->GetExactDist2d(rightFlank))
    {
        destination = &leftFlank;
    }
    else
    {
        destination = &rightFlank;
    }

    return MoveTo(bot->GetMapId(), destination->GetPositionX(), destination->GetPositionY(),
                  destination->GetPositionZ(), false, false, false, true, MovementPriority::MOVEMENT_COMBAT);
}

Unit* BossRearFlankAction::GetTarget()
{
    return AI_VALUE2(Unit*, "find target", bossName);
}

bool DisperseSetAction::Execute(Event event)
{
    constexpr float MAX_DISTANCE = 100.0f;
    constexpr float STEP = 1.0f;

    std::string const text = event.getParam();
    float const old = AI_VALUE(float, "disperse distance");
    auto const setDistance = [this](float distance, std::string const& answer)
    {
        SET_AI_VALUE(float, "disperse distance", distance);
        PlayerbotRepository::instance().Save(botAI);
        botAI->TellMasterNoFacing(Acore::StringFormat("{} {:g}", answer, distance));
        return true;
    };

    if (text == "disable")
    {
        RESET_AI_VALUE(float, "disperse distance");
        PlayerbotRepository::instance().Save(botAI);
        botAI->TellMasterNoFacing("Disable disperse");
        return true;
    }

    if (text == "enable" || text == "reset")
    {
        return setDistance(
            PlayerbotAI::IsMelee(bot) ? DEFAULT_DISPERSE_DISTANCE_MELEE : DEFAULT_DISPERSE_DISTANCE_RANGED,
            "Enable disperse distance");
    }

    if ((text == "increase" || text == "decrease") && old <= 0.0f)
    {
        botAI->TellMasterNoFacing("Enable disperse first");
        return true;
    }

    if (text == "increase")
    {
        return setDistance(std::min(old + STEP, MAX_DISTANCE), "Increase disperse distance to");
    }

    if (text == "decrease")
    {
        return setDistance(old > STEP ? old - STEP : old, "Decrease disperse distance to");
    }

    if (text.starts_with("set"))
    {
        float distance = 0.0f;
        if (sscanf(text.c_str(), "set %f", &distance) == 1 && distance >= 0.0f && distance <= MAX_DISTANCE)
        {
            return setDistance(distance, "Set disperse distance to");
        }

        botAI->TellMasterNoFacing(Acore::StringFormat("Use a disperse distance from 0 to {:g}", MAX_DISTANCE));
        return true;
    }

    std::string usage = "Usage: disperse [enable | disable | increase | decrease | set {distance}]";
    if (old > 0.0f)
    {
        usage += Acore::StringFormat(" (Current disperse distance: {:g})", old);
    }

    botAI->TellMasterNoFacing(usage);
    return true;
}

bool RunAwayAction::Execute(Event /*event*/)
{
    return Flee(AI_VALUE(Unit*, "group leader"));
}

bool MoveToLootAction::Execute(Event /*event*/)
{
    LootObjectStack* availableLoot = AI_VALUE(LootObjectStack*, "available loot");
    if (availableLoot->IsLootPending() || bot->GetLootGUID())
    {
        lootWatchGuid.Clear();
        return false;
    }

    LootObject loot = AI_VALUE(LootObject, "loot target");
    if (!loot.IsLootPossible(bot))
    {
        lootWatchGuid.Clear();
        return false;
    }

    WorldObject* target = loot.GetWorldObject(bot);
    if (!target)
    {
        return false;
    }

    float const distance = bot->GetDistance(target);
    uint32 const nowMs = getMSTime();

    constexpr uint32 evalGapMs = 10000;  // longer than the slowest out-of-combat tick (1-3 s)
    // give up on a target after 5s without progress, on the way around a hill or a wall later
    bool const isInSight = bot->IsWithinLOSInMap(target);
    uint32 const noProgressMs = isInSight ? 5000 : 15000;
    constexpr float reachedMargin = 2.0f;  // near-target distance jitter margin

    if (loot.guid != lootWatchGuid || nowMs - lootWatchLastEvalMs > evalGapMs)
    {
        lootWatchGuid = loot.guid;
        lootWatchDistance = distance;
        lootWatchMs = nowMs;
    }
    else if (distance < lootWatchDistance - 0.5f)
    {
        lootWatchDistance = distance;
        lootWatchMs = nowMs;
    }
    lootWatchLastEvalMs = nowMs;

    // Drop a target the bot is not getting closer to (blocked path, pulled elsewhere), so the next
    // pickup chooses a closer reachable one.
    if (distance > sPlayerbotAIConfig.ContactDistance + reachedMargin && nowMs - lootWatchMs >= noProgressMs)
    {
        availableLoot->DeferLoot(loot.guid);
        if (AI_VALUE(LootObject, "loot target").guid == loot.guid)
        {
            context->GetValue<LootObject>("loot target")->Set(LootObject());
        }
        lootWatchGuid.Clear();
        return false;
    }

    // From cmangos: MoveNear only knows places in sight of the bot.
    if (!isInSight)
    {
        return MoveTo(target->GetMapId(), target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
    }

    // MoveNear adds the size of a creature. An object has none there, so the bot stood on top of it.
    return MoveNear(target,
                    target->IsGameObject() ? LootObject::GetPlaceDistance(target) : sPlayerbotAIConfig.ContactDistance);
}

bool SetFacingTargetAction::Execute(Event /*event*/)
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target)
    {
        return false;
    }

    if (bot->HasUnitState(UNIT_STATE_IN_FLIGHT))
    {
        return true;
    }

    ServerFacade::instance().SetFacingTo(bot, target);
    botAI->SetNextCheckDelay(sPlayerbotAIConfig.ReactDelay);
    return true;
}

bool SetFacingTargetAction::isUseful()
{
    return !AI_VALUE2(bool, "facing", "current target");
}

bool SetFacingTargetAction::isPossible()
{
    if (bot->isFrozen() || bot->IsPolymorphed() || (bot->isDead() && !bot->HasPlayerFlag(PLAYER_FLAGS_GHOST)) ||
        bot->GetMovementMgr().IsBeingTeleported() || bot->HasConfuseAura() || bot->IsCharmed() || bot->HasStunAura() ||
        bot->IsInFlight() || bot->HasUnitState(UNIT_STATE_LOST_CONTROL))
    {
        return false;
    }

    return true;
}

bool SetBehindTargetAction::Execute(Event /*event*/)
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target)
    {
        return false;
    }

    if (target->GetVictim() == bot)
    {
        return false;
    }

    if (!bot->IsWithinMeleeRange(target) || target->isMoving())
    {
        return false;
    }

    float deltaAngle = Position::NormalizeOrientation(target->GetOrientation() - target->GetAngle(bot));
    if (deltaAngle > M_PI)
    {
        deltaAngle -= 2.0f * M_PI;  // -PI..PI
    }

    float tolerable = M_PI_2;

    if (fabs(deltaAngle) > tolerable)
    {
        return false;
    }

    float goodAngle1 = Position::NormalizeOrientation(target->GetOrientation() + M_PI * 3 / 5);
    float goodAngle2 = Position::NormalizeOrientation(target->GetOrientation() - M_PI * 3 / 5);

    return MoveRoundTarget(target, goodAngle1, goodAngle2);
}

bool MoveOutOfCollisionAction::Execute(Event /*event*/)
{
    // As in cmangos: a point on the ground that the bot can reach.
    float const distance = botAI->GetRange("follow");
    for (int i = 0; i < 3; ++i)
    {
        float const angle = frand(0.0f, 2.0f * float(M_PI));
        float x = bot->GetPositionX() + std::cos(angle) * distance;
        float y = bot->GetPositionY() + std::sin(angle) * distance;
        float z = bot->GetPositionZ();
        if (bot->GetMap()->CheckCollisionAndGetValidCoords(bot, bot->GetPositionX(), bot->GetPositionY(),
                                                           bot->GetPositionZ(), x, y, z))
        {
            return MoveTo(bot->GetMapId(), x, y, z);
        }
    }

    return false;
}

bool MoveOutOfCollisionAction::isUseful()
{
    // do not avoid collision on vehicle
    if (botAI->IsInVehicle() || botAI->HasStrategy("stay", botAI->GetState()))
    {
        return false;
    }

    // Only where a player can see it, and not in a crowd (cmangos).
    return AI_VALUE2(bool, "collision", "self target") &&
           AI_VALUE(GuidVector, "nearest friendly players").size() < 15 &&
           !AI_VALUE(GuidVector, "nearest non bot players").empty();
}

bool MoveRandomAction::Execute(Event /*event*/)
{
    float distance = sPlayerbotAIConfig.TooCloseDistance + urand(10, 30);

    Map* map = bot->GetMap();
    for (int i = 0; i < 3; ++i)
    {
        float x = bot->GetPositionX();
        float y = bot->GetPositionY();
        float z = bot->GetPositionZ();
        float const angle = frand(0.0f, 2.0f * float(M_PI));
        float const step = frand(0.0f, distance);
        x += step * std::cos(angle);
        y += step * std::sin(angle);

        if (!bot->GetMap()->CheckCollisionAndGetValidCoords(bot, bot->GetPositionX(), bot->GetPositionY(),
                                                            bot->GetPositionZ(), x, y, z))
        {
            continue;
        }
        if (map->IsInWater(bot->GetPhaseMask(), x, y, z, bot->GetCollisionHeight()))
        {
            continue;
        }

        bool moved = MoveTo(bot->GetMapId(), x, y, z, false, false, false, true);
        if (moved)
        {
            return true;
        }
    }

    return false;
}

bool MoveInsideAction::Execute(Event /*event*/)
{
    return MoveInside(bot->GetMapId(), x, y, bot->GetPositionZ(), distance);
}

bool RotateAroundTheCenterPointAction::Execute(Event /*event*/)
{
    uint32 next_point = GetCurrWaypoint();
    if (MoveTo(bot->GetMapId(), waypoints[next_point].first, waypoints[next_point].second, bot->GetPositionZ(), false,
               false, false, false, MovementPriority::MOVEMENT_COMBAT))
    {
        call_counters += 1;
        return true;
    }
    return false;
}

bool MoveFromGroupAction::Execute(Event event)
{
    float distance = atoi(event.getParam().c_str());
    if (!distance)
    {
        distance = 20.0f;  // flee distance from config is too small for this
    }
    return MoveFromGroup(distance);
}

bool MoveAwayFromCreatureAction::Execute(Event /*event*/)
{
    GuidVector targets = AI_VALUE(GuidVector, "nearest npcs");

    // Find all creatures with the specified Id
    std::vector<Unit*> creatures;
    for (auto const& guid : targets)
    {
        Unit* unit = botAI->GetUnit(guid);
        if (unit && unit->IsAlive() && unit->GetEntry() == creatureId)
        {
            creatures.push_back(unit);
        }
    }

    if (creatures.empty())
    {
        return false;
    }

    // Search for a safe position
    const int directions = 8;
    const float increment = 3.0f;
    float bestX = bot->GetPositionX();
    float bestY = bot->GetPositionY();
    float bestZ = bot->GetPositionZ();
    float maxSafetyScore = -1.0f;

    for (int i = 0; i < directions; ++i)
    {
        float angle = (i * 2 * M_PI) / directions;
        for (float distance = increment; distance <= 30.0f; distance += increment)
        {
            float moveX = bot->GetPositionX() + distance * cos(angle);
            float moveY = bot->GetPositionY() + distance * sin(angle);
            float moveZ = bot->GetPositionZ();

            // Check creature distance constraints
            bool isSafeFromCreatures = true;
            float minCreatureDist = std::numeric_limits<float>::max();
            for (Unit* creature : creatures)
            {
                float dist = creature->GetExactDist2d(moveX, moveY);
                if (dist < range)
                {
                    isSafeFromCreatures = false;
                    break;
                }
                if (dist < minCreatureDist)
                {
                    minCreatureDist = dist;
                }
            }

            if (isSafeFromCreatures && bot->IsWithinLOS(moveX, moveY, moveZ))
            {
                // A simple safety score: the minimum distance to any creature. Higher is better.
                if (minCreatureDist > maxSafetyScore)
                {
                    maxSafetyScore = minCreatureDist;
                    bestX = moveX;
                    bestY = moveY;
                    bestZ = moveZ;
                }
            }
        }
    }

    // Move to the best position found
    if (maxSafetyScore > 0.0f)
    {
        return MoveTo(bot->GetMapId(), bestX, bestY, bestZ, false, false, false, false,
                      MovementPriority::MOVEMENT_COMBAT);
    }

    return false;
}

bool MoveAwayFromCreatureAction::isPossible()
{
    return bot->CanFreeMove();
}

bool MoveAwayFromPlayerWithDebuffAction::Execute(Event /*event*/)
{
    Group* const group = bot->GetGroup();

    if (!group)
    {
        return false;
    }

    std::vector<Player*> debuffedPlayers;

    for (GroupReference* gref = group->GetFirstMember(); gref; gref = gref->next())
    {
        Player* player = gref->GetSource();
        if (botAI->IsSafe(player) && player->IsAlive() && player->HasAura(spellId))
        {
            debuffedPlayers.push_back(player);
        }
    }

    if (debuffedPlayers.empty())
    {
        return false;
    }

    // Search for a safe position
    const int directions = 8;
    const float increment = 3.0f;
    float bestX = bot->GetPositionX();
    float bestY = bot->GetPositionY();
    float bestZ = bot->GetPositionZ();
    float maxSafetyScore = -1.0f;

    for (int i = 0; i < directions; ++i)
    {
        float angle = (i * 2 * M_PI) / directions;
        for (float distance = increment; distance <= (range + 5.0f); distance += increment)
        {
            float moveX = bot->GetPositionX() + distance * cos(angle);
            float moveY = bot->GetPositionY() + distance * sin(angle);
            float moveZ = bot->GetPositionZ();

            // Check creature distance constraints
            bool isSafeFromDebuffedPlayer = true;
            float minDebuffedPlayerDistance = std::numeric_limits<float>::max();
            for (Unit* debuffedPlayer : debuffedPlayers)
            {
                float dist = debuffedPlayer->GetExactDist2d(moveX, moveY);
                if (dist < range)
                {
                    isSafeFromDebuffedPlayer = false;
                    break;
                }
                if (dist < minDebuffedPlayerDistance)
                {
                    minDebuffedPlayerDistance = dist;
                }
            }

            if (isSafeFromDebuffedPlayer && bot->IsWithinLOS(moveX, moveY, moveZ))
            {
                // A simple safety score: the minimum distance to any debuffed player. Higher is better.
                if (minDebuffedPlayerDistance > maxSafetyScore)
                {
                    maxSafetyScore = minDebuffedPlayerDistance;
                    bestX = moveX;
                    bestY = moveY;
                    bestZ = moveZ;
                }
            }
        }
    }

    // Move to the best position found
    if (maxSafetyScore > 0.0f)
    {
        return MoveTo(bot->GetMapId(), bestX, bestY, bestZ, false, false, false, false,
                      MovementPriority::MOVEMENT_COMBAT, true);
    }

    return false;
}

bool MoveAwayFromPlayerWithDebuffAction::isPossible()
{
    return bot->CanFreeMove();
}
