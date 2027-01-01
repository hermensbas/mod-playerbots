/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TRAVELNODETERRAIN_H
#define PLAYERBOTS_TRAVELNODETERRAIN_H

#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include "NavMarks.h"
#include <utility>
#include <vector>

class RoadMap;

/// The walking map of a continent while the links between its travel nodes are made. It marks the roads, the ground
/// that is too steep and the enemies, and it takes the marks away at its end: no bot and no creature ever sees them.
class TravelNodeTerrain
{
public:
    /// Writes the marks. `enemies`: where the creatures can be that attack everybody.
    TravelNodeTerrain(dtNavMesh& navMesh, RoadMap const& roads, std::vector<NavPoint> const& enemies);
    /// Takes them away.
    ~TravelNodeTerrain();
    /// It cannot be copied.
    TravelNodeTerrain(TravelNodeTerrain const&) = delete;
    /// It cannot be assigned.
    TravelNodeTerrain& operator=(TravelNodeTerrain const&) = delete;

    /// Where a way may go, and what a yard of it costs there.
    [[nodiscard]] static dtQueryFilter MakeFilter();
    /// The walking map.
    [[nodiscard]] dtNavMesh const& GetNavMesh() const { return _navMesh; }
    /// What kind of ground this is, with the marks.
    [[nodiscard]] uint8 GetArea(dtPolyRef poly) const;

private:
    /// Changes the area of a poly, and remembers the old one.
    void SetArea(dtPolyRef poly, uint8 area);
    /// Calls `visit` for each poly of the ground.
    template <typename Visit>
    void VisitGround(Visit const& visit);
    /// A player slides down from there. The map data of some servers does not say where that is.
    void MarkSteepGround();
    /// Each poly that the middle of a road crosses, also when the road fills only a corner of it.
    void MarkRoads(RoadMap const& roads);
    /// Where a creature would notice somebody who walks by.
    void MarkEnemies(std::vector<NavPoint> const& enemies);

    dtNavMesh& _navMesh;
    std::vector<std::pair<dtPolyRef, uint8>> _oldAreas;
};

#endif
