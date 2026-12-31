/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BATTLEGROUNDTACTICS_H
#define PLAYERBOTS_BATTLEGROUNDTACTICS_H

#include "AiObjectContext.h"
#include "BattlegroundAV.h"
#include "ChooseTargetActions.h"
#include "MovementActions.h"
#include "WsgRouteState.h"

class ChatHandler;
class Battleground;
class PlayerbotAI;
struct Position;
class PositionInfo;

#define SPELL_CAPTURE_BANNER 21651

enum WSBotStrategy : uint8
{
    WS_STRATEGY_BALANCED = 0,
    WS_STRATEGY_OFFENSIVE = 1,
    WS_STRATEGY_DEFENSIVE = 2,
    WS_STRATEGY_MAX = 3,
};

constexpr uint8 WSG_DEFENDER_ROLES_BALANCED = 3;
constexpr uint8 WSG_DEFENDER_ROLES_OFFENSIVE = 2;
constexpr uint8 WSG_DEFENDER_ROLES_DEFENSIVE = 5;
constexpr uint8 WSG_ATTACKER_ROLES_BALANCED = 3;
constexpr uint8 WSG_ATTACKER_ROLES_OFFENSIVE = 5;
constexpr uint8 WSG_ATTACKER_ROLES_DEFENSIVE = 2;

enum ABBotStrategy : uint8
{
    AB_STRATEGY_BALANCED = 0,
    AB_STRATEGY_OFFENSIVE = 1,
    AB_STRATEGY_DEFENSIVE = 2,
    AB_STRATEGY_MAX = 3,
};

enum AVBotStrategy : uint8
{
    AV_STRATEGY_BALANCED = 0,
    AV_STRATEGY_OFFENSIVE = 1,
    AV_STRATEGY_DEFENSIVE = 2,
    AV_STRATEGY_MAX = 3,
};

enum EYBotStrategy : uint8
{
    EY_STRATEGY_BALANCED = 0,
    EY_STRATEGY_FRONT_FOCUS = 1,
    EY_STRATEGY_BACK_FOCUS = 2,
    EY_STRATEGY_FLAG_FOCUS = 3,
    EY_STRATEGY_MAX = 4
};

/// The plan of each side in one battleground.
struct BGStrategyData
{
    uint8 allianceStrategy = 0;
    uint8 hordeStrategy = 0;
};

/// A place in Alterac Valley, and how far around it the bots stand.
struct AVNodePositionData
{
    Position pos;
    float maxRadius;
};

// Added to fix bot stuck at objectives
static std::unordered_map<uint8, AVNodePositionData> AVNodeMovementTargets = {
    {BG_AV_NODES_FIRSTAID_STATION, {Position(640.364f, -36.535f, 45.625f), 15.0f}},
    {BG_AV_NODES_STORMPIKE_GRAVE, {Position(665.598f, -292.976f, 30.291f), 15.0f}},
    {BG_AV_NODES_STONEHEART_GRAVE, {Position(76.108f, -399.602f, 45.730f), 15.0f}},
    {BG_AV_NODES_SNOWFALL_GRAVE, {Position(-201.298f, -119.661f, 78.291f), 15.0f}},
    {BG_AV_NODES_ICEBLOOD_GRAVE, {Position(-617.858f, -400.654f, 59.692f), 15.0f}},
    {BG_AV_NODES_FROSTWOLF_GRAVE, {Position(-1083.803f, -341.520f, 55.304f), 15.0f}},
    {BG_AV_NODES_FROSTWOLF_HUT, {Position(-1405.678f, -309.108f, 89.377f, 0.392f), 10.0f}},
    {BG_AV_NODES_DUNBALDAR_SOUTH, {Position(556.551f, -77.240f, 51.931f), 0.0f}},
    {BG_AV_NODES_DUNBALDAR_NORTH, {Position(670.664f, -142.031f, 63.666f), 0.0f}},
    {BG_AV_NODES_ICEWING_BUNKER, {Position(200.310f, -361.232f, 56.387f), 0.0f}},
    {BG_AV_NODES_STONEHEART_BUNKER, {Position(-156.302f, -440.032f, 40.403f), 0.0f}},
    {BG_AV_NODES_ICEBLOOD_TOWER, {Position(-569.702f, -265.362f, 75.009f), 0.0f}},
    {BG_AV_NODES_TOWER_POINT, {Position(-767.439f, -360.200f, 90.895f), 0.0f}},
    {BG_AV_NODES_FROSTWOLF_ETOWER, {Position(-1303.737f, -314.070f, 113.868f), 0.0f}},
    {BG_AV_NODES_FROSTWOLF_WTOWER, {Position(-1300.648f, -267.356f, 114.151f), 0.0f}},
};

extern std::vector<BattleBotPath*> const vPaths_WS;
extern std::vector<BattleBotPath*> const vPaths_AB;
extern std::vector<BattleBotPath*> const vPaths_AV;
extern std::vector<BattleBotPath*> const vPaths_EY;
extern std::vector<BattleBotPath*> const vPaths_IC;

/// What bots do in battlegrounds: where to go, whom to help, what to take.
class BGTactics : public MovementAction
{
public:
    /// `.playerbots debug bg`: shows places and paths in a battleground.
    static bool HandleConsoleCommand(ChatHandler* handler, char const* args);
    /// The tactics of this side in this battleground.
    uint8 static GetBotStrategyForTeam(Battleground* bg, TeamId teamId);
    /// Sets the tactics of both sides.
    static void SetBotStrategies(uint32 instanceId, BGStrategyData const& data);
    /// Forgets the tactics when the battleground is over.
    static void ClearBotStrategies(uint32 instanceId);
    /// How many bots defend in Warsong Gulch, by the tactics of both sides.
    static uint8 GetWsgDefenderCount(Battleground* bg, TeamId teamId);
    /// Should the bot do something else now than walk on: a heal, or the enemy next to it?
    static bool ShouldYieldWsgTactics(PlayerbotAI* botAI);

    /// Its name is "bg tactics", unless a class that builds on it gives another one.
    BGTactics(PlayerbotAI* botAI, std::string const name = "bg tactics")
        : MovementAction(botAI, name),
          _wsgState(context->GetValue<WsgRouteState>("wsg route")->RefGet()),
          _wsgPath(_wsgState._wsgPath),
          _wsgApproachPath(_wsgState._wsgApproachPath),
          _wsgMidfieldPath(_wsgState._wsgMidfieldPath),
          _wsgMidfieldGoal(_wsgState._wsgMidfieldGoal),
          _wsgMidfieldReached(_wsgState._wsgMidfieldReached),
          _wsgAvoidPath(_wsgState._wsgAvoidPath),
          _wsgCompletedPath(_wsgState._wsgCompletedPath),
          _wsgCompletedReverse(_wsgState._wsgCompletedReverse),
          _wsgInstanceId(_wsgState._wsgInstanceId),
          _wsgJumpNextPoint(_wsgState._wsgJumpNextPoint),
          _wsgGraveyardDeparture(_wsgState._wsgGraveyardDeparture),
          _wsgNextPoint(_wsgState._wsgNextPoint),
          _wsgApproachMs(_wsgState._wsgApproachMs),
          _wsgAvoidMs(_wsgState._wsgAvoidMs),
          _wsgProgressMs(_wsgState._wsgProgressMs),
          _wsgLastProgressCheckMs(_wsgState._wsgLastProgressCheckMs),
          _wsgGoalX(_wsgState._wsgGoalX),
          _wsgGoalY(_wsgState._wsgGoalY),
          _wsgProgressDistance(_wsgState._wsgProgressDistance),
          _wsgStalledSamples(_wsgState._wsgStalledSamples),
          _wsgReverse(_wsgState._wsgReverse),
          _wsgApproachReverse(_wsgState._wsgApproachReverse),
          _wsgCarrying(_wsgState._wsgCarrying)
    {
    }

    /// Does the part that belongs to the name of the action.
    bool Execute(Event event) override;
    /// Yes, but Warsong Gulch has its own actions for the way.
    bool isUseful() override;

protected:
    /// Goes on along the way through Warsong Gulch, with its jumps.
    bool ExecuteWsgRoute();
    /// May the bot take another way, because it has none now?
    bool CanStartWsgRouteFallback();
    /// Finds out again what this bot should do in Warsong Gulch.
    bool RefreshWsgObjective();
    /// Follows the carrier of the own flag and protects them.
    bool protectFC();
    /// Ends following somebody who has no flag any more.
    /// @return true when there was somebody
    bool ClearObsoleteWsgFollow();
    /// Forgets how far the bot got: it did something else.
    void SuspendWsgRouteProgress();
    /// Forgets the way.
    void ClearWsgRoute();

private:
    enum class WsgJumpResult
    {
        NotApplicable,
        Blocked,
        Moved
    };

    /// Shows places and paths of the battleground to a game master.
    static std::string const HandleConsoleCommandPrivate(WorldSession* session, char const* args);
    /// Goes to the place where the bot waits for the start. `force`: also after the start.
    bool moveToStart(bool force = false);
    /// Chooses what the bot does next: a base, a flag, an enemy, a tower. `reset`: something new.
    bool selectObjective(bool reset = false);

protected:
    /// Goes to its goal. `ignoreDist`: also when it is far.
    bool moveToObjective(bool ignoreDist);
    /// Goes along the fixed path that brings the bot nearest to its goal.
    bool selectObjectiveWp(std::vector<BattleBotPath*> const& vPaths);

private:
    /// Goes to the next point of a fixed path. `reverse`: backwards.
    bool moveToObjectiveWp(BattleBotPath* const& currentPath, uint32 currentPoint, bool reverse = false);
    /// Goes to the next point of the way in Warsong Gulch.
    bool MoveToWsgWaypoint();
    /// Forgets the way when the goal, the flag or the round is another one.
    void ValidateWsgRoute();
    /// Sends each bot along one of three lanes in the middle, so that not all walk together.
    void UpdateWsgRouteLane();
    /// Where the bot goes first: its lane in the middle, or the goal itself.
    PositionInfo GetWsgRoutingGoal(PositionInfo goal) const;
    /// Forgets the lane.
    void ClearWsgLane();
    /// Chooses another way when the bot got no further for some time.
    void CheckWsgRouteProgress();
    /// Forgets the jump from the graveyard.
    void ClearWsgJump();
    /// Is this place on a cliff above the bot, with no way up?
    bool IsUnsafeWsgCliffApproach(float x, float y, float z) const;
    /// Chooses a new goal, and now and then a new role.
    bool resetObjective();
    /// Jumps down from the graveyard when the goal is below.
    WsgJumpResult WsJumpDown();
    /// Jumps down at the start of Eye of the Storm.
    bool eyJumpDown();
    /// Takes a flag or a base that is near, or brings the flag home.
    bool atFlag(std::vector<BattleBotPath*> const& vPaths, std::vector<uint32> const& vFlagIds);
    /// Has somebody of its side the flag of the enemy?
    bool flagTaken();
    /// Has an enemy the flag of its side?
    bool teamFlagTaken();
    /// Runs to a buff near it, such as speed or health.
    bool useBuff();
    /// How many of this side are around a place. `combat`: also those who fight.
    uint32 getPlayersInArea(TeamId teamId, Position point, float range, bool combat = true);
    /// Isle of Conquest: finds the portal out of its closed keep.
    bool IsLockedInsideKeep();

protected:
    WsgRouteState& _wsgState;
    BattleBotPath*& _wsgPath;
    BattleBotPath*& _wsgApproachPath;
    BattleBotPath*& _wsgMidfieldPath;
    Position& _wsgMidfieldGoal;
    bool& _wsgMidfieldReached;
    BattleBotPath*& _wsgAvoidPath;
    BattleBotPath*& _wsgCompletedPath;
    bool& _wsgCompletedReverse;
    uint32& _wsgInstanceId;
    uint32& _wsgJumpNextPoint;
    bool& _wsgGraveyardDeparture;
    uint32& _wsgNextPoint;
    uint32& _wsgApproachMs;
    uint32& _wsgAvoidMs;
    uint32& _wsgProgressMs;
    uint32& _wsgLastProgressCheckMs;
    float& _wsgGoalX;
    float& _wsgGoalY;
    float& _wsgProgressDistance;
    uint8& _wsgStalledSamples;
    bool& _wsgReverse;
    bool& _wsgApproachReverse;
    bool& _wsgCarrying;
};

/// Warsong Gulch: the bot looks again what it should do.
class WsgObjectiveRefreshAction : public BGTactics
{
public:
    /// The action "refresh wsg objective" of a bot.
    WsgObjectiveRefreshAction(PlayerbotAI* botAI) : BGTactics(botAI, "refresh wsg objective") {}
    /// Yes while the battleground runs and the bot is alive.
    bool isUseful() override;
    /// Finds it out again.
    bool Execute(Event event) override;
};

/// Warsong Gulch: the bot stays with the carrier of its own flag.
class WsgEscortFollowAction : public BGTactics
{
public:
    /// The action "protect fc" of a bot.
    WsgEscortFollowAction(PlayerbotAI* botAI) : BGTactics(botAI, "protect fc") {}
    /// Yes when the carrier is near and this bot should go with them.
    bool isUseful() override;
    /// Follows, or takes another place next to the carrier when that has changed.
    bool Execute(Event event) override;

private:
    uint8 _escortIndex = 0;
    bool _hasEscortIndex = false;
};

/// Warsong Gulch: the bot goes on along its way.
class WsgObjectiveRouteAction : public BGTactics
{
public:
    /// Its name is "bg wsg route", unless a class that builds on it gives another one.
    WsgObjectiveRouteAction(PlayerbotAI* botAI, std::string const name = "bg wsg route") : BGTactics(botAI, name) {}
    /// Yes when it can walk, and no fight or heal is more important.
    bool isUseful() override;
    /// Goes on.
    bool Execute(Event event) override;
};

/// Warsong Gulch, when there is no way: the bot goes nearer to its goal.
class WsgObjectiveApproachAction : public WsgObjectiveRouteAction
{
public:
    /// The action "bg wsg approach" of a bot.
    WsgObjectiveApproachAction(PlayerbotAI* botAI) : WsgObjectiveRouteAction(botAI, "bg wsg approach") {}
    /// Yes when it has no way.
    bool isUseful() override;
    /// Goes nearer.
    bool Execute(Event event) override;
};

/// Warsong Gulch, when there is no way: the bot takes one of the fixed paths.
class WsgObjectiveCorridorAction : public WsgObjectiveRouteAction
{
public:
    /// The action "bg wsg corridor" of a bot.
    WsgObjectiveCorridorAction(PlayerbotAI* botAI) : WsgObjectiveRouteAction(botAI, "bg wsg corridor") {}
    /// Yes when it has no way.
    bool isUseful() override;
    /// Takes the path.
    bool Execute(Event event) override;
};

/// Warsong Gulch, when there is no way: the bot goes straight to its goal.
class WsgObjectiveDirectAction : public WsgObjectiveRouteAction
{
public:
    /// The action "bg wsg direct" of a bot.
    WsgObjectiveDirectAction(PlayerbotAI* botAI) : WsgObjectiveRouteAction(botAI, "bg wsg direct") {}
    /// Yes when it has no way.
    bool isUseful() override;
    /// Goes there.
    bool Execute(Event event) override;
};

/// Warsong Gulch: the bot helps against the enemy that its team fights.
class WsgSupportAttackAction : public AttackAction
{
public:
    /// The action "attack wsg support" of a bot.
    WsgSupportAttackAction(PlayerbotAI* botAI) : AttackAction(botAI, "attack wsg support") {}
    /// The enemy, or nullptr.
    Unit* GetTarget() override;
    /// Yes when there is another one than it fights now. Not with the flag.
    bool isUseful() override;
};

/// Warsong Gulch: the bot leaves its enemy, and goes back to the carrier.
class WsgRegroupAction : public DropTargetAction
{
public:
    /// For one bot.
    WsgRegroupAction(PlayerbotAI* botAI) : DropTargetAction(botAI) {}
    /// Its name: "wsg regroup".
    std::string const getName() override { return "wsg regroup"; }
    /// Yes when the carrier is too far away.
    bool isUseful() override;
};

/// What bots do in an arena.
class ArenaTactics : public MovementAction
{
public:
    /// Its name is "arena tactics", unless a class that builds on it gives another one.
    ArenaTactics(PlayerbotAI* botAI, std::string const name = "arena tactics") : MovementAction(botAI, name) {}

    /// Goes to the middle, until there is somebody to fight.
    bool Execute(Event event) override;

private:
    /// Goes to a place in the middle of this arena.
    bool moveToCenter(Battleground* bg);
};

#endif
