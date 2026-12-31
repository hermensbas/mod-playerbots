/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_AIOBJECTCONTEXT_H
#define PLAYERBOTS_AIOBJECTCONTEXT_H

#include "Common.h"
#include "DynamicObject.h"
#include "NamedObjectContext.h"
#include "PlayerbotAIAware.h"
#include "Strategy.h"
#include "Trigger.h"
#include "Value.h"
#include "ValueTable.h"
#include <sstream>
#include <string>

class PlayerbotAI;

typedef Strategy* (*StrategyCreator)(PlayerbotAI* botAI);
typedef Action* (*ActionCreator)(PlayerbotAI* botAI);
typedef Trigger* (*TriggerCreator)(PlayerbotAI* botAI);
typedef UntypedValue* (*ValueCreator)(PlayerbotAI* botAI);

/// Finds every action, trigger, value and strategy of a bot by its name.
class AiObjectContext : public PlayerbotAIAware
{
public:
    static BoolCalculatedValue* custom_glyphs(PlayerbotAI* botAI);  // Added for cutom glyphs
    AiObjectContext(PlayerbotAI* botAI,
                    SharedNamedObjectContextList<Strategy>& sharedStrategyContext = sharedStrategyContexts,
                    SharedNamedObjectContextList<Action>& sharedActionContext = sharedActionContexts,
                    SharedNamedObjectContextList<Trigger>& sharedTriggerContext = sharedTriggerContexts,
                    SharedNamedObjectContextList<UntypedValue>& sharedValueContext = sharedValueContexts);
    virtual ~AiObjectContext() {}

    // Bots do these lookups hundreds of times each time that they think, so the name is not copied.
    virtual Strategy* GetStrategy(std::string const& name);
    virtual std::set<std::string> GetSiblingStrategy(std::string const name);
    virtual Trigger* GetTrigger(std::string const& name);
    virtual Action* GetAction(std::string const& name);
    virtual UntypedValue* GetUntypedValue(std::string const& name);

    template <class T>
    Value<T>* GetValue(std::string const& name)
    {
        return dynamic_cast<Value<T>*>(GetUntypedValue(name));
    }

    template <class T>
    Value<T>* GetValue(std::string const& name, std::string const& param)
    {
        return GetValue<T>(name + "::" + param);
    }

    template <class T>
    Value<T>* GetValue(std::string const& name, int32 param)
    {
        return GetValue<T>(name, std::to_string(param));
    }

    // Almost every name is a fixed text in the code. These find the value without a string.
    template <class T, std::size_t N>
    Value<T>* GetValue(char const (&name)[N])
    {
        return GetValue<T>(GetKey<T>(name), [&] { return std::string(name); });
    }

    template <class T, std::size_t N>
    Value<T>* GetValue(char const (&name)[N], std::string const& param)
    {
        return GetValue<T>(ValueTable::Hash(GetKey<T>(name), param), [&] { return name + ("::" + param); });
    }

    template <class T, std::size_t N>
    Value<T>* GetValue(char const (&name)[N], int32 param)
    {
        // The bit tells the number 0 from an empty text.
        return GetValue<T>(ValueTable::Hash(GetKey<T>(name), uint64(1) << 32 | uint32(param)),
                           [&] { return name + ("::" + std::to_string(param)); });
    }

    // Removes the old values that have a parameter, such as "item usage::1234". A bot gets a new one for each item,
    // spell and creature that it ever looks at, and they stayed as long as the bot. Values without a parameter are only
    // a few hundred, and other objects can keep a pointer to them.
    void ClearExpiredValues();

    std::set<std::string> GetValues();
    std::set<std::string> GetSupportedStrategies();
    std::string const FormatValues();

    std::vector<std::string> Save();
    void Load(std::vector<std::string> data);

    // How many chat commands and packets the triggers got (ExternalEventHelper).
    uint32 externalEvents = 0;
    // How many times Engine::ProcessTriggers ran (Trigger::lastPass).
    uint32 triggerPasses = 0;

    static void BuildAllSharedContexts();

    static void BuildSharedContexts();
    static void BuildSharedStrategyContexts(SharedNamedObjectContextList<Strategy>& strategyContexts);
    static void BuildSharedActionContexts(SharedNamedObjectContextList<Action>& actionContexts);
    static void BuildSharedTriggerContexts(SharedNamedObjectContextList<Trigger>& triggerContexts);
    static void BuildSharedValueContexts(SharedNamedObjectContextList<UntypedValue>& valueContexts);

protected:
    NamedObjectContextList<Strategy> strategyContexts;
    NamedObjectContextList<Action> actionContexts;
    NamedObjectContextList<Trigger> triggerContexts;
    NamedObjectContextList<UntypedValue> valueContexts;

private:
    template <class T, std::size_t N>
    static uint64 GetKey(char const (&name)[N])
    {
        return ValueTable::Hash(reinterpret_cast<uintptr_t>(&ValueTable::TYPE<T>), std::string_view(name, N - 1));
    }

    template <class T, class GetName>
    Value<T>* GetValue(uint64 key, GetName const& getName)
    {
        if (void* found = _valueTable.Find(key))
        {
            return static_cast<Value<T>*>(found);
        }

        Value<T>* const value = GetValue<T>(getName());
        if (value)
        {
            _valueTable.Add(key, value);
        }

        return value;
    }

    // The values themselves belong to valueContexts. ClearExpiredValues removes some of them, and then this is empty.
    ValueTable _valueTable;

    static SharedNamedObjectContextList<Strategy> sharedStrategyContexts;
    static SharedNamedObjectContextList<Action> sharedActionContexts;
    static SharedNamedObjectContextList<Trigger> sharedTriggerContexts;
    static SharedNamedObjectContextList<UntypedValue> sharedValueContexts;
};

#endif
