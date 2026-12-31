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
    UntypedValue(PlayerbotAI* botAI, std::string const name) : AiNamedObject(botAI, name) {}
    virtual ~UntypedValue() {}
    virtual void Update() {}
    virtual void Reset() {}
    virtual std::string const Format() { return "?"; }
    virtual std::string const Save() { return "?"; }
    virtual bool Load([[maybe_unused]] std::string const value) { return false; }

    // Seconds since the last change, for a value that remembers it.
    virtual uint32 LastChangeDelay() { return 0; }

    // The next Get calculates the value again, so nothing is lost without it (AiObjectContext::ClearExpiredValues).
    virtual bool IsExpired() { return false; }
};

/// The answer to one question.
template <class T>
class Value
{
public:
    virtual ~Value() {}
    virtual T Get() = 0;
    virtual T LazyGet() = 0;
    virtual T& RefGet() = 0;
    virtual void Reset() {}
    virtual void Set(T value) = 0;
    operator T() { return Get(); }
};

/// A value that is calculated again after a time.
template <class T>
class CalculatedValue : public UntypedValue, public Value<T>
{
public:
    CalculatedValue(PlayerbotAI* botAI, std::string const name = "value", uint32 checkInterval = 1)
        : UntypedValue(botAI, name),
          checkInterval(checkInterval == 1 ? 1
                                           : (checkInterval < 100 ? checkInterval * IN_MILLISECONDS : checkInterval)),
          lastCheckTime(0)
    {
    }

    virtual ~CalculatedValue() {}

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

    T LazyGet() override
    {
        if (!lastCheckTime)
        {
            return Get();
        }

        return value;
    }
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
    void Set(T val) override { value = val; }
    void Update() override {}
    void Reset() override { lastCheckTime = 0; }
    bool IsExpired() override
    {
        return checkInterval < 2 || !lastCheckTime || getMSTime() - lastCheckTime >= checkInterval;
    }

protected:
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
    SingleCalculatedValue(PlayerbotAI* botAI, std::string const name = "value") : CalculatedValue<T>(botAI, name)
    {
        this->Reset();
    }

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
    MemoryCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int32 checkInterval = 1)
        : CalculatedValue<T>(botAI, name, checkInterval)
    {
        lastChangeTime = time(0);
    }

    virtual bool EqualToLast(T value) = 0;
    virtual bool CanCheckChange() { return time(0) - lastChangeTime < minChangeInterval || EqualToLast(this->value); }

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

    void Set(T value) override
    {
        CalculatedValue<T>::Set(value);
        UpdateChange();
    }

    T Get() override
    {
        this->value = CalculatedValue<T>::Get();
        UpdateChange();
        return this->value;
    }

    T LazyGet() override { return this->value; }

    time_t LastChangeOn()
    {
        Get();
        UpdateChange();
        return lastChangeTime;
    }

    uint32 LastChangeDelay() override { return time(0) - LastChangeOn(); }

    void Reset() override
    {
        CalculatedValue<T>::Reset();
        lastChangeTime = time(0);
    }

    // It remembers what it was before.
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
    LogCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int32 checkInterval = 1)
        : MemoryCalculatedValue<T>(botAI, name, checkInterval)
    {
    }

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

    std::list<std::pair<T, time_t>> ValueLog() { return valueLog; }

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
    Uint8CalculatedValue(PlayerbotAI* botAI, std::string const name = "value", uint32 checkInterval = 1)
        : CalculatedValue<uint8>(botAI, name, checkInterval)
    {
    }

    std::string const Format() override;
};

/// A calculated number.
class Uint32CalculatedValue : public CalculatedValue<uint32>
{
public:
    Uint32CalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int checkInterval = 1)
        : CalculatedValue<uint32>(botAI, name, checkInterval)
    {
    }

    std::string const Format() override;
};

/// A calculated number with decimals.
class FloatCalculatedValue : public CalculatedValue<float>
{
public:
    FloatCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int checkInterval = 1)
        : CalculatedValue<float>(botAI, name, checkInterval)
    {
    }

    std::string const Format() override;
};

/// A calculated yes or no.
class BoolCalculatedValue : public CalculatedValue<bool>
{
public:
    BoolCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int checkInterval = 1)
        : CalculatedValue<bool>(botAI, name, checkInterval)
    {
    }

    std::string const Format() override { return Calculate() ? "true" : "false"; }
};

/// A calculated player or creature. It keeps the GUID, because the unit can be gone.
class UnitCalculatedValue : public CalculatedValue<Unit*>
{
public:
    UnitCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int32 checkInterval = 1);

    std::string const Format() override;
    Unit* Get() override;
    void Set(Unit* unit) override;

private:
    // Of the last search. The unit can be gone when the value is asked for again.
    ObjectGuid unitGuid;
};

/// A calculated list of creatures from the database.
class CDPairListCalculatedValue : public CalculatedValue<std::vector<CreatureData const*>>
{
public:
    CDPairListCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int32 checkInterval = 1);

    std::string const Format() override;
};

/// A calculated GUID.
class ObjectGuidCalculatedValue : public CalculatedValue<ObjectGuid>
{
public:
    ObjectGuidCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int32 checkInterval = 1);

    std::string const Format() override;
};

/// A calculated list of GUIDs.
class ObjectGuidListCalculatedValue : public CalculatedValue<GuidVector>
{
public:
    ObjectGuidListCalculatedValue(PlayerbotAI* botAI, std::string const name = "value", int32 checkInterval = 1);

    std::string const Format() override;
};

/// A value that somebody sets. Nothing calculates it.
template <class T>
class ManualSetValue : public UntypedValue, public Value<T>
{
public:
    ManualSetValue(PlayerbotAI* botAI, T defaultValue, std::string const name = "value")
        : UntypedValue(botAI, name), value(defaultValue), defaultValue(defaultValue)
    {
    }

    virtual ~ManualSetValue() {}

    T Get() override { return value; }
    T LazyGet() override { return value; }
    T& RefGet() override { return value; }
    void Set(T val) override { value = val; }
    void Update() override {}
    void Reset() override { value = defaultValue; }

protected:
    T value;
    T defaultValue;
};

/// A player or creature that somebody sets.
class UnitManualSetValue : public ManualSetValue<Unit*>
{
public:
    UnitManualSetValue(PlayerbotAI* botAI, Unit* defaultValue, std::string const name = "value")
        : ManualSetValue<Unit*>(botAI, defaultValue, name)
    {
    }

    std::string const Format() override;
    // The child keeps the GUID. A pointer to a unit can be gone when somebody asks for it.
    Unit* Get() override = 0;
    void Set(Unit* unit) override = 0;
    void Reset() override { Set(nullptr); }
};

/// How far apart the bots stand on the order "disperse".
class DisperseDistanceValue : public ManualSetValue<float>
{
public:
    DisperseDistanceValue(PlayerbotAI* botAI, float defaultValue = -1.0f, std::string const name = "disperse distance")
        : ManualSetValue<float>(botAI, defaultValue, name)
    {
    }

    std::string const Save() override;
    bool Load(std::string const text) override;
};

/// Where the bot ran away from in the last seconds.
class RecentlyFleeInfo : public ManualSetValue<std::list<FleeInfo>&>
{
public:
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
    MissingBuffReagentNoticeValue(PlayerbotAI* botAI, std::string const name = "missing buff reagent notice")
        : ManualSetValue<std::unordered_map<std::string, uint32>&>(botAI, noticeTimes, name)
    {
    }

private:
    std::unordered_map<std::string, uint32> noticeTimes;
};

#endif
