/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 *
 * Ported from cmangos/playerbots
 */

#ifndef _PLAYERBOT_REACTIONENGINE_H
#define _PLAYERBOT_REACTIONENGINE_H

#include "Engine.h"

/// An action that runs beside the normal turn, and for how long.
struct Reaction
{
    /// Is there an action?
    bool IsValid() const { return action != nullptr; }
    /// Does it still take some time?
    bool IsActive() const { return IsValid() ? duration > 100U : false; }
    /// Forgets the action.
    void Reset()
    {
        action = nullptr;
        duration = 0U;
    }

    /// Counts the time down.
    /// @return true when it is over
    bool Update(uint32 elapsed);

    /// The action, and the time that it takes.
    void SetAction(Action* inAction);
    /// The action, or nullptr when there is none.
    Action* GetAction() const { return action; }

    /// Why it happens.
    void SetEvent(Event const& inEvent) { event = Event(inEvent); }
    /// Why it happens.
    Event& GetEvent() { return event; }

    /// How long it takes, in milliseconds.
    void SetDuration(uint32 inDuration) { duration = inDuration; }
    /// May it stop the cast of the bot?
    bool ShouldInterruptCast() const { return action ? action->ShouldReactionInterruptCast() : false; }
    /// May it stop the movement of the bot?
    bool ShouldInterruptMovement() const { return action ? action->ShouldReactionInterruptMovement() : false; }

private:
    Event event;
    Action* action = nullptr;
    uint32 duration = 0U;
};

/// An engine for things that cannot wait for the next turn.
class ReactionEngine : public Engine
{
public:
    /// For one bot.
    ReactionEngine(PlayerbotAI* botAI, AiObjectContext* factory);

    /// Forgets what it does and what should come next.
    void ResetReactions();
    /// Looks for something urgent, and does it.
    /// @return true while the bot is busy with it
    bool Update(uint32 elapsed, bool minimal, bool canControlSelf, bool& reactionFound);
    /// Is the bot busy with something urgent?
    bool IsReacting() const { return ongoingReaction.IsValid(); }
    /// Did it find something urgent that has not begun yet?
    bool HasIncomingReaction() const { return incomingReaction.IsValid(); }
    /// How long this action still takes: the one that is going on, or the next one.
    void SetReactionDuration(Action const* action);
    /// The one that is going on, else the next one, else nullptr.
    Reaction const* GetReaction() const;

private:
    /// Asks the triggers.
    /// @return true when there is something urgent to do
    bool FindReaction(bool minimal, bool canControlSelf);
    /// Counts the multipliers of the normal engine too, so that they can forbid it.
    float ApplyMainEngineMultipliers(Action* reaction, float relevance);
    /// Does the action that it found.
    /// @return true when it worked
    bool StartReaction();
    /// Ends what is going on.
    void StopReaction();

    /// Is it time to ask the triggers again?
    bool CanUpdateAIReaction() const;

    /// Finds the action of this node, and marks it as urgent.
    Action* InitializeAction(ActionNode* actionNode) override;
    /// Takes the triggers and multipliers for urgent things from this strategy.
    void InitLists(Strategy* strategy) override;

protected:
    Reaction incomingReaction;
    Reaction ongoingReaction;

private:
    uint32 aiReactionUpdateDelay;
};

#endif
