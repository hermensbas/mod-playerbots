/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LOOTVALUES_H
#define PLAYERBOTS_LOOTVALUES_H

#include "LootMgr.h"
#include "ObjectGuid.h"
#include <vector>

/// Cheat class copies to hack into the loot system (LootTemplate::LootGroup and LootTemplate of the core)
class LootGroupAccess
{
public:
    LootStoreItemList ExplicitlyChanced;  // Entries with chances defined in DB
    LootStoreItemList EqualChanced;       // Zero chances - every entry takes the same chance
};

/// Opens the loot lists of the core, which are private there. Same order of members as in the core.
class LootTemplateAccess
{
public:
    LootStoreItemList Entries;             // not grouped only
    std::vector<LootGroupAccess*> Groups;  // the items of a group, from which one drops. An unused number is nullptr
};

/// The table with what this one can drop, or nullptr.
LootTemplateAccess const* GetLootTemplate(ObjectGuid guid, LootType type = LOOT_CORPSE);

/// Calls `add` for each item of a loot list, with its chance.
template <typename Add>
void ForEachLoot(ObjectGuid guid, LootType type, Add const& add)
{
    LootTemplateAccess const* loot = GetLootTemplate(guid, type);
    if (!loot)
    {
        return;
    }

    // The id of a reference row is a loot reference and not an item.
    auto const addItem = [&add](LootStoreItem const* item, float chance)
    {
        if (!item->reference)
        {
            add(item->itemid, chance);
        }
    };

    for (LootStoreItem const* item : loot->Entries)
    {
        addItem(item, item->chance);
    }

    for (LootGroupAccess const* group : loot->Groups)
    {
        if (!group)
        {
            continue;
        }

        for (LootStoreItem const* item : group->ExplicitlyChanced)
        {
            addItem(item, item->chance);
        }

        for (LootStoreItem const* item : group->EqualChanced)
        {
            addItem(item, 100.0f / float(group->EqualChanced.size()));
        }
    }
}

#endif
