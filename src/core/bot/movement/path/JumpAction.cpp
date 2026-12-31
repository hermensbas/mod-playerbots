/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "JumpAction.h"
#include "Event.h"
#include "LastMovementValue.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "Playerbots.h"
#include <cmath>
#include <limits>

namespace
{
// A jump for the look of it does not go down a cliff.
constexpr float JUMP_DROP_MAX = 3.0f;
// Against a slope a jump ends at once.
constexpr float JUMP_TIME_MIN = 0.4f;
// The bot must be able to walk back to where it jumped off, so that it does not end behind a fence or under a bridge.
constexpr float JUMP_WAY_BACK_MAX = 20.0f;
// How much longer a jump may make the way of a bot that walks.
constexpr float JUMP_DETOUR_MAX = 2.0f;
}  // namespace

bool JumpAction::isUseful()
{
    if (!bot->IsInWorld() || !bot->IsAlive() || !bot->IsStandState() || !botAI->CanMove())
    {
        return false;
    }

    // In the air the bot is already on a jump, or on its way down.
    if (bot->IsOnParabolicSpline() || bot->IsFlying() || bot->Unit::IsFalling() || bot->GetTransport() ||
        bot->GetVehicle() || botAI->TouchesWater() || bot->IsNonMeleeSpellCast(false) || bot->GetLootGUID() ||
        AI_VALUE(WorldPosition, "fish spot"))
    {
        return false;
    }

    // The client of a player who lets its own character play would not know about the jump.
    return !IsSelfBot(bot);
}

JumpArc JumpAction::GetArc(float angle, float speed, bool isOnItsWay) const
{
    WorldPosition const start(bot);
    JumpArc const arc = JumpArc::Jump(bot, start, angle, speed, JUMP_DROP_MAX);
    if (arc.GetTime() < JUMP_TIME_MIN || arc.IsInLiquid())
    {
        return {};
    }

    WorldPosition const& landing = arc.GetLanding();
    if (!isOnItsWay)
    {
        return GetWalkLength(landing, start) <= JUMP_WAY_BACK_MAX ? arc : JumpArc();
    }

    // The jump of a bot on its way must lead on along that way.
    G3D::Vector3 const end = bot->movespline->FinalDestination();
    WorldPosition const goal(start.GetMapId(), end.x, end.y, end.z);
    float const wayLeft = GetWalkLength(landing, goal);
    if (wayLeft == std::numeric_limits<float>::max() ||
        start.GetExactDist(&landing) + wayLeft > GetWalkLength(start, goal) + JUMP_DETOUR_MAX)
    {
        return {};
    }

    return arc;
}

bool JumpAction::Execute(Event event)
{
    std::string const options = event.getParam().empty() ? getQualifier() : event.getParam();
    bool const isRandom = options == "r" || options == "random";
    bool isBackward = options == "b" || options == "back";
    bool isInPlace = !isRandom && !isBackward && options != "f" && options != "forward";

    MotionMaster* motionMaster = bot->GetMotionMaster();
    MovementGeneratorType const movement = motionMaster->GetCurrentMovementGeneratorType();
    bool const isMoving = !bot->movespline->Finalized();
    bool const canGoOn =
        movement == POINT_MOTION_TYPE || movement == FOLLOW_MOTION_TYPE || movement == CHASE_MOTION_TYPE;
    if (isMoving && (!canGoOn || bot->HasUnitMovementFlag(MOVEMENTFLAG_BACKWARD)))
    {
        return false;
    }

    if (isRandom)
    {
        isInPlace = !isMoving && !bot->IsMounted() && frand(0.0f, 1.0f) < sPlayerbotAIConfig.JumpInPlaceChance;
        isBackward = !isMoving && !isInPlace && frand(0.0f, 1.0f) < sPlayerbotAIConfig.JumpBackwardChance;
    }

    // In cmangos a bot on its way stops, jumps, and starts to walk again. Here it jumps forward and goes on, as a
    // player does.
    float const angle = bot->GetOrientation();
    JumpArc arc;
    if ((!isInPlace || isMoving) && !botAI->HasStrategy("stay", botAI->GetState()))
    {
        float const speed = isBackward ? bot->GetSpeed(MOVE_RUN_BACK)
                            : isMoving ? bot->movespline->Velocity()
                                       : bot->GetSpeed(MOVE_RUN);
        arc = GetArc(isBackward ? angle + float(M_PI) : angle, speed, isMoving && !isBackward);
        isInPlace = isInPlace && arc.IsEmpty();
    }

    // It still goes a little forward, and could end on a platform next to the bot that no way leads down from.
    if (isInPlace)
    {
        arc = GetArc(angle, 0.0f, false);
    }

    if (arc.IsEmpty())
    {
        return false;
    }

    WorldPosition const& landing = arc.GetLanding();
    LOG_DEBUG("playerbots", "[Jump] {} jumps {}{} at ({:.0f},{:.0f},{:.0f}) map {}, {:.1f} yards, {:.1f} down",
              bot->GetName(),
              isInPlace    ? "in place"
              : isBackward ? "back"
                           : "forward",
              isMoving ? " on its way" : "", bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
              bot->GetMapId(), bot->GetExactDist2d(&landing), bot->GetPositionZ() - landing.GetPositionZ());

    // In cmangos the bot sends the packets of a player that jumps. A client shows those later than the moves of the
    // core: the bot stood still first, and it was put back after the landing.
    G3D::Vector3 const goal = bot->movespline->FinalDestination();
    bool const isWalking = G3D::fuzzyEq(bot->movespline->Velocity(), bot->GetSpeed(MOVE_WALK));
    if (isBackward)
    {
        // The way of the bot ends here, so it does not wait for its arrival.
        motionMaster->Clear();
        LastMovement& lastMove = AI_VALUE(LastMovement&, "last movement");
        lastMove.msTime = 0;
        lastMove.lastdelayTime = 0.0f;
    }

    // The core does the jump first, and then goes on with the move below it. Only a move to a point has to be given
    // again: it would end with the jump.
    arc.Fly(bot, isBackward ? JumpArc::Facing::BACK : JumpArc::Facing::AHEAD);
    if (isMoving && !isBackward && movement == POINT_MOTION_TYPE)
    {
        motionMaster->MovePoint(0, goal.x, goal.y, goal.z, isWalking ? FORCED_MOVEMENT_WALK : FORCED_MOVEMENT_RUN, 0.0f,
                                0.0f, true, false);
    }

    return true;
}
