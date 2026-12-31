/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SpawnEntries.h"
#include "CreatureData.h"
#include "ObjectMgr.h"
#include <algorithm>

std::vector<uint32> GetPossibleSpawnEntries(CreatureData const& data)
{
    std::vector<uint32> entries{data.id};
    auto const add = [&entries](uint32 entry)
    {
        if (std::find(entries.begin(), entries.end(), entry) == entries.end())
        {
            entries.push_back(entry);
        }
    };

    if (SpawnEntryList const* list = sObjectMgr->GetSpawnEntries(SPAWN_TYPE_CREATURE, data.spawnId))
    {
        for (SpawnEntryChoice const& choice : *list)
        {
            add(choice.entry);
        }
    }

    if (SpawnGroupRollData const* roll = sObjectMgr->GetSpawnGroupRollData(data.spawnGroupId, SPAWN_TYPE_CREATURE))
    {
        for (SpawnGroupEntryLimit const& limit : roll->entries)
        {
            add(limit.entry);
        }
    }

    return entries;
}
