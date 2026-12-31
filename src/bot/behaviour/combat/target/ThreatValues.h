/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_THREATVALUES_H
#define PLAYERBOTS_THREATVALUES_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;
class Unit;

/// How much threat the bot has against the tank, in percent.
class ThreatValue : public Uint8CalculatedValue, public Qualified
{
public:
    /// Its name is "threat", unless a class that builds on it gives another one.
    ThreatValue(PlayerbotAI* botAI, std::string const name = "threat") : Uint8CalculatedValue(botAI, name) {}

    /// For the enemies in a fight, the highest number.
    uint8 Calculate() override;

protected:
    /// For this enemy.
    uint8 Calculate(Unit* target);
};

/// Whether threat does not matter now. True only for the next question.
class NeglectThreatResetValue : public ManualSetValue<bool>
{
public:
    /// `defaultValue`: the answer after each question.
    NeglectThreatResetValue(PlayerbotAI* botAI, bool defaultValue = false, std::string name = "neglect threat")
        : ManualSetValue<bool>(botAI, defaultValue, name)
    {
    }
    /// The answer. The next one is no again.
    virtual bool Get()
    {
        bool ret = value;
        Reset();
        return ret;
    }
};

#endif
