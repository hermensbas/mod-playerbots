/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NAVMARKS_H
#define PLAYERBOTS_NAVMARKS_H

#include "MapDefines.h"
#include <array>

class Map;

// Ground of 50 to 60 degrees. The map generator gives a steep poly this flag next to NAV_GROUND. Map data
// without the flag works too: a bot then also walks on steep ground.
constexpr uint16 BOT_NAV_GROUND_STEEP = NAV_GROUND_STEEP;

/// Areas of the walking map that only the searches of the module know. The core ignores them: for its filter all areas
/// cost the same, so a creature walks as before.
enum NavArea : uint8
{
    NAV_AREA_MOB_PROXIMITY = 12,
    NAV_AREA_MOB_AGGRO = 13,
    // Only while the links between the travel nodes are made (TravelNodeTerrain).
    NAV_AREA_ROAD = 21,
    NAV_AREA_ROAD_MOB_AGGRO = 22,
    NAV_AREA_STEEP = 23
};

/// A place in the order of Detour: Y, Z, X.
using NavPoint = std::array<float, 3>;

/// The marks that a bot leaves on the walking map.
namespace NavMarks
{
/// Mark the walkable navmesh polys within `range` of (x, y, z) on `map` with `area`. A mark only replaces a lower area
/// value, so marks never get weaker.
/// The marks stay on the map's navmesh for the whole uptime: tiles do not unload at runtime.
void Mark(Map* map, float x, float y, float z, NavArea area, float range);
}  // namespace NavMarks

#endif
