/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_VALUE_H
#define PLAYERBOTS_VALUE_H

#include "AiObject.h"
#include "ObjectGuid.h"
#include "PerfMonitor.h"
#include "Timer.h"
#include "Unit.h"
#include <time.h>
#include <unordered_map>

class PlayerbotAI;
class Unit;

// For a value that searches the map or walks over the group: one search for each turn of a bot, however often it is
// asked. With 1 each question is a new search, and a number below 100 counts as seconds.
constexpr int32 ONCE_PER_TURN = 100;

/// From where and in which direction the bot ran away, and when.
class FleeInfo
{
public:
    Position fromPos;
    float radius;
    float angle;
    uint32 timestamp;
};

struct CreatureData;

/// The base of all values, for lists and for saving.
class UntypedValue : public AiNamedObject
{
public:
    /// The value with this name.
    UntypedValue(PlayerbotAI* botAI, std::string const name) : AiNamedObject(botAI, name) {}
    /// Nothing to clean up.
    virtual ~UntypedValue() {}
    /// Nothing to do. Only for classes that build on it.
    virtual void Update() {}
    /// Forgets the answer.
    virtual void Reset() {}
    /// The answer as text, for the log and the order "values".
    virtual std::string const Format() { return "?"; }
    /// The answer as text to save, or "?" when it is not saved.
    virtual std::string const Save() { return "?"; }
    /// Reads a saved text.
    /// @return false when it is wrong
    virtual bool Load([[maybe_unused]] std::string const value) { return false; }

    /// Seconds since the last change, for a value that remembers it.
    virtual uint32 LastChangeDelay() { return 0; }

    /// The next Get calculates the value again, so nothing is lost without it (AiObjectContext::ClearExpiredValues).
    virtual bool IsExpired() { return false; }
};

/// The answer to one question.
template <class T>
class Value
{
public:
    /// Nothing to clean up.
    virtual ~Value() {}
    /// The answer. Calculates it when it is too old.
    virtual T Get() = 0;
    /// The last answer, also when it is old.
    virtual T LazyGet() = 0;
    /// The answer itself, to change it.
    virtual T& RefGet() = 0;
    /// Forgets the answer.
    virtual void Reset() {}
    /// Sets the answer.
    virtual void Set(T value) = 0;
    /// The answer.
    operator T() { return Get(); }
};

/// A value that is calculated again after a time.
template <class T>
class CalculatedValue : public UntypedValue, public Value<T>
{
public:
    /// `checkInterval`: how long an answer is good, in seconds, or from 100 on in milliseconds. 1 = calculate it every
    /// time.
    CalculatedValue(PlayerbotAI* botAI, std::string const name = "value", uint32 checkInterval = 1)
        : UntypedValue(botAI, name),
          checkInterval(checkInterval == 1 ? 1
                                           : (checkInterval < 100 ? checkInterval * IN_MILLISECONDS : checkInterval)),
          lastCheckTime(0)
    {
    }

    /// Nothing to clean up.
    virtual ~CalculatedValue() {}

    /// The answer. Calculates it when it is too old.
    T Get() override
    {
        if (checkInterval < 2)
        {
            PerfMonitorOperation pmo(PERF_MON_VALUE, *this);
            value = Calculate();
        }
        else
        {
            // getMSTime() wraps every ~49.7 days: keep uint32 so the compare wraps with it.
            uint32 now = getMSTime();
            if (!lastCheckTime || now - lastCheckTime >= checkInterval)
            {
                lastCheckTime = now;
                PerfMonitorOperation pmo(PERF_MON_VALUE, *this);
                value = Calculate();
            }
        }
        return value;
    }

    /// The last answer, also when it is old.
    T LazyGet() override
    {
        if (!lastCheckTime)
        {
            return Get();
        }

        return value;
    }
    /// The answer itself. Calculates it when it is too old.
    T& RefGet() override
    {
        if (checkInterval < 2)
        {
            PerfMonitorOperation pmo(PERF_MON_VALUE, *this);
            value = Calculate();
        }
        else
        {
            // getMSTime() wraps every ~49.7 days: keep uint32 so the compare wraps with it.
            uint32 now = getMSTime();
            if (!lastCheckTime || now - lastCheckTime >= checkInterval)
            {
                lastCheckTime = now;
                PerfMonitorOperation pmo(PERF_MON_VALUE, *this);
                value = Calculate();
            }
        }
        return value;
    }
    /// Sets the answer, until it is too old.
    void Set(T val) override { value = val; }
    /// Nothing to do. Only for classes that build on it.
    void Update() override {}
    /// Calculates it again at the next question.
    void Reset() override { lastCheckTime = 0; }
    /// Is the answer too old?
    bool IsExpired() override
    {
        return checkInterval < 2 || !lastCheckTime || getMSTime() - lastCheckTime >= checkInterval;
    }

protected:
    /// Finds the answer.
    virtual T Calculate() = 0;

    uint32 checkInterval;
    uint32 lastCheckTime;
    T value;
};

/// A value that is calculated once, and kept until somebody resets it.
template <class T>
class SingleCalculatedValue : public CalculatedValue<T>
{
public:
    /// Its name is "value", unless a class that builds on it gives another one.
    SingleCalculatedValue(PlayerbotAI* botAI, std::string const name = "value") : CalculatedValue<T>(botAI, name)
    {
        this->Reset();
    }

    /// The answer. Calculates it only at the first question.
    T Get() override
    {
        time_t now = time(0);
        if (!this->lastCheckTime)
        {
            this->lastCheckTime = now;
            PerfMonitorOperation pmo(PERF_MON_VALUE, *this);
            this->value = this->Calculate();
        }

        return this->value;
    }
};

/// A value that also remembers its last other result, and when it changed.
template <class T>
class MemoryCalculatedValue : public CalculatedValue<T>
{
public:
    /// `checkInterval`: how long an answer is good, in seconds, or from 100 on in milliseconds.
    MemoryCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int32 checkInterval = 1)
        : CalculatedValue<T>(botAI, name, checkInterval)
    {
        lastChangeTime = time(0);
    }

    /// Does this count as no change?
    virtual bool EqualToLast(T value) = 0;
    /// Is it too early for a new change, or is there none?
    virtual bool CanCheckChange() { return time(0) - lastChangeTime < minChangeInterval || EqualToLast(this->value); }

    /// Remembers a change, and when it was.
    /// @return true when there is one
    virtual bool UpdateChange()
    {
        if (CanCheckChange())
        {
            return false;
        }

        lastChangeTime = time(0);
        lastValue = this->value;
        return true;
    }

    /// Sets the answer, and looks whether that is a change.
    void Set(T value) override
    {
        CalculatedValue<T>::Set(value);
        UpdateChange();
    }

    /// The answer, and looks whether it changed.
    T Get() override
    {
        this->value = CalculatedValue<T>::Get();
        UpdateChange();
        return this->value;
    }

    /// The last answer, also when it is old.
    T LazyGet() override { return this->value; }

    /// When it changed for the last time.
    time_t LastChangeOn()
    {
        Get();
        UpdateChange();
        return lastChangeTime;
    }

    /// How many seconds ago it changed.
    uint32 LastChangeDelay() override { return time(0) - LastChangeOn(); }

    /// Forgets the answer, and counts from now on again.
    void Reset() override
    {
        CalculatedValue<T>::Reset();
        lastChangeTime = time(0);
    }

    /// It remembers what it was before.
    bool IsExpired() override { return false; }

protected:
    T lastValue;
    uint32 minChangeInterval = 0;
    time_t lastChangeTime;
};

/// A value that keeps a list of its last changes.
template <class T>
class LogCalculatedValue : public MemoryCalculatedValue<T>
{
public:
    /// `checkInterval`: how long an answer is good, in seconds, or from 100 on in milliseconds.
    LogCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int32 checkInterval = 1)
        : MemoryCalculatedValue<T>(botAI, name, checkInterval)
    {
    }

    /// Adds a change to the list.
    /// @return true when there is one
    bool UpdateChange() override
    {
        // cmangos has the opposite condition: it logs each look at a value that did not change, so its log holds
        // the last seconds and not the last changes.
        if (!MemoryCalculatedValue<T>::UpdateChange())
        {
            return false;
        }

        valueLog.push_back(std::make_pair(this->value, time(0)));

        if (valueLog.size() > logLength)
        {
            valueLog.pop_front();
        }
        return true;
    }

    /// The last answers, and when each of them came.
    std::list<std::pair<T, time_t>> ValueLog() { return valueLog; }

    /// Forgets the answer and the list.
    void Reset() override
    {
        MemoryCalculatedValue<T>::Reset();
        valueLog.clear();
    }

protected:
    std::list<std::pair<T, time_t>> valueLog;
    uint8 logLength = 10;
};

/// A calculated number up to 255.
class Uint8CalculatedValue : public CalculatedValue<uint8>
{
public:
    /// `checkInterval`: how long an answer is good, in seconds, or from 100 on in milliseconds.
    Uint8CalculatedValue(PlayerbotAI* botAI, std::string const name = "value", uint32 checkInterval = 1)
        : CalculatedValue<uint8>(botAI, name, checkInterval)
    {
    }

    /// The answer as text.
    std::string const Format() override;
};

/// A calculated number.
class Uint32CalculatedValue : public CalculatedValue<uint32>
{
public:
    /// `checkInterval`: how long an answer is good, in seconds, or from 100 on in milliseconds.
    Uint32CalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int checkInterval = 1)
        : CalculatedValue<uint32>(botAI, name, checkInterval)
    {
    }

    /// The answer as text.
    std::string const Format() override;
};

/// A calculated number with decimals.
class FloatCalculatedValue : public CalculatedValue<float>
{
public:
    /// `checkInterval`: how long an answer is good, in seconds, or from 100 on in milliseconds.
    FloatCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int checkInterval = 1)
        : CalculatedValue<float>(botAI, name, checkInterval)
    {
    }

    /// The answer as text.
    std::string const Format() override;
};

/// A calculated yes or no.
class BoolCalculatedValue : public CalculatedValue<bool>
{
public:
    /// `checkInterval`: how long an answer is good, in seconds, or from 100 on in milliseconds.
    BoolCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int checkInterval = 1)
        : CalculatedValue<bool>(botAI, name, checkInterval)
    {
    }

    /// "true" or "false".
    std::string const Format() override { return Calculate() ? "true" : "false"; }
};

/// A calculated player or creature. It keeps the GUID, because the unit can be gone.
class UnitCalculatedValue : public CalculatedValue<Unit*>
{
public:
    /// `checkInterval`: how long an answer is good, in seconds, or from 100 on in milliseconds.
    UnitCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int32 checkInterval = 1);

    /// The name of the unit.
    std::string const Format() override;
    /// The unit, or nullptr when there is none or it is gone.
    Unit* Get() override;
    /// Remembers the unit by its GUID.
    void Set(Unit* unit) override;

private:
    // Of the last search. The unit can be gone when the value is asked for again.
    ObjectGuid unitGuid;
};

/// A calculated list of creatures from the database.
class CDPairListCalculatedValue : public CalculatedValue<std::vector<CreatureData const*>>
{
public:
    /// `checkInterval`: how long an answer is good, in seconds, or from 100 on in milliseconds.
    CDPairListCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int32 checkInterval = 1);

    /// The list as text.
    std::string const Format() override;
};

/// A calculated GUID.
class ObjectGuidCalculatedValue : public CalculatedValue<ObjectGuid>
{
public:
    /// `checkInterval`: how long an answer is good, in seconds, or from 100 on in milliseconds.
    ObjectGuidCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int32 checkInterval = 1);

    /// The number of the GUID.
    std::string const Format() override;
};

/// A calculated list of GUIDs.
class ObjectGuidListCalculatedValue : public CalculatedValue<GuidVector>
{
public:
    /// `checkInterval`: how long an answer is good, in seconds, or from 100 on in milliseconds.
    ObjectGuidListCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int32 checkInterval = 1);

    /// The list as text.
    std::string const Format() override;
};

/// A value that somebody sets. Nothing calculates it.
template <class T>
class ManualSetValue : public UntypedValue, public Value<T>
{
public:
    /// `defaultValue`: the answer as long as nobody sets it, and after `Reset`.
    ManualSetValue(PlayerbotAI* botAI, T defaultValue, std::string const name = "value")
        : UntypedValue(botAI, name), value(defaultValue), defaultValue(defaultValue)
    {
    }

    /// Nothing to clean up.
    virtual ~ManualSetValue() {}

    /// What somebody set.
    T Get() override { return value; }
    /// What somebody set.
    T LazyGet() override { return value; }
    /// The answer itself, to change it.
    T& RefGet() override { return value; }
    /// Sets the answer.
    void Set(T val) override { value = val; }
    /// Nothing to do. Only for classes that build on it.
    void Update() override {}
    /// Back to the first answer.
    void Reset() override { value = defaultValue; }

protected:
    T value;
    T defaultValue;
};

/// A player or creature that somebody sets.
class UnitManualSetValue : public ManualSetValue<Unit*>
{
public:
    /// `defaultValue`: the unit as long as nobody sets one.
    UnitManualSetValue(PlayerbotAI* botAI, Unit* defaultValue, std::string const name = "value")
        : ManualSetValue<Unit*>(botAI, defaultValue, name)
    {
    }

    /// The name of the unit.
    std::string const Format() override;
    /// The child keeps the GUID. A pointer to a unit can be gone when somebody asks for it.
    Unit* Get() override = 0;
    /// Sets the unit, or nullptr for none.
    void Set(Unit* unit) override = 0;
    /// From now on there is none.
    void Reset() override { Set(nullptr); }
};

/// How far apart the bots stand on the order "disperse".
class DisperseDistanceValue : public ManualSetValue<float>
{
public:
    /// `defaultValue`: -1 = not switched on.
    DisperseDistanceValue(PlayerbotAI* botAI, float defaultValue = -1.0f, std::string const name = "disperse distance")
        : ManualSetValue<float>(botAI, defaultValue, name)
    {
    }

    /// The distance as text.
    std::string const Save() override;
    /// Reads the distance.
    bool Load(std::string const text) override;
};

/// Where the bot ran away from in the last seconds.
class RecentlyFleeInfo : public ManualSetValue<std::list<FleeInfo>&>
{
public:
    /// Its name is "recently flee info", unless a class that builds on it gives another one.
    RecentlyFleeInfo(PlayerbotAI* botAI, std::string const name = "recently flee info")
        : ManualSetValue<std::list<FleeInfo>&>(botAI, data, name)
    {
    }

private:
    std::list<FleeInfo> data = {};
};

/// When the bot said last that it has no reagent for a buff.
class MissingBuffReagentNoticeValue : public ManualSetValue<std::unordered_map<std::string, uint32>&>
{
public:
    /// Its name is "missing buff reagent notice", unless a class that builds on it gives another one.
    MissingBuffReagentNoticeValue(PlayerbotAI* botAI, std::string const name = "missing buff reagent notice")
        : ManualSetValue<std::unordered_map<std::string, uint32>&>(botAI, noticeTimes, name)
    {
    }

private:
    std::unordered_map<std::string, uint32> noticeTimes;
};

#endif
