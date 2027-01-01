/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NavMarks.h"
#include "MMapMgr.h"
#include "Map.h"
#include "PathGenerator.h"

void NavMarks::Mark(Map* map, float x, float y, float z, NavArea area, float range)
{
    if (!map)
    {
        return;
    }

    MMapData& mmapData = map->GetMapCollisionData().GetMMapData();
    dtNavMesh* navMesh = const_cast<dtNavMesh*>(mmapData.GetNavMesh());
    dtNavMeshQuery const* navMeshQuery = mmapData.GetNavMeshQuery();
    if (!navMesh || !navMeshQuery)
    {
        return;
    }

    dtQueryFilter filter;
    filter.setIncludeFlags(NAV_GROUND | NAV_WATER);
    filter.setExcludeFlags(NAV_MAGMA | NAV_SLIME | BOT_NAV_GROUND_STEEP);

    float const point[VERTEX_SIZE] = {y, z, x};
    float const extents[VERTEX_SIZE] = {5.0f, 5.0f, 5.0f};
    float closestPoint[VERTEX_SIZE] = {0.0f, 0.0f, 0.0f};

    dtPolyRef startRef = INVALID_POLYREF;
    if (dtStatusFailed(navMeshQuery->findNearestPoly(point, extents, &filter, &startRef, closestPoint)) ||
        startRef == INVALID_POLYREF)
    {
        return;
    }

    static int const MAX_MARK_POLYS = 2560;
    dtPolyRef polys[MAX_MARK_POLYS];
    dtPolyRef parents[MAX_MARK_POLYS];
    int polyCount = 0;
    navMeshQuery->findPolysAroundCircle(startRef, closestPoint, range, &filter, polys, parents, nullptr, &polyCount,
                                        MAX_MARK_POLYS);

    // Only raise the area: never replace a higher mark, and never touch lava or slime.
    for (int i = 0; i < polyCount; ++i)
    {
        uint8 currentArea = 0;
        if (dtStatusSucceed(navMesh->getPolyArea(polys[i], &currentArea)) && currentArea != NAV_MAGMA &&
            currentArea != NAV_SLIME && currentArea < area)
        {
            navMesh->setPolyArea(polys[i], area);
        }
    }
}
