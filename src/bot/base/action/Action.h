/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ACTION_H
#define PLAYERBOTS_ACTION_H

#include "AiObject.h"
#include "Event.h"
#include "Value.h"
#include <utility>

class PlayerbotAI;
class Unit;

/// The name of an action, and how important it is now.
class NextAction
{
public:
    /// `relevance`: the action with the highest one comes first.
    NextAction(std::string const name, float relevance = 0.0f)
        : relevance(relevance), name(name) {}  // name after relevance - whipowill

    /// Its name.
    std::string const& getName() const { return name; }
    /// The higher, the earlier it comes.
    float getRelevance() const { return relevance; }

    /// Both lists, one after the other.
    static std::vector<NextAction> merge(std::vector<NextAction> const& what, std::vector<NextAction> const& with)
    {
        std::vector<NextAction> result = {};

        for (NextAction const& action : what)
        {
            result.push_back(action);
        }

        for (NextAction const& action : with)
        {
            result.push_back(action);
        }

        return result;
    };

private:
    float relevance;
    std::string name;
};

/// One thing that a bot can do.
class Action : public AiNamedObject
{
public:
    enum class ActionThreatType
    {
        None = 0,
        Single = 1,
        Aoe = 2
    };

    /// Its name is "action", unless a class that builds on it gives another one.
    Action(PlayerbotAI* botAI, std::string const name = "action")
        : AiNamedObject(botAI, name), verbose(false) {}  // verbose after ainamedobject - whipowill
    /// Nothing to clean up.
    virtual ~Action(void) {}

    /// Does the action.
    /// @return true when it worked
    virtual bool Execute([[maybe_unused]] Event event) { return true; }

    /**
     * @brief First validation check - determines if this action is contextually useful
     *
     * Performs lightweight checks to evaluate whether the action makes sense
     * in the current situation. Called before isPossible() during action selection.
     *
     * @return true if the action is useful, false otherwise
     */
    virtual bool isUseful() { return true; }

    /**
     * @brief Second validation check - determines if this action can be executed
     *
     * Performs hard pre-execution validation against the event and game state.
     * Called after isUseful() passes, before Execute().
     *
     * @return true if the action is possible, false otherwise
     */
    virtual bool isPossible() { return true; }

    /// What must happen before it.
    virtual std::vector<NextAction> getPrerequisites() { return {}; }
    /// Whether the bot first has to come closer to its target for this. Then the way there is a prerequisite.
    virtual bool HasToComeCloser() { return false; }
    /// What to do when it does not work.
    virtual std::vector<NextAction> getAlternatives() { return {}; }
    /// What to do after it.
    virtual std::vector<NextAction> getContinuers() { return {}; }
    /// It makes no threat.
    virtual ActionThreatType getThreatType() { return ActionThreatType::None; }
    /// Can the bot also do it while it is stunned, afraid or charmed?
    virtual bool isUsefulWithoutControl() { return false; }
    /// Does this action move the bot?
    virtual bool IsMovement() const { return false; }
    /// Nothing to do. Only for classes that build on it.
    void Update() {}
    /// Nothing to do. Only for classes that build on it.
    void Reset() {}
    /// For whom or against whom it is.
    virtual Unit* GetTarget();
    /// The value that knows the target.
    virtual Value<Unit*>* GetTargetValue();
    /// Its target is the value "self target".
    virtual std::string const GetTargetName() { return "self target"; }
    /// Whether it tells the player why it fails. Returns what it did before.
    bool SetVerbose(bool isVerbose) { return std::exchange(verbose, isVerbose); }
    /// How important the action was when the engine chose it.
    void setRelevance(uint32 relevance1) { relevance = relevance1; };
    /// How important the action was when the engine chose it.
    virtual float getRelevance() { return relevance; }

    // Reaction system
    /// Is it an action that cannot wait for the turn of the bot?
    bool IsReaction() const { return reaction; }
    /// Marks an action that cannot wait for the turn of the bot.
    void SetReaction(bool inReaction) { reaction = inReaction; }
    /// How long the bot has to wait after it, in milliseconds.
    uint32 GetDuration() const { return duration; }
    /// No time to wait after it.
    void ResetDuration() { duration = 0; }
    /// May this action stop a cast, when it cannot wait?
    virtual bool ShouldReactionInterruptCast() const { return false; }
    /// May this action stop a movement, when it cannot wait?
    virtual bool ShouldReactionInterruptMovement() const { return false; }

protected:
    /// How long the bot has to wait after it, in milliseconds.
    void SetDuration(uint32 inDuration) { duration = inDuration; }
    bool verbose;
    float relevance = 0;
    bool reaction = false;
    uint32 duration = 0;
};

/// An action with what must happen before it, in place of it and after it.
class ActionNode
{
public:
    /// The names of what comes before the action, in place of it and after it.
    ActionNode(std::string name, std::vector<NextAction> prerequisites = {}, std::vector<NextAction> alternatives = {},
               std::vector<NextAction> continuers = {})
        : name(std::move(name)),
          action(nullptr),
          continuers(continuers),
          alternatives(alternatives),
          prerequisites(prerequisites)
    {
    }

    /// Nothing to clean up.
    virtual ~ActionNode() = default;

    /// The action itself, or nullptr as long as the engine did not look for it.
    Action* getAction() { return action; }
    /// Remembers the action that belongs to the name.
    void setAction(Action* action) { this->action = action; }
    /// The name of the action.
    std::string const& getName() const { return name; }

    /// What to do after it: from this node and from the action itself.
    std::vector<NextAction> getContinuers() { return NextAction::merge(this->continuers, action->getContinuers()); }
    /// What to do when it does not work: from this node and from the action itself.
    std::vector<NextAction> getAlternatives()
    {
        return NextAction::merge(this->alternatives, action->getAlternatives());
    }
    /// What must happen before it: from this node and from the action itself.
    std::vector<NextAction> getPrerequisites()
    {
        return NextAction::merge(this->prerequisites, action->getPrerequisites());
    }

private:
    const std::string name;
    Action* action;
    std::vector<NextAction> continuers;
    std::vector<NextAction> alternatives;
    std::vector<NextAction> prerequisites;
};

/// An action that waits in the queue, with its importance and its cause.
class ActionBasket
{
public:
    /// Puts an action in the queue. The time from now on counts for `isExpired`.
    ActionBasket(ActionNode* action, float relevance, bool skipPrerequisites, Event event);

    /// Nothing to clean up.
    virtual ~ActionBasket(void) {}

    /// The higher, the earlier it comes.
    float getRelevance() { return relevance; }
    /// The action, with what must happen before it and in place of it.
    ActionNode* getAction() { return action; }
    /// Why the action is in the queue.
    Event getEvent() { return event; }
    /// Is the action already there for the second time, after what must come before it?
    bool isSkipPrerequisites() { return skipPrerequisites; }
    /// Changes how important it is.
    void setRelevance(float relevance) { this->relevance = relevance; }
    /// Changes why it is in the queue.
    void setEvent(Event const& newEvent) { event = newEvent; }
    /// Does it wait for this many milliseconds or longer?
    bool isExpired(uint32_t msecs);

private:
    ActionNode* action;
    float relevance;
    bool skipPrerequisites;
    Event event;
    uint32_t created;
};

#endif
