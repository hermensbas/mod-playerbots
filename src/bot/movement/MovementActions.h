/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_MOVEMENTACTIONS_H
#define PLAYERBOTS_MOVEMENTACTIONS_H

#include "Action.h"
#include "LastMovementValue.h"
#include "PathGenerator.h"
#include "PlayerbotAIConfig.h"
#include <cmath>
#include <vector>

class Player;
class PlayerbotAI;
class Unit;
class WorldObject;

struct Position;

#define ANGLE_45_DEG (static_cast<float>(M_PI) / 4.f)
#define ANGLE_90_DEG M_PI_2
#define ANGLE_120_DEG (2.f * static_cast<float>(M_PI) / 3.f)

// Default acceptable path types for GeneratePath
constexpr uint32 DEFAULT_PATH_ACCEPT_MASK = PATHFIND_NORMAL | PATHFIND_INCOMPLETE;
constexpr uint32 RELAXED_PATH_ACCEPT_MASK = PATHFIND_NORMAL | PATHFIND_INCOMPLETE | PATHFIND_FARFROMPOLY;

/// A path that was found, and whether it reaches the goal.
struct PathResult
{
    Movement::PointsArray points;
    G3D::Vector3 actualEnd;
    G3D::Vector3 end;
    PathType pathType;
    bool reachable;
};

/// The base of all movement: walking, long journeys, jumps, ships and running away.
class MovementAction : public Action
{
public:
    MovementAction(PlayerbotAI* botAI, std::string const name);

    bool IsMovement() const override { return true; }

    // From cmangos: an order of the player to move or to attack breaks off what the bot does.
    bool ShouldReactionInterruptCast() const override { return true; }
    bool ShouldReactionInterruptMovement() const override { return true; }

    // A paused bot (see BotActivity) goes on along its way, with a step from time to time. False without a way to go.
    static bool MinimalMove(PlayerbotAI* botAI);

protected:
    // Emit a one-line trace describing the imminent movement. No-op
    // unless the bot has the "debug move" non-combat strategy.
    // Subclasses (e.g. NewRpgBaseAction) may override to append richer
    // context such as RPG status and target name. Optional `extra`
    // is appended verbatim (use it to attach hop labels like
    // "node:Stormwind innkeeper" or fallback reasons).
    virtual void EmitDebugMove(char const* method, char const* generator, float x, float y, float z,
                               char const* extra = nullptr);

    bool JumpTo(uint32 mapId, float x, float y, float z, MovementPriority priority = MovementPriority::MOVEMENT_NORMAL);
    // Jump down a ledge when that makes the way to `dest` much shorter, or first go to the edge.
    bool JumpDown(WorldPosition const& dest, MovementPriority priority = MovementPriority::MOVEMENT_NORMAL);
    bool IsJumpPlanned(WorldPosition const& dest);
    bool PlanJump(WorldPosition const& dest);
    // The length of the way on foot, or the largest number without a complete way.
    float GetWalkLength(WorldPosition const& start, WorldPosition const& end) const;
    bool MoveNear(uint32 mapId, float x, float y, float z, float distance = sPlayerbotAIConfig.ContactDistance,
                  MovementPriority priority = MovementPriority::MOVEMENT_NORMAL);
    // A short move, for fights; a trip is JourneyTo. The bot goes on thinking on its way: it can use instant spells and
    // choose another target, and a move with a higher priority takes over. A channelled spell ends first, and then the
    // bot walks. `exact_waypoint`: also in a straight line, to a point that the bot sees. The strategies of dungeons
    // and raids need all of this. `idle`, `react` and `normal_only` do nothing. To another map it is a trip.
    bool MoveTo(uint32 mapId, float x, float y, float z, bool idle = false, bool react = false,
                bool normal_only = false, bool exact_waypoint = false,
                MovementPriority priority = MovementPriority::MOVEMENT_NORMAL, bool lessDelay = false,
                bool backwards = false);
    bool MoveTo(WorldObject* target, float distance = 0.0f,
                MovementPriority priority = MovementPriority::MOVEMENT_NORMAL);
    bool MoveNear(WorldObject* target, float distance = sPlayerbotAIConfig.ContactDistance,
                  MovementPriority priority = MovementPriority::MOVEMENT_NORMAL);
    float GetFollowAngle();
    bool Follow(Unit* target);
    bool Follow(Unit* target, float distance, float angle);
    // For a bot that a spell holds in the air (BotMovementFlags::IsFloating).
    bool FloatTo(Unit* target, float distance, MovementPriority priority);
    bool ReachCombatTo(Unit* target, float distance = 0.0f);
    float MoveDelay(float distance, bool backwards = false);
    void WaitForReach(float distance);
    void SetNextMovementDelay(float delayMillis);
    bool IsMovingAllowed(WorldObject* target);
    bool IsDuplicateMove(float x, float y, float z);
    bool IsWaitingForLastMove(MovementPriority priority);
    // In cmangos a bot does not think during the cooldown after a spell. Here it can walk then: not away from the hurt
    // member that it just came to. Else it steps back and forth at the edge of its range.
    bool IsHealingFromHere();
    bool IsMovingAllowed();
    bool Flee(Unit* target);
    Unit* FindFleeTarget(Unit* target);
    void ClearIdleState();
    // Runs two times the flee range to the place that is farthest from all enemies.
    bool RunFromEnemies(Unit* target, bool onlyQuiet = false);
    bool MoveAway(Unit* target, float distance = sPlayerbotAIConfig.FleeDistance, bool backwards = false);
    bool MoveFromGroup(float distance);
    bool Move(float angle, float distance);
    bool GetRandomPointInCone(Position const& origin, float orientation, float halfArc, float minDistance,
                              float maxDistance, Position& out, float maxBelow = 3.0f, float maxAbove = 3.0f,
                              uint8 attempts = 8);
    bool MoveInside(uint32 mapId, float x, float y, float z, float distance = sPlayerbotAIConfig.FollowDistance,
                    MovementPriority priority = MovementPriority::MOVEMENT_NORMAL);
    void CreateWp(Player* wpOwner, float x, float y, float z, float o, uint32 entry, bool important = false);
    Position BestPositionForMeleeToFlee(Position pos, float radius);
    Position BestPositionForRangedToFlee(Position pos, float radius);
    bool FleePosition(Position pos, float radius, uint32 minInterval = 1000);
    bool StepOutOfArea(Position const& centre, float radius, std::vector<Position> const& otherAreas = {},
                       uint32 minInterval = 1000, bool isAnyRange = false);
    void RecordFlee(Position const& pos, float radius, float angle);
    bool CheckLastFlee(float curAngle, std::list<FleeInfo>& infoList);

    PathResult GeneratePath(float x, float y, float z, uint32 acceptMask = DEFAULT_PATH_ACCEPT_MASK,
                            bool forceDestination = false);

    // A trip of any length, also to another continent; MoveTo2 of cmangos, where each move is one. The way goes over
    // the travel nodes, with flights, ships, lifts and portals. The bot does not think until the end of the move or
    // for some seconds, which saves time, and breaks off a channelled spell. In a fight and for a step use MoveTo.
    bool JourneyTo(WorldPosition const& endPos, bool idle = false, bool react = false, bool noPath = false);
    bool JourneyTo(uint32 mapId, float x, float y, float z, bool idle = false, bool react = false, bool noPath = false);

    // Routing brain. Reuses the last long path when it still leads to roughly
    // the same destination; otherwise picks node-graph routing for cross-map /
    // long-distance and navmesh routing otherwise. Returns an EMPTY path on
    // pathfinding failure (never fabricates a 1-point path).
    TravelPath ResolveMovePath(WorldPosition const& startPosition, WorldPosition const& endPosition, Unit* mover,
                               LastMovement& lastMove);
    // Plays back the already-computed point path with MoveSplinePath
    // (usePath=true) to avoid the engine re-generating it and freezing the bot.
    // False when no point of the path can be reached: nothing was sent.
    bool DispatchMovement(TravelPath movePath, bool generatePath, bool masterWalking);
    // Handles the cross-continent legs: static GO portals, area triggers,
    // transports, flight paths and teleport spells (e.g. hearthstone).
    bool HandleSpecialMovement(TravelPath& path);
    bool LeaveTransport(TravelPath& path);
    // Resolve the controlling unit (the bot, or the vehicle it controls).
    Unit* GetMover(Player* bot);

    // Flying on the own mount. True when the bot flies.
    bool FlyDirect(WorldPosition const& startPosition, WorldPosition const& endPosition, TravelPath lastPath,
                   bool noWayOnFoot = false);

    // Cross-continent leg helpers.
    static bool UseTaxi(PlayerbotAI* botAI, uint32 entry, bool needNpc);

protected:
    /// A direction to try when the bot runs away.
    struct CheckAngle
    {
        float angle;
        bool strict;
    };

private:
    void DoMovePoint(Unit* unit, float x, float y, float z, bool generatePath, bool backwards);
};

/// The bot runs away from its enemy.
class FleeAction : public MovementAction
{
public:
    FleeAction(PlayerbotAI* botAI) : MovementAction(botAI, "flee") {}

    bool Execute(Event event) override;
    bool isUseful() override;
};

/// Runs away from the enemies around the bot, step by step, until they give up. FleeAction is only a step back from the
/// target.
class FleeFromEnemiesAction : public MovementAction
{
public:
    FleeFromEnemiesAction(PlayerbotAI* botAI) : MovementAction(botAI, "flee from enemies") {}

    bool Execute(Event event) override;

private:
    bool IsNextToTank() const;
};

/// The bot runs away and calls its pet back.
class FleeWithPetAction : public MovementAction
{
public:
    FleeWithPetAction(PlayerbotAI* botAI) : MovementAction(botAI, "flee with pet") {}

    bool Execute(Event event) override;
};

/// The bot leaves fire, traps and other harmful places on the ground.
class AvoidAoeAction : public MovementAction
{
public:
    AvoidAoeAction(PlayerbotAI* botAI) : MovementAction(botAI, "avoid aoe") {}

    // Whether this is a harmful area on the ground, not on the whitelist and not too large to leave it.
    static bool IsAvoidable(Player* bot, Aura* aura);
    // Whether the bot stands in the ring of a cast (RingCastValue), and can get out of it in time.
    static bool IsInRing(PlayerbotAI* botAI);

    bool isUseful() override;
    bool Execute(Event event) override;
    // It does that itself, and only when it has found a place to go to.
    bool ShouldReactionInterruptCast() const override { return false; }
    bool ShouldReactionInterruptMovement() const override { return false; }

protected:
    bool AvoidAuraWithDynamicObj();
    bool AvoidGameObjectWithDamage();
    bool AvoidUnitWithDamageAura();
    bool AvoidRing();
    time_t lastTellTimer = 0;
};

/// In a fight the bots keep some distance from each other.
class CombatFormationMoveAction : public MovementAction
{
public:
    CombatFormationMoveAction(PlayerbotAI* botAI, std::string name = "combat formation move", int moveInterval = 1000)
        : MovementAction(botAI, name), moveInterval(moveInterval)
    {
    }

    bool isUseful() override;
    bool Execute(Event event) override;

protected:
    Player* NearestGroupMember(float dis = sPlayerbotAIConfig.SightDistance);
    float AverageGroupAngle(Unit* from, bool ranged = false, bool self = false);
    // `positions`: at least one.
    Position GetNearestPosition(std::vector<Position> const& positions);
    float GetTurnDistance(Unit* target);
    bool MoveRoundTarget(Unit* target, float angle1, float angle2);
    int lastMoveTimer = 0;
    int moveInterval;
};

/// A tank turns its enemy away from the group.
class TankFaceAction : public CombatFormationMoveAction
{
public:
    TankFaceAction(PlayerbotAI* botAI) : CombatFormationMoveAction(botAI, "tank face") {}

    bool Execute(Event event) override;
};

/// The bot goes to the side of a large enemy, away from its mouth and its tail.
class RearFlankAction : public MovementAction
{
    // 90 degree minimum angle prevents any frontal cleaves/breaths and avoids parry-hasting the current target.
    // 120 degree maximum angle leaves a 120 degree symmetrical cone at the tail end which is usually enough to avoid
    // tail swipes. Some dragons or mobs may have different danger zone angles, override if needed.
public:
    RearFlankAction(PlayerbotAI* botAI, float distance = 0.0f, float minAngle = ANGLE_90_DEG,
                    float maxAngle = ANGLE_120_DEG, std::string const& name = "rear flank")
        : MovementAction(botAI, name)
    {
        this->distance = distance;
        this->minAngle = minAngle;
        this->maxAngle = maxAngle;
    }

    std::string const GetTargetName() override { return "current target"; };
    bool Execute(Event event) override;
    bool isUseful() override;

protected:
    float distance, minAngle, maxAngle;
};

/// The same at one boss with this name.
class BossRearFlankAction : public RearFlankAction
{
public:
    BossRearFlankAction(PlayerbotAI* botAI, std::string bossName, float distance = 0.0f, float minAngle = ANGLE_90_DEG,
                        float maxAngle = ANGLE_120_DEG)
        : RearFlankAction(botAI, distance, minAngle, maxAngle, bossName + " rear flank"), bossName(std::move(bossName))
    {
    }

    Unit* GetTarget() override;

protected:
    const std::string bossName;
};

/// The order "disperse": how far apart the bots stand in a fight.
class DisperseSetAction : public Action
{
public:
    DisperseSetAction(PlayerbotAI* botAI, std::string const name = "disperse set") : Action(botAI, name) {}

    bool Execute(Event event) override;
    float DEFAULT_DISPERSE_DISTANCE_RANGED = 5.0f;
    float DEFAULT_DISPERSE_DISTANCE_MELEE = 2.0f;
};

/// The bot runs away from its leader.
class RunAwayAction : public MovementAction
{
public:
    RunAwayAction(PlayerbotAI* botAI) : MovementAction(botAI, "runaway") {}

    bool Execute(Event event) override;
};

/// The bot walks to something that it can loot.
class MoveToLootAction : public MovementAction
{
public:
    MoveToLootAction(PlayerbotAI* botAI) : MovementAction(botAI, "move to loot") {}

    bool Execute(Event event) override;

private:
    // Progress watchdog: stop chasing a loot target we are not actually getting closer to.
    ObjectGuid lootWatchGuid;
    float lootWatchDistance = -1.0f;
    uint32 lootWatchMs = 0;
    uint32 lootWatchLastEvalMs = 0;
};

/// The bot turns to its enemy.
class SetFacingTargetAction : public Action
{
public:
    SetFacingTargetAction(PlayerbotAI* botAI) : Action(botAI, "set facing") {}

    bool Execute(Event event) override;
    bool isUseful() override;
    bool isPossible() override;
};

/// The bot goes behind its enemy.
class SetBehindTargetAction : public CombatFormationMoveAction
{
public:
    SetBehindTargetAction(PlayerbotAI* botAI) : CombatFormationMoveAction(botAI, "set behind") {}

    bool Execute(Event event) override;
};

/// The bot steps aside when it stands inside somebody else.
class MoveOutOfCollisionAction : public MovementAction
{
public:
    MoveOutOfCollisionAction(PlayerbotAI* botAI) : MovementAction(botAI, "move out of collision") {}

    bool Execute(Event event) override;
    bool isUseful() override;
};

/// The bot walks to a random point near it.
class MoveRandomAction : public MovementAction
{
public:
    MoveRandomAction(PlayerbotAI* botAI) : MovementAction(botAI, "move random") {}

    bool Execute(Event event) override;
};

/// The bot walks into a circle around a point.
class MoveInsideAction : public MovementAction
{
public:
    MoveInsideAction(PlayerbotAI* botAI, float x, float y, float distance = 5.0f) : MovementAction(botAI, "move inside")
    {
        this->x = x;
        this->y = y;
        this->distance = distance;
    }
    virtual bool Execute(Event event);

protected:
    float x, y, distance;
};

/// The bot walks around a point in a circle.
class RotateAroundTheCenterPointAction : public MovementAction
{
public:
    RotateAroundTheCenterPointAction(PlayerbotAI* botAI, std::string name, float center_x, float center_y,
                                     float radius = 40.0f, uint32 intervals = 16, bool clockwise = true,
                                     float start_angle = 0)
        : MovementAction(botAI, name)
    {
        this->center_x = center_x;
        this->center_y = center_y;
        this->radius = radius;
        this->intervals = intervals;
        this->clockwise = clockwise;
        this->call_counters = 0;
        for (uint32 i = 0; i < intervals; i++)
        {
            float angle = start_angle + 2 * M_PI * i / intervals;
            waypoints.push_back(std::make_pair(center_x + cos(angle) * radius, center_y + sin(angle) * radius));
        }
    }
    virtual bool Execute(Event event);

protected:
    virtual uint32 GetCurrWaypoint() { return 0; }
    uint32 FindNearestWaypoint();
    float center_x, center_y, radius;
    uint32 intervals, call_counters;
    bool clockwise;
    std::vector<std::pair<float, float>> waypoints;
};

/// The bot walks away from its group.
class MoveFromGroupAction : public MovementAction
{
public:
    MoveFromGroupAction(PlayerbotAI* botAI, std::string const name = "move from group") : MovementAction(botAI, name) {}

    bool Execute(Event event) override;
};

/// The bot walks away from a kind of creature.
class MoveAwayFromCreatureAction : public MovementAction
{
public:
    MoveAwayFromCreatureAction(PlayerbotAI* botAI, std::string name, uint32 creatureId, float range)
        : MovementAction(botAI, name), creatureId(creatureId), range(range)
    {
    }

    bool Execute(Event event) override;
    bool isPossible() override;

private:
    uint32 creatureId;
    float range;
};

/// The bot walks away from members of the group with a certain debuff.
class MoveAwayFromPlayerWithDebuffAction : public MovementAction
{
public:
    MoveAwayFromPlayerWithDebuffAction(PlayerbotAI* botAI, std::string name, uint32 spellId, float range)
        : MovementAction(botAI, name), spellId(spellId), range(range)
    {
    }

    bool Execute(Event event) override;
    bool isPossible() override;

private:
    uint32 spellId;
    float range;
};

#endif
