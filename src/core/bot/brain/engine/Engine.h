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
    /// Nothing to clean up.
    virtual ~ActionExecutionListener() {};

    /// Comes before the bot looks whether the action is possible.
    /// @return false to forbid it
    virtual bool Before(Action* action, Event event) = 0;
    /// Comes just before the action.
    /// @return false to forbid it
    virtual bool AllowExecution(Action* action, Event event) = 0;
    /// Comes after the action.
    virtual void After(Action* action, bool executed, Event event) = 0;
    /// Can change what counts as the result of the action.
    virtual bool OverrideResult(Action* action, bool executed, Event event) = 0;
};

/// Passes each action on to all who want to know about it.
class ActionExecutionListeners : public ActionExecutionListener
{
public:
    /// Frees all listeners.
    virtual ~ActionExecutionListeners();

    /// Asks all. One no is enough to forbid it.
    bool Before(Action* action, Event event) override;
    /// Asks all. One no is enough to forbid it.
    bool AllowExecution(Action* action, Event event) override;
    /// Tells all what happened.
    void After(Action* action, bool executed, Event event) override;
    /// Asks all, one after the other, with the result of the one before.
    bool OverrideResult(Action* action, bool executed, Event event) override;

    /// From now on this one listens too.
    void Add(ActionExecutionListener* listener) { listeners.push_back(listener); }

    /// From now on this one does not listen any more.
    void Remove(ActionExecutionListener* listener) { listeners.remove(listener); }

private:
    std::list<ActionExecutionListener*> listeners;
};

/// The machine of a bot: asks the triggers, puts actions in a queue and does the most important one.
class Engine : public PlayerbotAIAware
{
public:
    /// For one bot.
    Engine(PlayerbotAI* botAI, AiObjectContext* factory);

    /// Starts again with the strategies that it has now. The orders of players that still wait stay.
    void Init();
    /// Empties everything, also the orders that still wait. It needs Init afterwards.
    void Reset();
    /// Switches a strategy on, and those off that do not go with it. `init`: make the lists again at once.
    void addStrategy(std::string const name, bool init = true);
    /// Switches several strategies on. The list of names ends with nullptr.
    void addStrategies(std::string first, ...);
    /// Switches several strategies on, without new lists. The list of names ends with nullptr.
    void addStrategiesNoInit(std::string first, ...);
    /// Switches a strategy off.
    /// @return false when it was not on
    bool removeStrategy(std::string const name, bool init = true);
    /// Is this strategy on?
    bool HasStrategy(std::string const name);
    /// The strategy with this name, or nullptr when it is off.
    Strategy* GetStrategy(std::string const name);
    /// Switches all strategies off.
    void removeAllStrategies();
    /// The names of the strategies that are on, as one text.
    std::string const ListStrategies();
    /// The names of the strategies that are on.
    std::vector<std::string> GetStrategies();
    /// Is a strategy of this kind on?
    bool ContainsStrategy(StrategyType type);
    /// Reads "+on,-off,~the other way" and switches the strategies.
    void ChangeStrategy(std::string const names);
    /// The names of the last actions.
    std::string const GetLastAction() { return lastAction; }
    /// The name of the last action that succeeded.
    std::string const& GetLastSuccess() const { return lastSuccess; }

    /// One turn: asks the triggers, and does the most important action that is possible.
    /// @return true when it did one
    virtual bool DoNextAction(Unit*, uint32 depth = 0, bool minimal = false);
    /// Does this action now, whatever the triggers say.
    ActionResult ExecuteAction(std::string const name, Event event = Event(), std::string const qualifier = "");

    /// From now on this one hears of each action.
    void AddActionExecutionListener(ActionExecutionListener* listener) { actionExecutionListeners.Add(listener); }

    /// From now on this one does not hear of the actions any more.
    void removeActionExecutionListener(ActionExecutionListener* listener) { actionExecutionListeners.Remove(listener); }
    /// Is a strategy of this kind on?
    bool HasStrategyType(StrategyType type) { return strategyTypeMask & type; }
    /// Has a strategy targets that the bot must leave alone?
    bool HasTargetExclusions() const { return hasTargetExclusions; }
    /// What makes actions more or less important now.
    std::vector<Multiplier*> const& GetMultipliers() const { return multipliers; }
    /// Whether an order of a player with this name still waits in the queue.
    bool HasOrder(std::string const& name) const { return queue.HasOrder(name); }
    /// Frees the queue, the triggers and the multipliers.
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

    /// Notes where the bot is and what it does, to find out later whether it only walks around.
    void StartMovementLoop();
    /// Begins a new note when the bot got on, or did nothing for some time.
    void RenewMovementLoop();
    /// Counts the time in which the bot moves and does not get on.
    void TrackMovementLoop(Action* action);

    MovementLoop movementLoop;

    /// The full name of a strategy, also for one of its other names.
    std::string const ResolveStrategyName(std::string const name);
    /// Puts what the strategies always want to do in the queue.
    void PushDefaultActions();
    /// How to do this action: as a strategy says, or only the action itself.
    ActionNode* CreateActionNode(std::string const& name);

    /// Writes all values to the log.
    void LogValues();

    ActionExecutionListeners actionExecutionListeners;

protected:
    /// Remembers a line about an action, and writes it to the log.
    void LogAction(char const* format, ...);
    /// Puts actions in the queue, with the importance that the multipliers give them.
    /// @return true when one is in it
    bool MultiplyAndPush(std::vector<NextAction> const& actions, float forceRelevance, bool skipPrerequisites,
                         Event const& event, char const* pushType);
    /// Adds what a strategy brings: its triggers and multipliers
    virtual void InitLists(Strategy* strategy);
    /// Asks the triggers, and puts the actions of those that say yes in the queue.
    void ProcessTriggers(bool minimal);
    /// Puts the action in the queue once more, for after what must come before it.
    void PushAgain(ActionNode* actionNode, float relevance, Event event);
    /// Finds the action that belongs to this node.
    virtual Action* InitializeAction(ActionNode* actionNode);
    /// Does the action, and tells those who listen before and after it.
    virtual bool ListenAndExecute(Action* action, Event event);
    /// The same questions as those of the action and the multiplier, but measured (PerfMonitor).
    static bool IsUseful(Action* action);
    /// Is this action possible now? Measures the time for it.
    static bool IsPossible(Action* action);
    /// How much this multiplier counts for the action. Measures the time for it.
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
