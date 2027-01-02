/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "WorldGround.h"

bool WorldGround::Contains(dtNavMesh const& navMesh, dtPolyRef poly) const
{
    unsigned int const tile = navMesh.decodePolyIdTile(poly);
    unsigned int const number = navMesh.decodePolyIdPoly(poly);
    return tile < _polys.size() && number < _polys[tile].size() && _polys[tile][number];
}

void WorldGround::Add(dtNavMesh const& navMesh, dtPolyRef poly)
{
    unsigned int const tile = navMesh.decodePolyIdTile(poly);
    if (_polys.empty())
    {
        _polys.resize(navMesh.getMaxTiles());
    }

    if (_polys[tile].empty())
    {
        _polys[tile].resize(navMesh.getTile(static_cast<int>(tile))->header->polyCount);
    }

    _polys[tile][navMesh.decodePolyIdPoly(poly)] = true;
}
