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
    /// Makes the value "custom glyphs".
    static BoolCalculatedValue* custom_glyphs(PlayerbotAI* botAI);  // Added for cutom glyphs
    /// Takes the lists of names of its class. Without them those that all classes have.
    AiObjectContext(PlayerbotAI* botAI,
                    SharedNamedObjectContextList<Strategy>& sharedStrategyContext = sharedStrategyContexts,
                    SharedNamedObjectContextList<Action>& sharedActionContext = sharedActionContexts,
                    SharedNamedObjectContextList<Trigger>& sharedTriggerContext = sharedTriggerContexts,
                    SharedNamedObjectContextList<UntypedValue>& sharedValueContext = sharedValueContexts);
    /// Nothing to clean up.
    virtual ~AiObjectContext() {}

    /// Bots do these lookups hundreds of times each time that they think, so the name is not copied.
    virtual Strategy* GetStrategy(std::string const& name);
    /// The strategies that cannot be on together with this one.
    virtual std::set<std::string> GetSiblingStrategy(std::string const name);
    /// The trigger with this name, or nullptr.
    virtual Trigger* GetTrigger(std::string const& name);
    /// The action with this name, or nullptr.
    virtual Action* GetAction(std::string const& name);
    /// The value with this name, or nullptr.
    virtual UntypedValue* GetUntypedValue(std::string const& name);

    /// The value with this name and type, or nullptr.
    template <class T>
    Value<T>* GetValue(std::string const& name)
    {
        return dynamic_cast<Value<T>*>(GetUntypedValue(name));
    }

    /// The value with this name and parameter.
    template <class T>
    Value<T>* GetValue(std::string const& name, std::string const& param)
    {
        return GetValue<T>(name + "::" + param);
    }

    /// The value with this name and a number as parameter.
    template <class T>
    Value<T>* GetValue(std::string const& name, int32 param)
    {
        return GetValue<T>(name, std::to_string(param));
    }

    /// Almost every name is a fixed text in the code. These find the value without a string.
    template <class T, std::size_t N>
    Value<T>* GetValue(char const (&name)[N])
    {
        return GetValue<T>(GetKey<T>(name), [&] { return std::string(name); });
    }

    /// The same for a name in the code: finds it by its hash, without making the text.
    template <class T, std::size_t N>
    Value<T>* GetValue(char const (&name)[N], std::string const& param)
    {
        return GetValue<T>(ValueTable::Hash(GetKey<T>(name), param), [&] { return name + ("::" + param); });
    }

    /// The same for a name in the code and a number as parameter.
    template <class T, std::size_t N>
    Value<T>* GetValue(char const (&name)[N], int32 param)
    {
        // The bit tells the number 0 from an empty text.
        return GetValue<T>(ValueTable::Hash(GetKey<T>(name), uint64(1) << 32 | uint32(param)),
                           [&] { return name + ("::" + std::to_string(param)); });
    }

    /// Removes the old values that have a parameter, such as "item usage::1234". A bot gets a new one for each item,
    /// spell and creature that it ever looks at, and they stayed as long as the bot. Values without a parameter are
    /// only a few hundred, and other objects can keep a pointer to them.
    void ClearExpiredValues();

    /// The names of the values that the bot has asked for.
    std::set<std::string> GetValues();
    /// The names of all strategies that a bot of this class can have.
    std::set<std::string> GetSupportedStrategies();
    /// All values as one text.
    std::string const FormatValues();

    /// The values to save, each as "name>text".
    std::vector<std::string> Save();
    /// Reads the saved values.
    void Load(std::vector<std::string> data);

    // How many chat commands and packets the triggers got (ExternalEventHelper).
    uint32 externalEvents = 0;
    // How many times Engine::ProcessTriggers ran (Trigger::lastPass).
    uint32 triggerPasses = 0;

    /// Makes the lists of names for all classes. Once, at the start.
    static void BuildAllSharedContexts();

    /// Makes the lists of names that all bots of this class share.
    static void BuildSharedContexts();
    /// Adds the strategies of this class to the list of names.
    static void BuildSharedStrategyContexts(SharedNamedObjectContextList<Strategy>& strategyContexts);
    /// Adds the actions of this class to the list of names.
    static void BuildSharedActionContexts(SharedNamedObjectContextList<Action>& actionContexts);
    /// Adds the triggers of this class to the list of names.
    static void BuildSharedTriggerContexts(SharedNamedObjectContextList<Trigger>& triggerContexts);
    /// Adds the values of this class to the list of names.
    static void BuildSharedValueContexts(SharedNamedObjectContextList<UntypedValue>& valueContexts);

protected:
    NamedObjectContextList<Strategy> strategyContexts;
    NamedObjectContextList<Action> actionContexts;
    NamedObjectContextList<Trigger> triggerContexts;
    NamedObjectContextList<UntypedValue> valueContexts;

private:
    /// The hash of a name and a type.
    template <class T, std::size_t N>
    static uint64 GetKey(char const (&name)[N])
    {
        return ValueTable::Hash(reinterpret_cast<uintptr_t>(&ValueTable::TYPE<T>), std::string_view(name, N - 1));
    }

    /// The value with this hash. Looks for its name only when the hash is new.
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
