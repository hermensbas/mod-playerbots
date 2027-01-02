/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WORLDGROUND_H
#define PLAYERBOTS_WORLDGROUND_H

#include "DetourNavMesh.h"
#include <vector>

/// Remembers which ground of a map hangs together with the rest of the world, and is no pocket (BotPathGenerator::
/// FindPocket). To find that out, a search has to walk over 16,384 polys each time. The answer never changes: the map
/// only gets more tiles. One bit for each poly, so it never stops to make room.
class WorldGround
{
public:
    /// Does this poly hang together with the rest of the world? False also means: nobody asked yet.
    [[nodiscard]] bool Contains(dtNavMesh const& navMesh, dtPolyRef poly) const;
    /// Remembers it.
    void Add(dtNavMesh const& navMesh, dtPolyRef poly);

private:
    std::vector<std::vector<bool>> _polys;  // of each tile
};

#endif
