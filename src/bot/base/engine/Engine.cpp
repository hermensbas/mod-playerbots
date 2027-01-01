/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "Engine.h"
#include "Action.h"
#include "Event.h"
#include "LastMovementValue.h"
#include "PerfMonitor.h"
#include "Playerbots.h"
#include "Queue.h"
#include "Strategy.h"
#include "StringFormat.h"
#include "Timer.h"
#include <algorithm>
#include <exception>
#include <utility>
#include <vector>

Engine::Engine(PlayerbotAI* botAI, AiObjectContext* factory) : PlayerbotAIAware(botAI), aiObjectContext(factory)
{
    lastRelevance = 0.0f;
    testMode = false;
}

bool ActionExecutionListeners::Before(Action* action, Event event)
{
    bool result = true;
    for (std::list<ActionExecutionListener*>::iterator i = listeners.begin(); i != listeners.end(); i++)
    {
        result &= (*i)->Before(action, event);
    }

    return result;
}

void ActionExecutionListeners::After(Action* action, bool executed, Event event)
{
    for (std::list<ActionExecutionListener*>::iterator i = listeners.begin(); i != listeners.end(); i++)
    {
        (*i)->After(action, executed, event);
    }
}

bool ActionExecutionListeners::OverrideResult(Action* action, bool executed, Event event)
{
    bool result = executed;
    for (std::list<ActionExecutionListener*>::iterator i = listeners.begin(); i != listeners.end(); i++)
    {
        result = (*i)->OverrideResult(action, result, event);
    }

    return result;
}

bool ActionExecutionListeners::AllowExecution(Action* action, Event event)
{
    bool result = true;
    for (std::list<ActionExecutionListener*>::iterator i = listeners.begin(); i != listeners.end(); i++)
    {
        result &= (*i)->AllowExecution(action, event);
    }

    return result;
}

ActionExecutionListeners::~ActionExecutionListeners()
{
    for (std::list<ActionExecutionListener*>::iterator i = listeners.begin(); i != listeners.end(); i++)
    {
        delete *i;
    }

    listeners.clear();
}

Engine::~Engine(void)
{
    Reset();

    // for (std::map<std::string, Strategy*>::iterator i = strategies.begin(); i != strategies.end(); i++)
    // {
    //     Strategy* strategy = i->second;
    //     if (strategy)
    //     {
    //         delete strategy;
    //     }
    // }

    strategies.clear();
}

void Engine::Reset()
{
    strategyTypeMask = 0;

    ActionNode* action = nullptr;

    while ((action = queue.Pop()) != nullptr)
    {
        delete action;
    }

    // Empty the lists before the deletes (cmangos). A reset inside of this one then does not delete the same nodes
    // again.
    ownTriggers.clear();
    hasCheckedAll = false;
    auto const oldTriggers = std::exchange(triggers, {});
    for (TriggerNode* trigger : oldTriggers)
    {
        delete trigger;
    }

    auto const oldMultipliers = std::exchange(multipliers, {});
    for (Multiplier* multiplier : oldMultipliers)
    {
        delete multiplier;
    }

    actionNodeFactories.creators.clear();
}

void Engine::InitLists(Strategy* strategy)
{
    strategy->InitMultipliers(multipliers);
    strategy->InitTriggers(triggers);
}

void Engine::Init()
{
    // Not in cmangos: "co +aoe", "stay" and "nc +debug" in one message. "nc" starts the engine again, and "stay" that
    // still waited was gone. Not an old one of a fight before this.
    queue.RemoveExpired();
    std::vector<ActionBasket*> const orders = queue.TakeOrders();
    Reset();

    hasTargetExclusions = false;
    for (std::map<std::string, Strategy*>::iterator i = strategies.begin(); i != strategies.end(); i++)
    {
        Strategy* strategy = i->second;
        strategyTypeMask |= strategy->GetType();
        hasTargetExclusions |= strategy->HasTargetExclusions();
        InitLists(strategy);
        for (auto& iter : strategy->actionNodeFactories.creators)
        {
            actionNodeFactories.creators[iter.first] = iter.second;
        }
    }

    for (ActionBasket* order : orders)
    {
        queue.Push(order);
    }

    if (testMode)
    {
        if (FILE* file = fopen("test.log", "w"))
        {
            fprintf(file, "\n");
            fclose(file);
        }
    }
}

bool Engine::DoNextAction(Unit* /*unit*/, uint32 /*depth*/, bool minimal)
{
    LogAction("--- AI Tick ---");

    if (sPlayerbotAIConfig.LogValuesPerTick)
    {
        LogValues();
    }

    bool actionExecuted = false;
    ActionBasket* basket = nullptr;
    time_t currentTime = time(nullptr);

    if (!minimal)
    {
        botAI->forceRebuff.RollBuffPendingCycle();
    }

    RenewMovementLoop();

    // Update triggers and push default actions
    ProcessTriggers(minimal);
    PushDefaultActions();

    // Those that a multiplier made less important already. They wait in the queue with their new relevance.
    std::vector<Action*> lowered;
    uint32 iterations = 0;
    uint32 iterationsPerTick = queue.Size() * (minimal ? 2 : sPlayerbotAIConfig.IterationsPerTick);

    while (++iterations <= iterationsPerTick)
    {
        basket = queue.Peek();
        if (!basket)
        {
            break;
        }

        float relevance = basket->getRelevance();  // for reference
        bool skipPrerequisites = basket->isSkipPrerequisites();

        // The basket has the highest relevance, so there is nothing else to do.
        if (minimal && relevance < 100)
        {
            break;
        }

        Event event = basket->getEvent();
        ActionNode* actionNode = queue.Pop();  // NOTE: Pop() deletes basket
        Action* action = InitializeAction(actionNode);

        if (!action)
        {
            LogAction("A:%s - UNKNOWN", actionNode->getName().c_str());
        }
        else if (IsUseful(action))
        {
            // Apply multipliers early to avoid unnecessary iterations
            float const oldRelevance = relevance;
            action->setRelevance(relevance);
            // After "flee" the bot is passive, and that multiplier stopped nearly all orders.
            bool const isFinal = event.IsOrder() || std::ranges::find(lowered, action) != lowered.end();
            for (Multiplier* multiplier : multipliers)
            {
                if (isFinal)
                {
                    break;
                }

                relevance *= GetMultiplier(multiplier, action);
                action->setRelevance(relevance);

                if (relevance <= 0)
                {
                    LogAction("Multiplier %s made action %s useless", multiplier->getName().c_str(),
                              action->getName().c_str());
                    break;
                }
            }

            // From cmangos: something else is more important now.
            if (ActionBasket* next = relevance > 0 && relevance < oldRelevance ? queue.Peek() : nullptr;
                next && next->getRelevance() > relevance)
            {
                lowered.push_back(action);
                MultiplyAndPush({NextAction(actionNode->getName(), relevance)}, relevance, skipPrerequisites, event,
                                "again");
                delete actionNode;
                continue;
            }

            // As in cmangos, the way to its range comes before the question whether a spell is possible. From too far
            // away it is not.
            bool const hasToComeCloser = relevance > 0 && action->HasToComeCloser();
            if (hasToComeCloser ? !skipPrerequisites : IsPossible(action) && relevance > 0)
            {
                if (!skipPrerequisites)
                {
                    LogAction("A:%s - PREREQ", action->getName().c_str());

                    if (MultiplyAndPush(actionNode->getPrerequisites(), relevance + 0.002f, false, event, "prereq"))
                    {
                        PushAgain(actionNode, relevance + 0.001f, event);
                        continue;
                    }
                }

                actionExecuted = ListenAndExecute(action, event);

                if (actionExecuted)
                {
                    lastSuccess = action->getName();
                    TrackMovementLoop(action);
                    LogAction("A:%s - OK", action->getName().c_str());
                    MultiplyAndPush(actionNode->getContinuers(), relevance, false, event, "cont");
                    lastRelevance = relevance;
                    delete actionNode;  // Safe memory management
                    break;
                }
                else
                {
                    LogAction("A:%s - FAILED", action->getName().c_str());
                    MultiplyAndPush(actionNode->getAlternatives(), relevance + 0.003f, false, event, "alt");
                }
            }
            else
            {
                LogAction("A:%s - IMPOSSIBLE", action->getName().c_str());
                MultiplyAndPush(actionNode->getAlternatives(), relevance + 0.003f, false, event, "alt");
            }
        }
        else
        {
            LogAction("A:%s - USELESS", action->getName().c_str());
            lastRelevance = relevance;
        }

        delete actionNode;  // Always delete after processing the action node
    }

    if (time(nullptr) - currentTime > 1)
    {
        LogAction("Execution time exceeded 1 second");
    }

    if (!actionExecuted)
    {
        LogAction("no actions executed");
    }

    queue.RemoveExpired();

    return actionExecuted;
}

void Engine::StartMovementLoop()
{
    Player* bot = botAI->GetBot();
    AiObjectContext* context = aiObjectContext;
    Unit* target = AI_VALUE(Unit*, "current target");
    movementLoop.since = std::time(nullptr);
    movementLoop.position = bot->GetWorldLocation();
    movementLoop.health = bot->GetHealth();
    movementLoop.firstTarget = target ? target->GetGUID() : ObjectGuid::Empty;
    movementLoop.firstTargetHealth = target ? target->GetHealth() : 0;
    SET_AI_VALUE(uint32, "movement loop age", 0);
}

// The time starts again as soon as the bot has moved, also before its next action. A bot that waits for a ship or that
// is paused is not stuck.
void Engine::RenewMovementLoop()
{
    constexpr float LOOP_DISTANCE = 5.0f;

    Player* bot = botAI->GetBot();
    AiObjectContext* context = aiObjectContext;
    if (botAI->IsActivityAllowedCached() && movementLoop.position.GetMapId() == bot->GetMapId() &&
        movementLoop.position.GetExactDist(bot) <= LOOP_DISTANCE &&
        !AI_VALUE(LastMovement&, "last movement").IsWaitingForTransport())
    {
        return;
    }

    StartMovementLoop();
}

// cmangos Engine::TrackLoop: how long the bot already repeats one movement action without a sign of life. That is a
// move of more than a few yards, or a fight in which somebody loses health. Another target is no sign of life.
void Engine::TrackMovementLoop(Action* action)
{
    RenewMovementLoop();

    // A jump for the look of it says nothing about whether the bot gets on.
    if (action->getName() == "jump")
    {
        return;
    }

    Player* bot = botAI->GetBot();
    AiObjectContext* context = aiObjectContext;
    Unit* target = AI_VALUE(Unit*, "current target");
    ObjectGuid const targetGuid = target ? target->GetGUID() : ObjectGuid::Empty;
    uint32 const targetHealth = target ? target->GetHealth() : 0;

    // A bot that goes from one target to another and back still fights when the first one loses health.
    bool const hurtsTarget =
        target && ((targetGuid == movementLoop.target && targetHealth < movementLoop.targetHealth) ||
                   (targetGuid == movementLoop.firstTarget && targetHealth < movementLoop.firstTargetHealth));
    bool const fights = bot->IsInCombat() && (bot->GetHealth() != movementLoop.health || hurtsTarget);

    if (!action->IsMovement() || action->getName() != movementLoop.action || fights)
    {
        movementLoop.action = action->getName();
        StartMovementLoop();
    }

    movementLoop.target = targetGuid;
    movementLoop.targetHealth = targetHealth;
    SET_AI_VALUE(uint32, "movement loop age", uint32(std::time(nullptr) - movementLoop.since));
}

ActionNode* Engine::CreateActionNode(std::string const& name)
{
    ActionNode* node = actionNodeFactories.GetContextObject(name, botAI);
    if (node)
    {
        return node;
    }

    return new ActionNode(name,
                          /*P*/ {},
                          /*A*/ {},
                          /*C*/ {});
}

bool Engine::MultiplyAndPush(std::vector<NextAction> const& actions, float forceRelevance, bool skipPrerequisites,
                             Event const& event, char const* pushType)
{
    bool pushed = false;

    for (NextAction const& nextAction : actions)
    {
        ActionNode* action = this->CreateActionNode(nextAction.getName());

        this->InitializeAction(action);

        float k = nextAction.getRelevance();

        if (forceRelevance > 0.0f)
        {
            k = forceRelevance;
        }

        if (k > 0)
        {
            this->LogAction("PUSH:%s - %f (%s)", action->getName().c_str(), k, pushType);
            queue.Push(new ActionBasket(action, k, skipPrerequisites, event));
            pushed = true;

            continue;
        }

        delete action;
    }

    return pushed;
}

ActionResult Engine::ExecuteAction(std::string const name, Event event, std::string const qualifier)
{
    bool result = false;

    ActionNode* actionNode = CreateActionNode(name);
    if (!actionNode)
    {
        return ACTION_RESULT_UNKNOWN;
    }

    Action* action = InitializeAction(actionNode);
    if (!action)
    {
        delete actionNode;
        return ACTION_RESULT_UNKNOWN;
    }

    if (!qualifier.empty())
    {
        if (Qualified* q = dynamic_cast<Qualified*>(action))
        {
            q->Qualify(qualifier);
        }
    }

    if (!IsUseful(action))
    {
        delete actionNode;
        return ACTION_RESULT_USELESS;
    }

    if (!IsPossible(action))
    {
        delete actionNode;
        return ACTION_RESULT_IMPOSSIBLE;
    }

    // Only this time. The bot also does it by itself, and then nobody asked for the reason.
    bool const wasVerbose = action->SetVerbose(true);
    result = ListenAndExecute(action, event);
    action->SetVerbose(wasVerbose);
    MultiplyAndPush(action->getContinuers(), 0.0f, false, event, "default");

    delete actionNode;

    return result ? ACTION_RESULT_OK : ACTION_RESULT_FAILED;
}

void Engine::addStrategy(std::string const name, bool init)
{
    removeStrategy(name, init);

    if (Strategy* strategy = aiObjectContext->GetStrategy(name))
    {
        std::set<std::string> siblings = aiObjectContext->GetSiblingStrategy(name);
        for (std::set<std::string>::iterator i = siblings.begin(); i != siblings.end(); i++)
        {
            removeStrategy(*i, init);
        }

        LogAction("S:+%s", strategy->getName().c_str());
        strategies[strategy->getName()] = strategy;
    }
    if (init)
    {
        Init();
    }
}

void Engine::addStrategies(std::string first, ...)
{
    addStrategy(first, false);

    va_list vl;
    va_start(vl, first);

    char const* cur;
    do
    {
        cur = va_arg(vl, char const*);
        if (cur)
        {
            addStrategy(cur, false);
        }
    } while (cur);

    Init();

    va_end(vl);
}

void Engine::addStrategiesNoInit(std::string first, ...)
{
    addStrategy(first, false);

    va_list vl;
    va_start(vl, first);

    char const* cur;
    do
    {
        cur = va_arg(vl, char const*);
        if (cur)
        {
            addStrategy(cur, false);
        }
    } while (cur);

    va_end(vl);
}

bool Engine::removeStrategy(std::string const name, bool init)
{
    std::map<std::string, Strategy*>::iterator i = strategies.find(name);
    if (i == strategies.end())
    {
        return false;
    }

    LogAction("S:-%s", name.c_str());
    strategies.erase(i);

    // As in cmangos: the formations "melee" and "queue" use the follow movement of the core, which has no end.
    Player* bot = botAI->GetBot();
    if (name == "follow" && bot->IsInWorld() &&
        bot->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE)
    {
        bot->StopMoving();
        bot->GetMotionMaster()->Clear();
    }

    if (init)
    {
        Init();
    }

    return true;
}

void Engine::removeAllStrategies()
{
    strategies.clear();
    Init();
}

bool Engine::HasStrategy(std::string const name)
{
    return strategies.find(name) != strategies.end();
}

Strategy* Engine::GetStrategy(std::string const name)
{
    std::map<std::string, Strategy*>::iterator i = strategies.find(name);
    return i != strategies.end() ? i->second : nullptr;
}

void Engine::ProcessTriggers(bool minimal)
{
    // Only a few triggers fire at the same time, so a list is faster than a map.
    std::vector<std::pair<Trigger*, Event>> fires;
    auto const findFire = [&fires](Trigger const* trigger)
    {
        return std::find_if(fires.begin(), fires.end(),
                            [trigger](std::pair<Trigger*, Event> const& fire) { return fire.first == trigger; });
    };

    // Most triggers wait for a chat command or a packet. Without a new one it is enough to check the others.
    uint32 const events = aiObjectContext->externalEvents;
    bool const checksAll = testMode || !hasCheckedAll || checkedEvents != events;
    std::vector<TriggerNode*> const& nodes = checksAll ? triggers : ownTriggers;
    if (checksAll)
    {
        ownTriggers.clear();
        hasCheckedAll = true;
        checkedEvents = events;
    }

    uint32 const now = getMSTime();
    uint32 const pass = ++aiObjectContext->triggerPasses;
    for (TriggerNode* node : nodes)
    {
        if (!node)
        {
            continue;
        }

        Trigger* trigger = node->getTrigger();
        if (!trigger)
        {
            trigger = aiObjectContext->GetTrigger(node->getName());
            node->setTrigger(trigger);
        }

        if (checksAll && trigger && !trigger->IsExternal())
        {
            ownTriggers.push_back(node);
        }

        if (!trigger || (minimal && node->getFirstRelevance() < 100))
        {
            continue;
        }

        // Several nodes can have the same trigger. Once is enough, also when the answer is no.
        if (trigger->lastPass == pass)
        {
            continue;
        }

        trigger->lastPass = pass;
        if (!testMode && !trigger->needCheck(now))
        {
            continue;
        }

        PerfMonitorOperation pmo(PERF_MON_TRIGGER, *trigger);
        Event event = trigger->Check();
        pmo.Finish();

        if (!event)
        {
            continue;
        }

        if (trigger->IsBuffTrigger() && !trigger->IsDebuffTrigger())
        {
            botAI->forceRebuff.NoteBuffProposed();
        }

        fires.emplace_back(trigger, event);
        LogAction("T:%s", trigger->getName().c_str());
    }

    for (TriggerNode* node : nodes)
    {
        if (fires.empty())
        {
            break;
        }

        if (!node)
        {
            continue;
        }

        auto const fire = findFire(node->getTrigger());
        if (fire != fires.end())
        {
            MultiplyAndPush(node->getHandlers(), 0.0f, false, fire->second, "trigger");
        }
    }

    // Only the triggers for commands and packets keep something to reset.
    if (!checksAll)
    {
        return;
    }

    for (TriggerNode* node : triggers)
    {
        if (Trigger* trigger = node ? node->getTrigger() : nullptr)
        {
            trigger->Reset();
        }
    }
}

void Engine::PushDefaultActions()
{
    for (std::map<std::string, Strategy*>::iterator i = strategies.begin(); i != strategies.end(); i++)
    {
        Strategy* strategy = i->second;
        Event emptyEvent;
        MultiplyAndPush(strategy->getDefaultActions(), 0.0f, false, emptyEvent, "default");
    }
}

std::string const Engine::ListStrategies()
{
    std::string s = "Strategies: ";

    if (strategies.empty())
    {
        return s;
    }

    for (std::map<std::string, Strategy*>::iterator i = strategies.begin(); i != strategies.end(); i++)
    {
        s.append(i->first);
        s.append(", ");
    }

    return s.substr(0, s.length() - 2);
}

std::vector<std::string> Engine::GetStrategies()
{
    std::vector<std::string> result;
    for (std::map<std::string, Strategy*>::iterator i = strategies.begin(); i != strategies.end(); i++)
    {
        result.push_back(i->first);
    }

    return result;
}

void Engine::PushAgain(ActionNode* actionNode, float relevance, Event event)
{
    std::vector<NextAction> nextAction = {NextAction(actionNode->getName(), relevance)};

    MultiplyAndPush(nextAction, relevance, true, event, "again");

    delete actionNode;
}

bool Engine::ContainsStrategy(StrategyType type)
{
    for (std::map<std::string, Strategy*>::iterator i = strategies.begin(); i != strategies.end(); i++)
    {
        if (i->second->GetType() & type)
        {
            return true;
        }
    }
    return false;
}

Action* Engine::InitializeAction(ActionNode* actionNode)
{
    Action* action = actionNode->getAction();
    if (!action)
    {
        action = aiObjectContext->GetAction(actionNode->getName());
        actionNode->setAction(action);
    }

    if (action)
    {
        action->SetReaction(false);
        // Clear duration leftovers so ListenAndExecute doesn't re-apply a stale delay
        action->ResetDuration();
    }

    return action;
}

bool Engine::IsUseful(Action* action)
{
    PerfMonitorOperation pmo(PERF_MON_CHECK, *action, "isUseful");
    return action->isUseful();
}

bool Engine::IsPossible(Action* action)
{
    PerfMonitorOperation pmo(PERF_MON_CHECK, *action, "isPossible");
    return action->isPossible();
}

float Engine::GetMultiplier(Multiplier* multiplier, Action* action)
{
    PerfMonitorOperation pmo(PERF_MON_MULTIPLIER, *multiplier);
    float const value = multiplier->GetValue(action);
    if (value <= 0.0f)
    {
        pmo.CountBlock();
    }

    return value;
}

bool Engine::ListenAndExecute(Action* action, Event event)
{
    bool actionExecuted = false;

    if (action == nullptr)
    {
        LOG_ERROR("playerbots", "Action is nullptr");

        return actionExecuted;
    }

    // The player who gave the order has logged out. Without this it counts as an event that nobody caused.
    if (event.HasOwner() && !event.getOwner())
    {
        return false;
    }

    PerfMonitorOperation pmo(*action, event);
    if (actionExecutionListeners.Before(action, event))
    {
        try
        {
            actionExecuted = actionExecutionListeners.AllowExecution(action, event) ? action->Execute(event) : true;
        }
        catch (std::exception const&)
        {
            // Who catches the error does not know the action.
            LOG_ERROR("playerbots", "Error in the action \"{}\" of {}, event \"{}\" with \"{}\"", action->getName(),
                      botAI->GetBot()->GetName(), event.GetSource(), event.getParam());
            throw;
        }
    }

    if (botAI->HasStrategy("debug", BOT_STATE_NON_COMBAT))
    {
        std::ostringstream out;
        out << "do: ";
        out << action->getName();

        if (actionExecuted)
        {
            out << " 1 (";
        }
        else
        {
            out << " 0 (";
        }

        out << action->getRelevance() << ")";

        if (!event.GetSource().empty())
        {
            out << " [" << event.GetSource() << "]";
        }

        botAI->TellMasterNoFacing(out);
    }

    actionExecuted = actionExecutionListeners.OverrideResult(action, actionExecuted, event);
    actionExecutionListeners.After(action, actionExecuted, event);

    if (actionExecuted && action->GetDuration() > 0)
    {
        botAI->SetActionDuration(action);
    }

    return actionExecuted;
}

void Engine::LogAction(char const* format, ...)
{
    Player* bot = botAI->GetBot();
    if (sPlayerbotAIConfig.LogInGroupOnly && (!bot->GetGroup() || !botAI->HasGameClientMaster()) && !testMode)
    {
        return;
    }

    char buf[1024];

    va_list ap;
    va_start(ap, format);
    vsnprintf(buf, sizeof(buf), format, ap);
    va_end(ap);

    lastAction += "|";
    lastAction += buf;
    if (lastAction.size() > 512)
    {
        lastAction = lastAction.substr(512);
        size_t pos = lastAction.find("|");
        lastAction = (pos == std::string::npos ? "" : lastAction.substr(pos));
    }

    if (testMode)
    {
        if (FILE* file = fopen("test.log", "a"))
        {
            fprintf(file, "'%s'", buf);
            fprintf(file, "\n");
            fclose(file);
        }
    }
    else
    {
        // The bots of a few hundred players wrote 10,000 lines in a second, and that took a seventh of their time.
        LOG_TRACE("playerbots", "{} {}", bot->GetName(), buf);
    }
}

std::string const Engine::ResolveStrategyName(std::string const name)
{
    if (HasStrategy(name))
    {
        return name;
    }

    Strategy* strategy = aiObjectContext->GetStrategy(name);
    return strategy ? strategy->getName() : name;
}

void Engine::ChangeStrategy(std::string const names)
{
    // All rules are made again once, after the last part.
    bool isChanged = false;
    std::vector<std::string> splitted = split(names, ',');
    for (std::vector<std::string>::iterator i = splitted.begin(); i != splitted.end(); i++)
    {
        std::string const text = Acore::String::Trim(*i);
        char const* name = text.c_str();
        switch (name[0])
        {
            case '+':
                addStrategy(name + 1, false);
                isChanged = true;
                break;
            case '-':
            {
                std::string const strategy = ResolveStrategyName(name + 1);
                isChanged |= removeStrategy(strategy, false);
                // Macros and addons know only "follow". They mean: do not come with me any more.
                if (strategy == "follow")
                {
                    isChanged |= removeStrategy("wander", false);
                }

                break;
            }
            case '~':
            {
                std::string const strategy = ResolveStrategyName(name + 1);
                if (!removeStrategy(strategy, false))
                {
                    addStrategy(strategy, false);
                }

                isChanged = true;
                break;
            }
            case '?':
                botAI->TellMaster(ListStrategies());
                break;
        }
    }

    if (isChanged)
    {
        Init();
    }
}

void Engine::LogValues()
{
    if (testMode)
    {
        return;
    }

    Player* bot = botAI->GetBot();
    if (sPlayerbotAIConfig.LogInGroupOnly && (!bot->GetGroup() || !botAI->HasGameClientMaster()))
    {
        return;
    }

    std::string const text = botAI->GetAiObjectContext()->FormatValues();
    LOG_DEBUG("playerbots", "Values for {}: {}", bot->GetName().c_str(), text.c_str());
}
