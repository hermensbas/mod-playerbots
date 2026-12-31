/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TRIGGER_H
#define PLAYERBOTS_TRIGGER_H

#include "Action.h"

class PlayerbotAI;
class Unit;

/// Says when: yes or no.
class Trigger : public AiNamedObject
{
public:
    /// `checkInterval`: the time between two checks, in seconds, or from 100 on in milliseconds.
    Trigger(PlayerbotAI* botAI, const std::string name = "trigger", int32_t checkInterval = 1);

    /// Nothing to clean up.
    virtual ~Trigger() {}

    /// Asks once. The event is empty when the answer is no.
    virtual Event Check();
    /// Something happened with this name: an order with its text.
    virtual void ExternalEvent([[maybe_unused]] std::string const param, [[maybe_unused]] Player* owner = nullptr) {}
    /// Something happened with this name: a packet.
    virtual void ExternalEvent([[maybe_unused]] WorldPacket& packet, [[maybe_unused]] Player* owner = nullptr) {}
    /// It only fires after a chat command or a packet (ExternalEvent).
    virtual bool IsExternal() const { return false; }
    /// Is it so now?
    virtual bool IsActive() { return false; }
    /// Is it about a buff that is not there?
    virtual bool IsBuffTrigger() { return false; }
    /// Is it about a debuff that is not there?
    virtual bool IsDebuffTrigger() { return false; }
    /// Actions that always follow, beside those of the strategy.
    virtual std::vector<NextAction> getHandlers() { return {}; }
    /// Nothing to do. Only for classes that build on it.
    void Update() {}
    /// Forgets what happened. Comes after each turn.
    virtual void Reset() {}
    /// About whom it is.
    virtual Unit* GetTarget();
    /// The value that knows about whom it is.
    virtual Value<Unit*>* GetTargetValue();
    /// Its target is the value "self target".
    virtual std::string const GetTargetName() { return "self target"; }

    /// Is it time to ask again?
    virtual bool needCheck(uint32 now);

    // The pass (AiObjectContext::triggerPasses) in which Engine::ProcessTriggers asked it last.
    uint32 lastPass = 0;

protected:
    int32_t checkInterval;
    uint32_t lastCheckTime;
};

/// A trigger with the actions that follow from it.
class TriggerNode
{
public:
    /// `handlers`: what to do when the trigger says yes.
    TriggerNode(std::string const& name, std::vector<NextAction> handlers = {})
        : trigger(nullptr), handlers(std::move(handlers)), name(name)
    {
    }

    /// The trigger itself, or nullptr as long as the engine did not look for it.
    Trigger* getTrigger() { return trigger; }
    /// Remembers the trigger that belongs to the name.
    void setTrigger(Trigger* trigger) { this->trigger = trigger; }
    /// The name of the trigger.
    std::string const& getName() const { return name; }

    /// What to do: from the strategy and from the trigger itself.
    std::vector<NextAction> getHandlers()
    {
        std::vector<NextAction> result = this->handlers;

        if (trigger != nullptr)
        {
            std::vector<NextAction> extra = trigger->getHandlers();
            result.insert(result.end(), extra.begin(), extra.end());
        }

        return result;
    }

    /// How important its first action is, or -1 without one.
    float getFirstRelevance()
    {
        if (this->handlers.size() > 0)
        {
            return this->handlers[0].getRelevance();
        }

        return -1;
    }

private:
    Trigger* trigger;
    std::vector<NextAction> handlers;
    const std::string name;
};

#endif
