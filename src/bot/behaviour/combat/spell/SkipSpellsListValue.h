/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SKIPSPELLSLISTVALUE_H
#define PLAYERBOTS_SKIPSPELLSLISTVALUE_H

#include "Value.h"
#include <set>

class PlayerbotAI;

/// The spells that the bot may not use.
class SkipSpellsListValue : public ManualSetValue<std::set<uint32>&>
{
public:
    /// Its name is "skip spells list", unless a class that builds on it gives another one.
    SkipSpellsListValue(PlayerbotAI* botAI, std::string const name = "skip spells list")
        : ManualSetValue<std::set<uint32>&>(botAI, list, name)
    {
    }

    /// The numbers with commas between them.
    std::string const Save() override;
    /// Reads the numbers.
    bool Load(std::string const value) override;

private:
    std::set<uint32> list;
};

#endif
