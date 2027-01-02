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
    /// The action with this name.
    MovementAction(PlayerbotAI* botAI, std::string const name);

    /// Yes.
    bool IsMovement() const override { return true; }

    /// From cmangos: an order of the player to move or to attack breaks off what the bot does.
    bool ShouldReactionInterruptCast() const override { return true; }
    /// Yes: something urgent may stop it.
    bool ShouldReactionInterruptMovement() const override { return true; }

    /// A paused bot (see BotActivity) goes on along its way, with a step from time to time. False without a way to go.
    static bool MinimalMove(PlayerbotAI* botAI);

protected:
    /// Emit a one-line trace describing the imminent movement. No-op
    /// unless the bot has the "debug move" non-combat strategy.
    /// Subclasses (e.g. NewRpgBaseAction) may override to append richer
    /// context such as RPG status and target name. Optional `extra`
    /// is appended verbatim (use it to attach hop labels like
    /// "node:Stormwind innkeeper" or fallback reasons).
    virtual void EmitDebugMove(char const* method, char const* generator, float x, float y, float z,
                               char const* extra = nullptr);

    /// Jumps there, in a curve.
    bool JumpTo(uint32 mapId, float x, float y, float z, MovementPriority priority = MovementPriority::MOVEMENT_NORMAL);
    /// Jump down a ledge when that makes the way to `dest` much shorter, or first go to the edge.
    bool JumpDown(WorldPosition const& dest, MovementPriority priority = MovementPriority::MOVEMENT_NORMAL);
    /// From a rock, a fence or another small thing that no walk leads off: jumps to the ground beside it.
    bool JumpOffSmallPlace();
    /// Has the bot planned a jump that brings it nearer to this place?
    bool IsJumpPlanned(WorldPosition const& dest);
    /// Looks for a place from where a jump saves a long way.
    /// @return true when there is one
    bool PlanJump(WorldPosition const& dest);
    /// The length of the way on foot, or the largest number without a complete way.
    float GetWalkLength(WorldPosition const& start, WorldPosition const& end) const;
    /// Goes near this place, from any side.
    bool MoveNear(uint32 mapId, float x, float y, float z, float distance = sPlayerbotAIConfig.ContactDistance,
                  MovementPriority priority = MovementPriority::MOVEMENT_NORMAL);
    /// A short move, for fights; a trip is JourneyTo. The bot goes on thinking on its way: it can use instant spells
    /// and choose another target, and a move with a higher priority takes over. A channelled spell ends first, and then
    /// the bot walks. `exact_waypoint`: also in a straight line, to a point that the bot sees. The strategies of
    /// dungeons and raids need all of this. `idle`, `react` and `normal_only` do nothing. To another map it is a trip.
    bool MoveTo(uint32 mapId, float x, float y, float z, bool idle = false, bool react = false,
                bool normal_only = false, bool exact_waypoint = false,
                MovementPriority priority = MovementPriority::MOVEMENT_NORMAL, bool lessDelay = false,
                bool backwards = false);
    /// Goes to this one, as near as `distance`.
    bool MoveTo(WorldObject* target, float distance = 0.0f,
                MovementPriority priority = MovementPriority::MOVEMENT_NORMAL);
    /// Goes near this one, from any side.
    bool MoveNear(WorldObject* target, float distance = sPlayerbotAIConfig.ContactDistance,
                  MovementPriority priority = MovementPriority::MOVEMENT_NORMAL);
    /// The side on which the bot follows, so that not all walk at the same place.
    float GetFollowAngle();
    /// Follows this one, with the usual distance.
    bool Follow(Unit* target);
    /// Follows this one, with this distance and on this side.
    bool Follow(Unit* target, float distance, float angle);
    /// For a bot that a spell holds in the air (BotMovementFlags::IsFloating).
    bool FloatTo(Unit* target, float distance, MovementPriority priority);
    /// Goes to an enemy that may move, up to this distance.
    bool ReachCombatTo(Unit* target, float distance = 0.0f);
    /// How long this way takes, in seconds.
    float MoveDelay(float distance, bool backwards = false);
    /// Waits as long as this way takes, but not too long.
    void WaitForReach(float distance);
    /// Holds other movements back for this time.
    void SetNextMovementDelay(float delayMillis);
    /// May the bot walk to this one: is it on this map, and is the bot free to move?
    bool IsMovingAllowed(WorldObject* target);
    /// Is the bot already on its way to this place?
    bool IsDuplicateMove(float x, float y, float z);
    /// Is a movement of the same or a higher importance still going on?
    bool IsWaitingForLastMove(MovementPriority priority);
    /// In cmangos a bot does not think during the cooldown after a spell. Here it can walk then: not away from the hurt
    /// member that it just came to. Else it steps back and forth at the edge of its range.
    bool IsHealingFromHere();
    /// Can the bot walk now?
    bool IsMovingAllowed();
    /// Runs away from this one: to a tank, a healer, or just away.
    bool Flee(Unit* target);
    /// To whom the bot runs: a tank, somebody who fights from a distance, or its master.
    Unit* FindFleeTarget(Unit* target);
    /// Forgets that the bot stood still.
    void ClearIdleState();
    /// Runs two times the flee range to the place that is farthest from all enemies.
    bool RunFromEnemies(Unit* target, bool onlyQuiet = false);
    /// Goes away from this one. `backwards`: looks at it all the time.
    bool MoveAway(Unit* target, float distance = sPlayerbotAIConfig.FleeDistance, bool backwards = false);
    /// Goes away from the nearest member of its group.
    bool MoveFromGroup(float distance);
    /// Goes this far in this direction, as far as it is free.
    bool Move(float angle, float distance);
    /// A place on the ground in front of `origin`, between these distances, that it can see.
    /// @return false when there is none
    bool GetRandomPointInCone(Position const& origin, float orientation, float halfArc, float minDistance,
                              float maxDistance, Position& out, float maxBelow = 3.0f, float maxAbove = 3.0f,
                              uint8 attempts = 8);
    /// Goes nearer, until the place is within this distance.
    bool MoveInside(uint32 mapId, float x, float y, float z, float distance = sPlayerbotAIConfig.FollowDistance,
                    MovementPriority priority = MovementPriority::MOVEMENT_NORMAL);
    /// Puts a small light there for some seconds, to show a way.
    void CreateWp(Player* wpOwner, float x, float y, float z, float o, uint32 entry, bool important = false);
    /// Where a bot that fights near its enemy can stand outside of a circle. Empty when there is none.
    Position BestPositionForMeleeToFlee(Position pos, float radius);
    /// Where a bot that fights from a distance can stand outside of a circle. Empty when there is none.
    Position BestPositionForRangedToFlee(Position pos, float radius);
    /// Goes out of a circle around this place. `minInterval`: not again before this time, in milliseconds.
    bool FleePosition(Position pos, float radius, uint32 minInterval = 1000);
    /// Goes out of an area on the ground, and not into another one. `isAnyRange`: also when it cannot reach its enemy
    /// from there.
    bool StepOutOfArea(Position const& centre, float radius, std::vector<Position> const& otherAreas = {},
                       uint32 minInterval = 1000, bool isAnyRange = false);
    /// Remembers from where and in which direction the bot ran.
    void RecordFlee(Position const& pos, float radius, float angle);
    /// Is this another direction than a moment ago? So the bot does not run back and forth.
    bool CheckLastFlee(float curAngle, std::list<FleeInfo>& infoList);

    /// A way on the ground. `acceptMask`: which kinds of ways are good enough.
    PathResult GeneratePath(float x, float y, float z, uint32 acceptMask = DEFAULT_PATH_ACCEPT_MASK,
                            bool forceDestination = false);

    /// A trip of any length, also to another continent; MoveTo2 of cmangos, where each move is one. The way goes over
    /// the travel nodes, with flights, ships, lifts and portals. The bot does not think until the end of the move or
    /// for some seconds, which saves time, and breaks off a channelled spell. In a fight and for a step use MoveTo.
    bool JourneyTo(WorldPosition const& endPos, bool idle = false, bool react = false, bool noPath = false);
    /// A long way: on foot, by ship, flight or portal, over the travel nodes when it is far.
    bool JourneyTo(uint32 mapId, float x, float y, float z, bool idle = false, bool react = false, bool noPath = false);

    /// Routing brain. Reuses the last long path when it still leads to roughly
    /// the same destination; otherwise picks node-graph routing for cross-map /
    /// long-distance and navmesh routing otherwise. Returns an EMPTY path on
    /// pathfinding failure (never fabricates a 1-point path).
    TravelPath ResolveMovePath(WorldPosition const& startPosition, WorldPosition const& endPosition, Unit* mover,
                               LastMovement& lastMove);
    /// Plays back the already-computed point path with MoveSplinePath
    /// (usePath=true) to avoid the engine re-generating it and freezing the bot.
    /// False when no point of the path can be reached: nothing was sent.
    bool DispatchMovement(TravelPath movePath, bool generatePath, bool masterWalking);
    /// Handles the cross-continent legs: static GO portals, area triggers,
    /// transports, flight paths and teleport spells (e.g. hearthstone).
    bool HandleSpecialMovement(TravelPath& path);
    /// Gets off a ship or lift at the end of its way.
    bool LeaveTransport(TravelPath& path);
    /// Resolve the controlling unit (the bot, or the vehicle it controls).
    Unit* GetMover(Player* bot);

    /// Flying on the own mount. True when the bot flies.
    bool FlyDirect(WorldPosition const& startPosition, WorldPosition const& endPosition, TravelPath lastPath,
                   bool noWayOnFoot = false);

    /// Cross-continent leg helpers.
    static bool UseTaxi(PlayerbotAI* botAI, uint32 entry, bool needNpc);

protected:
    /// A direction to try when the bot runs away.
    struct CheckAngle
    {
        float angle;
        bool strict;
    };

private:
    /// Lets somebody walk. `generatePath`: on the ground, else straight.
    void DoMovePoint(Unit* unit, float x, float y, float z, bool generatePath, bool backwards);
};

/// The bot runs away from its enemy.
class FleeAction : public MovementAction
{
public:
    /// The action "flee" of a bot.
    FleeAction(PlayerbotAI* botAI) : MovementAction(botAI, "flee") {}

    /// Goes away: slowly backwards, or running when it is attacked.
    bool Execute(Event event) override;
    /// Yes when the enemy is too close.
    bool isUseful() override;
};

/// Runs away from the enemies around the bot, step by step, until they give up. FleeAction is only a step back from the
/// target.
class FleeFromEnemiesAction : public MovementAction
{
public:
    /// The action "flee from enemies" of a bot.
    FleeFromEnemiesAction(PlayerbotAI* botAI) : MovementAction(botAI, "flee from enemies") {}

    /// Runs one step on.
    bool Execute(Event event) override;
    /// Yes as long as the reason is still there.
    bool isUseful() override;

private:
    /// Is a tank near?
    bool IsNextToTank() const;
};

/// The bot runs away and calls its pet back.
class FleeWithPetAction : public MovementAction
{
public:
    /// The action "flee with pet" of a bot.
    FleeWithPetAction(PlayerbotAI* botAI) : MovementAction(botAI, "flee with pet") {}

    /// Runs, and calls the pet.
    bool Execute(Event event) override;
};

/// The bot leaves fire, traps and other harmful places on the ground.
class AvoidAoeAction : public MovementAction
{
public:
    /// The action "avoid aoe" of a bot.
    AvoidAoeAction(PlayerbotAI* botAI) : MovementAction(botAI, "avoid aoe") {}

    /// Whether this is a harmful area on the ground, not on the whitelist and not too large to leave it.
    static bool IsAvoidable(Player* bot, Aura* aura);
    /// Whether the bot stands in the ring of a cast (RingCastValue), and can get out of it in time.
    static bool IsInRing(PlayerbotAI* botAI);

    /// Yes when there is something of this kind.
    bool isUseful() override;
    /// Stops its cast, and goes away from what it finds first.
    bool Execute(Event event) override;
    /// It does that itself, and only when it has found a place to go to.
    bool ShouldReactionInterruptCast() const override { return false; }
    /// No: the bot walks away from it already.
    bool ShouldReactionInterruptMovement() const override { return false; }

protected:
    /// Goes out of a spell on the ground, such as a rain of fire.
    bool AvoidAuraWithDynamicObj();
    /// Goes away from a trap that hurts.
    bool AvoidGameObjectWithDamage();
    /// Goes away from an invisible helper whose aura hurts.
    bool AvoidUnitWithDamageAura();
    /// Goes out of the ring of a cast.
    bool AvoidRing();
    time_t lastTellTimer = 0;
};

/// In a fight the bots keep some distance from each other.
class CombatFormationMoveAction : public MovementAction
{
public:
    /// `moveInterval`: not again before this time, in milliseconds.
    CombatFormationMoveAction(PlayerbotAI* botAI, std::string name = "combat formation move", int moveInterval = 1000)
        : MovementAction(botAI, name), moveInterval(moveInterval)
    {
    }

    /// Yes when it is time for it, and the bot casts nothing.
    bool isUseful() override;
    /// Goes away from the nearest member, when it is too close.
    bool Execute(Event event) override;

protected:
    /// The nearest member within this distance, or nullptr.
    Player* NearestGroupMember(float dis = sPlayerbotAIConfig.SightDistance);
    /// The direction in which the group stands, seen from this one. `ranged`: only those who fight from a distance.
    float AverageGroupAngle(Unit* from, bool ranged = false, bool self = false);
    /// `positions`: at least one.
    Position GetNearestPosition(std::vector<Position> const& positions);
    /// How far from its enemy the bot walks around it.
    float GetTurnDistance(Unit* target);
    /// Walks around the enemy, to the nearer one of two sides.
    bool MoveRoundTarget(Unit* target, float angle1, float angle2);
    int lastMoveTimer = 0;
    int moveInterval;
};

/// A tank turns its enemy away from the group.
class TankFaceAction : public CombatFormationMoveAction
{
public:
    /// The action "tank face" of a bot.
    TankFaceAction(PlayerbotAI* botAI) : CombatFormationMoveAction(botAI, "tank face") {}

    /// Goes to the side that is away from the group.
    bool Execute(Event event) override;
};

/// The bot goes to the side of a large enemy, away from its mouth and its tail.
class RearFlankAction : public MovementAction
{
    // 90 degree minimum angle prevents any frontal cleaves/breaths and avoids parry-hasting the current target.
    // 120 degree maximum angle leaves a 120 degree symmetrical cone at the tail end which is usually enough to avoid
    // tail swipes. Some dragons or mobs may have different danger zone angles, override if needed.
public:
    /// `minAngle`, `maxAngle`: where it stands, 0 = in front of the enemy.
    RearFlankAction(PlayerbotAI* botAI, float distance = 0.0f, float minAngle = ANGLE_90_DEG,
                    float maxAngle = ANGLE_120_DEG, std::string const& name = "rear flank")
        : MovementAction(botAI, name)
    {
        this->distance = distance;
        this->minAngle = minAngle;
        this->maxAngle = maxAngle;
    }

    /// Its target is the value "current target".
    std::string const GetTargetName() override { return "current target"; };
    /// Goes to the nearer side.
    bool Execute(Event event) override;
    /// Yes when it stands in front of the enemy or behind it.
    bool isUseful() override;

protected:
    float distance, minAngle, maxAngle;
};

/// The same at one boss with this name.
class BossRearFlankAction : public RearFlankAction
{
public:
    /// `bossName`: only at this one.
    BossRearFlankAction(PlayerbotAI* botAI, std::string bossName, float distance = 0.0f, float minAngle = ANGLE_90_DEG,
                        float maxAngle = ANGLE_120_DEG)
        : RearFlankAction(botAI, distance, minAngle, maxAngle, bossName + " rear flank"), bossName(std::move(bossName))
    {
    }

    /// The boss, or nullptr.
    Unit* GetTarget() override;

protected:
    const std::string bossName;
};

/// The order "disperse": how far apart the bots stand in a fight.
class DisperseSetAction : public Action
{
public:
    /// Its name is "disperse set", unless a class that builds on it gives another one.
    DisperseSetAction(PlayerbotAI* botAI, std::string const name = "disperse set") : Action(botAI, name) {}

    /// Reads the order: a distance, more, less or off.
    bool Execute(Event event) override;
    float DEFAULT_DISPERSE_DISTANCE_RANGED = 5.0f;
    float DEFAULT_DISPERSE_DISTANCE_MELEE = 2.0f;
};

/// The bot runs away from its leader.
class RunAwayAction : public MovementAction
{
public:
    /// The action "runaway" of a bot.
    RunAwayAction(PlayerbotAI* botAI) : MovementAction(botAI, "runaway") {}

    /// Runs.
    bool Execute(Event event) override;
};

/// The bot walks to something that it can loot.
class MoveToLootAction : public MovementAction
{
public:
    /// The action "move to loot" of a bot.
    MoveToLootAction(PlayerbotAI* botAI) : MovementAction(botAI, "move to loot") {}

    /// Walks there. Gives up when it does not get nearer.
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
    /// The action "set facing" of a bot.
    SetFacingTargetAction(PlayerbotAI* botAI) : Action(botAI, "set facing") {}

    /// Turns.
    bool Execute(Event event) override;
    /// Yes when it looks another way.
    bool isUseful() override;
    /// Yes when it can move by itself.
    bool isPossible() override;
};

/// The bot goes behind its enemy.
class SetBehindTargetAction : public CombatFormationMoveAction
{
public:
    /// The action "set behind" of a bot.
    SetBehindTargetAction(PlayerbotAI* botAI) : CombatFormationMoveAction(botAI, "set behind") {}

    /// Goes to the nearer place behind it.
    bool Execute(Event event) override;
};

/// The bot steps aside when it stands inside somebody else.
class MoveOutOfCollisionAction : public MovementAction
{
public:
    /// The action "move out of collision" of a bot.
    MoveOutOfCollisionAction(PlayerbotAI* botAI) : MovementAction(botAI, "move out of collision") {}

    /// Goes to a free place near it.
    bool Execute(Event event) override;
    /// Yes when it stands inside somebody, and a player can see it.
    bool isUseful() override;
};

/// The bot walks to a random point near it.
class MoveRandomAction : public MovementAction
{
public:
    /// The action "move random" of a bot.
    MoveRandomAction(PlayerbotAI* botAI) : MovementAction(botAI, "move random") {}

    /// Tries three places.
    bool Execute(Event event) override;
};

/// The bot walks into a circle around a point.
class MoveInsideAction : public MovementAction
{
public:
    /// `distance`: how large the circle is.
    MoveInsideAction(PlayerbotAI* botAI, float x, float y, float distance = 5.0f) : MovementAction(botAI, "move inside")
    {
        this->x = x;
        this->y = y;
        this->distance = distance;
    }
    /// Goes there.
    virtual bool Execute(Event event);

protected:
    float x, y, distance;
};

/// The bot walks around a point in a circle.
class RotateAroundTheCenterPointAction : public MovementAction
{
public:
    /// `intervals`: how many points the circle has.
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
    /// Goes to the next point.
    virtual bool Execute(Event event);

protected:
    /// The number of the next point.
    virtual uint32 GetCurrWaypoint() { return 0; }
    /// The number of the nearest point.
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
    /// Its name is "move from group", unless a class that builds on it gives another one.
    MoveFromGroupAction(PlayerbotAI* botAI, std::string const name = "move from group") : MovementAction(botAI, name) {}

    /// Goes away, 20 yards when the order says nothing.
    bool Execute(Event event) override;
};

/// The bot walks away from a kind of creature.
class MoveAwayFromCreatureAction : public MovementAction
{
public:
    /// `range`: how far away from it.
    MoveAwayFromCreatureAction(PlayerbotAI* botAI, std::string name, uint32 creatureId, float range)
        : MovementAction(botAI, name), creatureId(creatureId), range(range)
    {
    }

    /// Goes to the place that is the furthest from all of them.
    bool Execute(Event event) override;
    /// Yes when it can move by itself.
    bool isPossible() override;

private:
    uint32 creatureId;
    float range;
};

/// The bot walks away from members of the group with a certain debuff.
class MoveAwayFromPlayerWithDebuffAction : public MovementAction
{
public:
    /// `spellId`: the debuff. `range`: how far away from them.
    MoveAwayFromPlayerWithDebuffAction(PlayerbotAI* botAI, std::string name, uint32 spellId, float range)
        : MovementAction(botAI, name), spellId(spellId), range(range)
    {
    }

    /// Goes to the place that is the furthest from all of them.
    bool Execute(Event event) override;
    /// Yes when it can move by itself.
    bool isPossible() override;

private:
    uint32 spellId;
    float range;
};

#endif
