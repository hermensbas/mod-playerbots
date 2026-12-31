/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LOOTSTRATEGYVALUE_H
#define PLAYERBOTS_LOOTSTRATEGYVALUE_H

#include "Value.h"

class LootStrategy;
class PlayerbotAI;

/// The rule which items the bot takes.
class LootStrategyValue : public ManualSetValue<LootStrategy*>
{
public:
    /// Its name is "loot strategy", unless a class that builds on it gives another one.
    LootStrategyValue(PlayerbotAI* botAI, std::string const name = "loot strategy")
        : ManualSetValue<LootStrategy*>(botAI, normal, name)
    {
    }
    /// The rules belong to all bots, so there is nothing to free.
    virtual ~LootStrategyValue();

    /// The name of the rule.
    std::string const Save() override;
    /// Reads the name of the rule.
    bool Load(std::string const value) override;

    static LootStrategy* normal;
    static LootStrategy* gray;
    static LootStrategy* all;
    static LootStrategy* disenchant;
    /// The only one, for the whole server.
    static LootStrategy* instance(std::string const name);
    /// The strategy with one kind more ("+trash") or less ("-vendor"), or nullptr for an unknown word.
    static LootStrategy* Change(LootStrategy* current, std::string const& text);
};

#endif
