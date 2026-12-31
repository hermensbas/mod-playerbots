/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LASTSPELLCASTVALUE_H
#define PLAYERBOTS_LASTSPELLCASTVALUE_H

#include "Value.h"

class PlayerbotAI;

/// The last spell of the bot: which one, on whom and when.
class LastSpellCast
{
public:
    /// No spell yet.
    LastSpellCast();

    /// Remembers a spell.
    void Set(uint32 id, ObjectGuid target, time_t time);
    /// Forgets the spell.
    void Reset();

    uint32 id;
    ObjectGuid target;
    time_t timer;
};

/// Remembers the last spell of the bot.
class LastSpellCastValue : public ManualSetValue<LastSpellCast&>
{
public:
    /// Its name is "last spell cast", unless a class that builds on it gives another one.
    LastSpellCastValue(PlayerbotAI* botAI, std::string const name = "last spell cast")
        : ManualSetValue<LastSpellCast&>(botAI, data, name)
    {
    }

private:
    LastSpellCast data;
};

#endif
