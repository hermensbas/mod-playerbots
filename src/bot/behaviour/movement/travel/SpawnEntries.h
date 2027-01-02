/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SPAWN_ENTRIES_H
#define PLAYERBOTS_SPAWN_ENTRIES_H

#include "Define.h"
#include <vector>

struct CreatureData;

/// Every creature entry that a spawn point can hold: its own entry first, then the other entries of its
/// list (`spawn_entry`) and of its spawn group (`spawn_group_entry`), which the core rolls on respawn.
std::vector<uint32> GetPossibleSpawnEntries(CreatureData const& data);

#endif
