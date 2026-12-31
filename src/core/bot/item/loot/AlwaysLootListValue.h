/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ALWAYSLOOTLISTVALUE_H
#define PLAYERBOTS_ALWAYSLOOTLISTVALUE_H

#include "Value.h"

class PlayerbotAI;

/// The items that the bot always takes, by order of a player.
class AlwaysLootListValue : public ManualSetValue<std::set<uint32>&>
{
public:
    /// Its name is "always loot list", unless a class that builds on it gives another one.
    AlwaysLootListValue(PlayerbotAI* botAI, std::string const name = "always loot list")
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

/// "ll ![item]": the bot never takes these.
class SkipLootListValue : public AlwaysLootListValue
{
public:
    /// The value "skip loot list" of a bot.
    SkipLootListValue(PlayerbotAI* botAI) : AlwaysLootListValue(botAI, "skip loot list") {}
};

/// "ll ![object]": the bot never goes to these.
class SkipObjectListValue : public AlwaysLootListValue
{
public:
    /// The value "skip object list" of a bot.
    SkipObjectListValue(PlayerbotAI* botAI) : AlwaysLootListValue(botAI, "skip object list") {}
};

#endif
