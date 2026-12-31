/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_POSITIONVALUE_H
#define PLAYERBOTS_POSITIONVALUE_H

#include "NamedObjectContext.h"
#include "TravelMgr.h"
#include "Value.h"

class PlayerbotAI;

/// A place with a name, on one map.
class PositionInfo
{
public:
    /// No place yet.
    PositionInfo() : x(0), y(0), z(0), mapId(0), valueSet(false) {}
    /// `valueSet`: does this place count?
    PositionInfo(float x, float y, float z, uint32 mapId, bool valueSet = true)
        : x(x), y(y), z(z), mapId(mapId), valueSet(valueSet)
    {
    }

    /// Sets the place.
    void Set(float newX, float newY, float newZ, uint32 newMapId)
    {
        x = newX;
        y = newY;
        z = newZ;
        mapId = newMapId;
        valueSet = true;
    }

    /// The place does not count any more.
    void Reset() { valueSet = false; }

    /// Does this place count?
    [[nodiscard]] bool isSet() const { return valueSet; }

    float x;
    float y;
    float z;
    uint32 mapId;
    bool valueSet;
};

typedef std::map<std::string, PositionInfo> PositionMap;

/// All places with a name that the bot remembers.
class PositionValue : public ManualSetValue<PositionMap&>
{
public:
    /// Its name is "position", unless a class that builds on it gives another one.
    PositionValue(PlayerbotAI* botAI, std::string const name = "position");

    /// All places as one text.
    std::string const Save() override;
    /// Reads the places.
    bool Load(std::string const value) override;

private:
    PositionMap positions;
};

/// Where the bot is, and how long it has been there.
class CurrentPositionValue : public LogCalculatedValue<WorldPosition>
{
public:
    /// `checkInterval`: how long an answer is good, in seconds.
    CurrentPositionValue(PlayerbotAI* botAI, std::string const name = "current position", uint32 checkInterval = 1)
        : LogCalculatedValue<WorldPosition>(botAI, name, checkInterval)
    {
        minChangeInterval = 60;
        logLength = 30;
    };

    /// Has the bot hardly moved?
    bool EqualToLast(WorldPosition value) override
    {
        return value.fDist(lastValue) < sPlayerbotAIConfig.TooCloseDistance;
    }

    /// Where it is now.
    WorldPosition Calculate() override;
};

/// One place with a name.
class SinglePositionValue : public CalculatedValue<PositionInfo>, public Qualified
{
public:
    /// Its name is "pos", unless a class that builds on it gives another one.
    SinglePositionValue(PlayerbotAI* botAI, std::string name = "pos") : CalculatedValue(botAI, name), Qualified() {};
    /// The place, or one that is not set.
    virtual PositionInfo Calculate() override;
    /// Remembers the place under this name.
    virtual void Set(PositionInfo value) override;
    /// Forgets the place with this name.
    virtual void Reset() override;
};

#endif
