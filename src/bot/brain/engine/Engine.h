/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ENGINE_H
#define PLAYERBOTS_ENGINE_H

#include "Multiplier.h"
#include "PlayerbotAIAware.h"
#include "Queue.h"
#include "Strategy.h"
#include "Trigger.h"
#include <ctime>
#include <map>

class Action;
class ActionNode;
class AiObjectContext;
class Event;
class NextAction;
class PlayerbotAI;

enum ActionResult
{
    ACTION_RESULT_UNKNOWN,
    ACTION_RESULT_OK,
    ACTION_RESULT_IMPOSSIBLE,
    ACTION_RESULT_USELESS,
    ACTION_RESULT_FAILED
};

/// Somebody who wants to know about each action, and can forbid it.
class ActionExecutionListener
{
public:
    virtual ~ActionExecutionListener() {};

    virtual bool Before(Action* action, Event event) = 0;
    virtual bool AllowExecution(Action* action, Event event) = 0;
    virtual void After(Action* action, bool executed, Event event) = 0;
    virtual bool OverrideResult(Action* action, bool executed, Event event) = 0;
};

/// Passes each action on to all who want to know about it.
class ActionExecutionListeners : public ActionExecutionListener
{
public:
    virtual ~ActionExecutionListeners();

    bool Before(Action* action, Event event) override;
    bool AllowExecution(Action* action, Event event) override;
    void After(Action* action, bool executed, Event event) override;
    bool OverrideResult(Action* action, bool executed, Event event) override;

    void Add(ActionExecutionListener* listener) { listeners.push_back(listener); }

    void Remove(ActionExecutionListener* listener) { listeners.remove(listener); }

private:
    std::list<ActionExecutionListener*> listeners;
};

/// The machine of a bot: asks the triggers, puts actions in a queue and does the most important one.
class Engine : public PlayerbotAIAware
{
public:
    Engine(PlayerbotAI* botAI, AiObjectContext* factory);

    /// Starts again with the strategies that it has now. The orders of players that still wait stay.
    void Init();
    /// Empties everything, also the orders that still wait. It needs Init afterwards.
    void Reset();
    void addStrategy(std::string const name, bool init = true);
    void addStrategies(std::string first, ...);
    void addStrategiesNoInit(std::string first, ...);
    bool removeStrategy(std::string const name, bool init = true);
    bool HasStrategy(std::string const name);
    Strategy* GetStrategy(std::string const name);
    void removeAllStrategies();
    std::string const ListStrategies();
    std::vector<std::string> GetStrategies();
    bool ContainsStrategy(StrategyType type);
    void ChangeStrategy(std::string const names);
    std::string const GetLastAction() { return lastAction; }
    // The name of the last action that succeeded.
    std::string const& GetLastSuccess() const { return lastSuccess; }

    virtual bool DoNextAction(Unit*, uint32 depth = 0, bool minimal = false);
    ActionResult ExecuteAction(std::string const name, Event event = Event(), std::string const qualifier = "");

    void AddActionExecutionListener(ActionExecutionListener* listener) { actionExecutionListeners.Add(listener); }

    void removeActionExecutionListener(ActionExecutionListener* listener) { actionExecutionListeners.Remove(listener); }
    bool HasStrategyType(StrategyType type) { return strategyTypeMask & type; }
    bool HasTargetExclusions() const { return hasTargetExclusions; }
    std::vector<Multiplier*> const& GetMultipliers() const { return multipliers; }
    // Whether an order of a player with this name still waits in the queue.
    bool HasOrder(std::string const& name) const { return queue.HasOrder(name); }
    virtual ~Engine(void);

    bool testMode;

private:
    /// The same movement action again and again (cmangos): since when, and the state at the last sign of life.
    struct MovementLoop
    {
        std::string action;
        time_t since = 0;
        WorldLocation position;
        uint32 health = 0;
        ObjectGuid target;
        uint32 targetHealth = 0;
        ObjectGuid firstTarget;
        uint32 firstTargetHealth = 0;
    };

    void StartMovementLoop();
    void RenewMovementLoop();
    void TrackMovementLoop(Action* action);

    MovementLoop movementLoop;

    std::string const ResolveStrategyName(std::string const name);
    void PushDefaultActions();
    ActionNode* CreateActionNode(std::string const& name);

    void LogValues();

    ActionExecutionListeners actionExecutionListeners;

protected:
    void LogAction(char const* format, ...);
    bool MultiplyAndPush(std::vector<NextAction> const& actions, float forceRelevance, bool skipPrerequisites,
                         Event const& event, char const* pushType);
    /// Adds what a strategy brings: its triggers and multipliers
    virtual void InitLists(Strategy* strategy);
    void ProcessTriggers(bool minimal);
    void PushAgain(ActionNode* actionNode, float relevance, Event event);
    virtual Action* InitializeAction(ActionNode* actionNode);
    virtual bool ListenAndExecute(Action* action, Event event);
    // The same questions as those of the action and the multiplier, but measured (PerfMonitor).
    static bool IsUseful(Action* action);
    static bool IsPossible(Action* action);
    static float GetMultiplier(Multiplier* multiplier, Action* action);

    Queue queue;
    std::vector<TriggerNode*> triggers;
    // The triggers that can fire without a chat command or a packet. Filled when all triggers are checked.
    std::vector<TriggerNode*> ownTriggers;
    bool hasCheckedAll = false;
    // The commands and packets (AiObjectContext::externalEvents) until the last time that all triggers were checked.
    uint32 checkedEvents = 0;
    std::vector<Multiplier*> multipliers;
    AiObjectContext* aiObjectContext;
    std::map<std::string, Strategy*> strategies;
    float lastRelevance;
    std::string lastAction;
    std::string lastSuccess;
    uint32 strategyTypeMask;
    bool hasTargetExclusions = false;
    NamedObjectFactoryList<ActionNode> actionNodeFactories;
};

#endif
