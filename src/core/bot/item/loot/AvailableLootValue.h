/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_AVAILABLELOOTVALUE_H
#define PLAYERBOTS_AVAILABLELOOTVALUE_H

#include "LootObjectStack.h"
#include "Value.h"

class PlayerbotAI;

/// All that the bot could loot, sorted by distance.
class AvailableLootValue : public ManualSetValue<LootObjectStack*>
{
public:
    /// Its name is "available loot", unless a class that builds on it gives another one.
    AvailableLootValue(PlayerbotAI* botAI, std::string const name = "available loot");
    /// Frees the list.
    virtual ~AvailableLootValue();

    /// The base class would put back nullptr, and nobody expects that.
    void Reset() override;
};

/// What the bot loots now.
class LootTargetValue : public ManualSetValue<LootObject>
{
public:
    /// Its name is "loot target", unless a class that builds on it gives another one.
    LootTargetValue(PlayerbotAI* botAI, std::string const name = "loot target");
};

/// Whether the bot stands near enough to loot.
class CanLootValue : public BoolCalculatedValue
{
public:
    /// Its name is "can loot", unless a class that builds on it gives another one.
    CanLootValue(PlayerbotAI* botAI, std::string const name = "can loot") : BoolCalculatedValue(botAI, name, 100) {}

    /// Calculates it again when the bot wants to loot something else.
    bool Get() override;
    /// Yes when it is near enough and possible.
    bool Calculate() override;

private:
    ObjectGuid _lootGuid;
};

#endif
