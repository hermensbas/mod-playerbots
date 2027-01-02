/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

// navq: questions to the movement maps (mmaps) of AzerothCore, outside of the server. It only reads. See README.md.
#include "DetourCommon.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <queue>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct MmapTileHeader
{
    uint32_t mmapMagic;
    uint32_t dtVersion;
    uint32_t mmapVersion;
    uint32_t size;
    char usesLiquids;
    char padding[3];
    char recastConfig[36];
};
static_assert(sizeof(MmapTileHeader) == 56, "header");

// MMAP_VERSION of the core (src/common/Collision/Maps/MapDefines.h). Old tiles, or old and new ones in one folder, would
// give wrong answers without a word.
static const uint32_t MMAP_VERSION = 22;

static const float GRID = 533.3333f;
static const unsigned short NAV_GROUND = 0x01, NAV_MAGMA = 0x02, NAV_SLIME = 0x04, NAV_WATER = 0x08, NAV_STEEP = 0x10;

static unsigned short g_exc = NAV_MAGMA | NAV_SLIME | NAV_STEEP;
static std::string g_dir;
static uint32_t g_map = 0;
static dtNavMesh* g_mesh = nullptr;
static std::set<std::pair<int, int>> g_loaded, g_missing;

static bool initMesh()
{
    char name[512];
    snprintf(name, sizeof(name), "%s/%03u.mmap", g_dir.c_str(), g_map);
    FILE* f = fopen(name, "rb");
    if (!f)
    {
        fprintf(stderr, "cannot open %s\n", name);
        return false;
    }
    dtNavMeshParams params;
    if (fread(&params, sizeof(params), 1, f) != 1)
    {
        fclose(f);
        return false;
    }
    fclose(f);
    g_mesh = dtAllocNavMesh();
    return dtStatusSucceed(g_mesh->init(&params));
}

static int gridOf(float v) { return 63 - int(v / GRID + 32.0f); }

static bool loadTile(int gx, int gy)
{
    if (gx < 0 || gy < 0 || gx > 63 || gy > 63)
        return false;
    auto key = std::make_pair(gx, gy);
    if (g_loaded.count(key))
        return true;
    if (g_missing.count(key))
        return false;
    char name[512];
    snprintf(name, sizeof(name), "%s/%03u%02d%02d.mmtile", g_dir.c_str(), g_map, gx, gy);
    FILE* f = fopen(name, "rb");
    if (!f)
    {
        g_missing.insert(key);
        return false;
    }
    MmapTileHeader h;
    if (fread(&h, sizeof(h), 1, f) != 1)
    {
        fclose(f);
        g_missing.insert(key);
        return false;
    }
    if (h.mmapVersion != MMAP_VERSION)
    {
        fprintf(stderr, "%s has version %u, not %u: make the mmaps again\n", name, h.mmapVersion, MMAP_VERSION);
        exit(1);
    }
    unsigned char* data = (unsigned char*)dtAlloc(h.size, DT_ALLOC_PERM);
    if (fread(data, h.size, 1, f) != 1)
    {
        fclose(f);
        dtFree(data);
        g_missing.insert(key);
        return false;
    }
    fclose(f);
    dtTileRef ref = 0;
    if (dtStatusFailed(g_mesh->addTile(data, h.size, DT_TILE_FREE_DATA, 0, &ref)))
    {
        dtFree(data);
        g_missing.insert(key);
        return false;
    }
    g_loaded.insert(key);
    return true;
}

static void loadAround(float x, float y, int r = 1)
{
    int gx = gridOf(x), gy = gridOf(y);
    for (int dx = -r; dx <= r; ++dx)
        for (int dy = -r; dy <= r; ++dy)
            loadTile(gx + dx, gy + dy);
}

static void botFilter(dtQueryFilter& f)
{
    f.setIncludeFlags(NAV_GROUND | NAV_WATER);
    f.setExcludeFlags(g_exc);
    f.setAreaCost(NAV_WATER, 20.0f);
}

static bool pass(const dtPoly* p, unsigned short inc, unsigned short exc)
{
    return (p->flags & inc) != 0 && (p->flags & exc) == 0;
}

// world (x,y,z) -> detour (y,z,x)
static void toDt(float x, float y, float z, float* p)
{
    p[0] = y;
    p[1] = z;
    p[2] = x;
}

static dtPolyRef nearestHeadless(dtNavMeshQuery* q, const dtQueryFilter* f, const float* p, float* closest, float* dist,
                                 float* usedExt)
{
    float ext[3] = {5, 5, 5};
    dtPolyRef ref = 0;
    if (dtStatusSucceed(q->findNearestPoly(p, ext, f, &ref, closest)) && ref)
    {
        *dist = dtVdist(closest, p);
        *usedExt = 5;
        return ref;
    }
    ext[0] = ext[1] = ext[2] = 10;
    if (dtStatusSucceed(q->findNearestPoly(p, ext, f, &ref, closest)) && ref)
    {
        *dist = dtVdist(closest, p);
        *usedExt = 10;
        return ref;
    }
    *dist = -1;
    *usedExt = 0;
    return 0;
}

// Connected component (walkable with the given flags) by flood fill.
static std::unordered_map<dtPolyRef, int> g_comp;
static std::vector<int> g_compSize;

static int componentOf(dtPolyRef start, unsigned short inc, unsigned short exc)
{
    auto it = g_comp.find(start);
    if (it != g_comp.end())
        return it->second;
    int id = (int)g_compSize.size();
    int count = 0;
    std::queue<dtPolyRef> open;
    open.push(start);
    g_comp[start] = id;
    while (!open.empty())
    {
        dtPolyRef ref = open.front();
        open.pop();
        ++count;
        const dtMeshTile* tile = nullptr;
        const dtPoly* poly = nullptr;
        g_mesh->getTileAndPolyByRefUnsafe(ref, &tile, &poly);
        for (unsigned int i = poly->firstLink; i != DT_NULL_LINK; i = tile->links[i].next)
        {
            dtPolyRef nb = tile->links[i].ref;
            if (!nb || g_comp.count(nb))
                continue;
            const dtMeshTile* nt = nullptr;
            const dtPoly* np = nullptr;
            g_mesh->getTileAndPolyByRefUnsafe(nb, &nt, &np);
            if (!pass(np, inc, exc))
                continue;
            g_comp[nb] = id;
            open.push(nb);
        }
    }
    g_compSize.push_back(count);
    return id;
}

static void polyInfo(dtPolyRef ref, float* zmin, float* zmax, float* cx, float* cy, int* area, int* flags)
{
    const dtMeshTile* tile = nullptr;
    const dtPoly* poly = nullptr;
    g_mesh->getTileAndPolyByRefUnsafe(ref, &tile, &poly);
    *zmin = 1e9f;
    *zmax = -1e9f;
    float sx = 0, sy = 0;
    for (int i = 0; i < poly->vertCount; ++i)
    {
        const float* v = &tile->verts[poly->verts[i] * 3];
        *zmin = std::min(*zmin, v[1]);
        *zmax = std::max(*zmax, v[1]);
        sx += v[2];
        sy += v[0];
    }
    *cx = sx / poly->vertCount;
    *cy = sy / poly->vertCount;
    *area = poly->getArea();
    *flags = poly->flags;
}

static bool pointInPolyXZ(const dtMeshTile* tile, const dtPoly* poly, const float* p)
{
    float verts[DT_VERTS_PER_POLYGON * 3];
    for (int i = 0; i < poly->vertCount; ++i)
        dtVcopy(&verts[i * 3], &tile->verts[poly->verts[i] * 3]);
    return dtPointInPolygon(p, verts, poly->vertCount);
}

// All polys whose XZ projection holds the point: the levels above each other at (x,y).
struct Level
{
    dtPolyRef ref;
    float z;
    int area;
    int flags;
};

static std::vector<Level> column(dtNavMeshQuery* q, float x, float y)
{
    std::vector<Level> out;
    float p[3];
    toDt(x, y, 0, p);
    int tx, ty;
    g_mesh->calcTileLoc(p, &tx, &ty);
    const dtMeshTile* tiles[8];
    int n = g_mesh->getTilesAt(tx, ty, tiles, 8);
    for (int t = 0; t < n; ++t)
    {
        const dtMeshTile* tile = tiles[t];
        if (!tile->header)
            continue;
        dtPolyRef base = g_mesh->getPolyRefBase(tile);
        for (int i = 0; i < tile->header->polyCount; ++i)
        {
            const dtPoly* poly = &tile->polys[i];
            if (poly->getType() != DT_POLYTYPE_GROUND)
                continue;
            if (!pointInPolyXZ(tile, poly, p))
                continue;
            dtPolyRef ref = base | (dtPolyRef)i;
            float h = 0;
            float pp[3] = {p[0], 0, p[2]};
            if (dtStatusFailed(q->getPolyHeight(ref, pp, &h)))
                continue;
            out.push_back({ref, h, poly->getArea(), poly->flags});
        }
    }
    std::sort(out.begin(), out.end(), [](const Level& a, const Level& b) { return a.z > b.z; });
    return out;
}

static const char* flagStr(int flags)
{
    static char buf[64];
    buf[0] = 0;
    if (flags & NAV_GROUND)
        strcat(buf, "G");
    if (flags & NAV_STEEP)
        strcat(buf, "S");
    if (flags & NAV_WATER)
        strcat(buf, "W");
    if (flags & NAV_MAGMA)
        strcat(buf, "M");
    if (flags & NAV_SLIME)
        strcat(buf, "L");
    return buf;
}

static void cmdCol(dtNavMeshQuery* q, float x, float y)
{
    loadAround(x, y, 0);
    auto levels = column(q, x, y);
    printf("column (%.2f, %.2f): %zu levels\n", x, y, levels.size());
    for (auto& l : levels)
    {
        int comp = pass(nullptr, 0, 0) ? 0 : 0;
        (void)comp;
        const dtMeshTile* tile = nullptr;
        const dtPoly* poly = nullptr;
        g_mesh->getTileAndPolyByRefUnsafe(l.ref, &tile, &poly);
        int c = pass(poly, NAV_GROUND | NAV_WATER, g_exc)
                    ? componentOf(l.ref, NAV_GROUND | NAV_WATER, g_exc)
                    : -1;
        printf("  z=%9.3f area=%2d flags=%-3s comp=%d size=%d\n", l.z, l.area, flagStr(l.flags), c,
               c >= 0 ? g_compSize[c] : 0);
    }
}

static void cmdNear(dtNavMeshQuery* q, float x, float y, float z)
{
    loadAround(x, y, 1);
    dtQueryFilter f;
    botFilter(f);
    float p[3], closest[3], dist, ext;
    toDt(x, y, z, p);
    dtPolyRef ref = nearestHeadless(q, &f, p, closest, &dist, &ext);
    if (!ref)
    {
        printf("near (%.2f %.2f %.2f): NO POLY within 10y (bot filter)\n", x, y, z);
        return;
    }
    float zmin, zmax, cx, cy;
    int area, flags;
    polyInfo(ref, &zmin, &zmax, &cx, &cy, &area, &flags);
    int c = componentOf(ref, NAV_GROUND | NAV_WATER, g_exc);
    printf("near (%.2f %.2f %.2f): ext=%g dist=%.2f closest=(%.2f %.2f %.2f) dz=%.2f d2d=%.2f area=%d flags=%s comp=%d "
           "size=%d\n",
           x, y, z, ext, dist, closest[2], closest[0], closest[1], closest[1] - z,
           std::sqrt((closest[2] - x) * (closest[2] - x) + (closest[0] - y) * (closest[0] - y)), area, flagStr(flags), c,
           g_compSize[c]);
}

static void cmdPath(dtNavMesh* mesh, float sx, float sy, float sz, float ex, float ey, float ez, int maxPolys, int nodes,
                    bool verbose)
{
    loadAround(sx, sy, 1);
    loadAround(ex, ey, 1);
    // tiles between
    int gx0 = gridOf(sx), gy0 = gridOf(sy), gx1 = gridOf(ex), gy1 = gridOf(ey);
    for (int gx = std::min(gx0, gx1) - 1; gx <= std::max(gx0, gx1) + 1; ++gx)
        for (int gy = std::min(gy0, gy1) - 1; gy <= std::max(gy0, gy1) + 1; ++gy)
            loadTile(gx, gy);

    dtNavMeshQuery* q = dtAllocNavMeshQuery();
    q->init(mesh, nodes);
    dtQueryFilter f;
    botFilter(f);

    float sp[3], ep[3], sc[3], ec[3], sd, ed, se, ee;
    toDt(sx, sy, sz, sp);
    toDt(ex, ey, ez, ep);
    dtPolyRef sref = nearestHeadless(q, &f, sp, sc, &sd, &se);
    dtPolyRef eref = nearestHeadless(q, &f, ep, ec, &ed, &ee);
    printf("path (%.2f %.2f %.2f) -> (%.2f %.2f %.2f) maxPolys=%d nodes=%d\n", sx, sy, sz, ex, ey, ez, maxPolys, nodes);
    if (!sref || !eref)
    {
        printf("  NOPATH: start poly %s, end poly %s\n", sref ? "ok" : "MISSING", eref ? "ok" : "MISSING");
        dtFreeNavMeshQuery(q);
        return;
    }
    int cs = componentOf(sref, NAV_GROUND | NAV_WATER, g_exc);
    int ce = componentOf(eref, NAV_GROUND | NAV_WATER, g_exc);
    printf("  start poly: dist=%.2f closest=(%.2f %.2f %.2f) comp=%d size=%d\n", sd, sc[2], sc[0], sc[1], cs, g_compSize[cs]);
    printf("  end   poly: dist=%.2f closest=(%.2f %.2f %.2f) comp=%d size=%d  %s\n", ed, ec[2], ec[0], ec[1], ce,
           g_compSize[ce], cs == ce ? "SAME component" : "DIFFERENT component (not connected)");
    if (sd > 7 || ed > 7)
        printf("  far from poly: start=%d end=%d -> INCOMPLETE, end clamped to poly\n", sd > 7, ed > 7);

    std::vector<dtPolyRef> polys(maxPolys);
    int npolys = 0;
    dtStatus st = q->findPath(sref, eref, sp, ep, &f, polys.data(), &npolys, maxPolys);
    bool reached = npolys > 0 && polys[npolys - 1] == eref;
    printf("  findPath: polys=%d %s%s%s endReached=%d\n", npolys, dtStatusFailed(st) ? "FAILED " : "",
           (st & DT_PARTIAL_RESULT) ? "PARTIAL " : "", (st & DT_OUT_OF_NODES) ? "OUT_OF_NODES " : "",
           (st & DT_BUFFER_TOO_SMALL) ? 2 : reached);
    if (npolys <= 0)
    {
        dtFreeNavMeshQuery(q);
        return;
    }

    std::vector<float> straight(3 * 2048);
    std::vector<unsigned char> sflags(2048);
    int nstraight = 0;
    float endClamped[3];
    q->closestPointOnPoly(polys[npolys - 1], ep, endClamped, nullptr);
    q->findStraightPath(sp, reached ? ep : endClamped, polys.data(), npolys, straight.data(), sflags.data(), nullptr,
                        &nstraight, 2048);
    float len = 0;
    for (int i = 1; i < nstraight; ++i)
        len += dtVdist(&straight[i * 3], &straight[(i - 1) * 3]);
    const float* last = &straight[(nstraight - 1) * 3];
    printf("  straight path: %d corners, length %.1f, ends at (%.2f %.2f %.2f), gap to target %.2f (2d %.2f, dz %.2f)\n",
           nstraight, len, last[2], last[0], last[1], dtVdist(last, ep),
           std::sqrt((last[2] - ex) * (last[2] - ex) + (last[0] - ey) * (last[0] - ey)), ez - last[1]);
    if (verbose)
        for (int i = 0; i < nstraight; ++i)
            printf("    %3d (%.2f %.2f %.2f)\n", i, straight[i * 3 + 2], straight[i * 3], straight[i * 3 + 1]);
    dtFreeNavMeshQuery(q);
}


// The probe chain of the bots: up to 40 path steps, each from the end of the last (74 polys, 1024 nodes).
static void cmdChain(dtNavMesh* mesh, float sx, float sy, float sz, float ex, float ey, float ez)
{
    int gx0 = gridOf(sx), gy0 = gridOf(sy), gx1 = gridOf(ex), gy1 = gridOf(ey);
    for (int gx = std::min(gx0, gx1) - 1; gx <= std::max(gx0, gx1) + 1; ++gx)
        for (int gy = std::min(gy0, gy1) - 1; gy <= std::max(gy0, gy1) + 1; ++gy)
            loadTile(gx, gy);
    dtNavMeshQuery* q = dtAllocNavMeshQuery();
    q->init(mesh, getenv("NAVQ_NODES") ? atoi(getenv("NAVQ_NODES")) : 1024);
    dtQueryFilter f;
    botFilter(f);
    f.setAreaCost(NAV_WATER, 10.0f);
    float cur[3], ep[3], ec[3], ed, ee;
    toDt(sx, sy, sz, cur);
    toDt(ex, ey, ez, ep);
    dtPolyRef eref = nearestHeadless(q, &f, ep, ec, &ed, &ee);
    printf("chain (%.1f %.1f %.1f) -> (%.1f %.1f %.1f), straight distance %.0f\n", sx, sy, sz, ex, ey, ez, dtVdist(cur, ep));
    if (!eref)
    {
        printf("  end has no poly\n");
        return;
    }
    float total = 0;
    for (int step = 1; step <= 40; ++step)
    {
        float sc[3], sd, se;
        dtPolyRef sref = nearestHeadless(q, &f, cur, sc, &sd, &se);
        if (!sref)
        {
            printf("  step %d: start has no poly\n", step);
            break;
        }
        dtPolyRef polys[74];
        int n = 0;
        dtStatus st = q->findPath(sref, eref, cur, ep, &f, polys, &n, 74);
        bool reached = n > 0 && polys[n - 1] == eref;
        float endc[3];
        q->closestPointOnPoly(polys[n - 1], ep, endc, nullptr);
        float straight[3 * 256];
        int ns = 0;
        q->findStraightPath(cur, reached ? ep : endc, polys, n, straight, nullptr, nullptr, &ns, 256);
        float len = 0;
        for (int i = 1; i < ns; ++i)
            len += dtVdist(&straight[i * 3], &straight[(i - 1) * 3]);
        for (int i = 0; i < ns; ++i) printf(" P %.1f %.1f %.1f\n", straight[i*3+2], straight[i*3], straight[i*3+1]);
        const float* last = &straight[(ns - 1) * 3];
        total += len;
        printf("  step %2d: polys=%2d %s%s len=%6.1f ends (%.1f %.1f %.1f) gap=%.1f%s\n", step, n, (st & DT_PARTIAL_RESULT) ? "PARTIAL " : "",
               (st & DT_OUT_OF_NODES) ? "OUT_OF_NODES" : "", len, last[2], last[0], last[1], dtVdist(last, ep),
               n == 1 && !reached ? "   <-- ONE POLY: AzerothCore appends the raw target here" : "");
        if (reached)
        {
            printf("  REACHED after %d steps, walked %.0f\n", step, total);
            break;
        }
        if (n == 1 || len < 0.1f)
        {
            printf("  DEAD END after %d steps, walked %.0f, still %.0f from the target\n", step, total, dtVdist(last, ep));
            break;
        }
        dtVcopy(cur, last);
    }
    dtFreeNavMeshQuery(q);
}

// Polys near a point: to see the levels of a structure.
static void cmdDump(dtNavMeshQuery* q, float x, float y, float r, float zmin, float zmax)
{
    (void)q;
    loadAround(x, y, 0);
    float p[3];
    toDt(x, y, 0, p);
    int tx, ty;
    g_mesh->calcTileLoc(p, &tx, &ty);
    const dtMeshTile* tiles[8];
    int n = g_mesh->getTilesAt(tx, ty, tiles, 8);
    struct Row
    {
        float z0, z1, cx, cy;
        int area, flags, comp, verts;
    };
    std::vector<Row> rows;
    for (int t = 0; t < n; ++t)
    {
        const dtMeshTile* tile = tiles[t];
        dtPolyRef base = g_mesh->getPolyRefBase(tile);
        for (int i = 0; i < tile->header->polyCount; ++i)
        {
            const dtPoly* poly = &tile->polys[i];
            if (poly->getType() != DT_POLYTYPE_GROUND)
                continue;
            dtPolyRef ref = base | (dtPolyRef)i;
            float z0, z1, cx, cy;
            int area, flags;
            polyInfo(ref, &z0, &z1, &cx, &cy, &area, &flags);
            if (std::hypot(cx - x, cy - y) > r || z1 < zmin || z0 > zmax)
                continue;
            int c = pass(poly, NAV_GROUND | NAV_WATER, g_exc)
                        ? componentOf(ref, NAV_GROUND | NAV_WATER, g_exc)
                        : -1;
            rows.push_back({z0, z1, cx, cy, area, flags, c, poly->vertCount});
        }
    }
    std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.z0 < b.z0; });
    printf("dump (%.1f %.1f) r=%.1f z=[%.1f,%.1f]: %zu polys\n", x, y, r, zmin, zmax, rows.size());
    std::map<int, std::pair<int, std::pair<float, float>>> comps;
    for (auto& w : rows)
    {
        printf("  z=[%8.2f,%8.2f] c=(%8.2f,%8.2f) d=%5.1f area=%2d flags=%-3s comp=%d\n", w.z0, w.z1, w.cx, w.cy,
               std::hypot(w.cx - x, w.cy - y), w.area, flagStr(w.flags), w.comp);
        auto& e = comps[w.comp];
        if (!e.first)
            e.second = {w.z0, w.z1};
        e.first++;
        e.second.first = std::min(e.second.first, w.z0);
        e.second.second = std::max(e.second.second, w.z1);
    }
    printf("components in this box:\n");
    for (auto& c : comps)
        printf("  comp %d: %d polys here, z=[%.1f,%.1f], total size %d\n", c.first, c.second.first, c.second.second.first,
               c.second.second.second, c.first >= 0 ? g_compSize[c.first] : 0);
}


// Polys near a point with their vertices and neighbours.
static void cmdPolys(float x, float y, float r, float zmin, float zmax)
{
    loadAround(x, y, 0);
    float p[3];
    toDt(x, y, 0, p);
    int tx, ty;
    g_mesh->calcTileLoc(p, &tx, &ty);
    const dtMeshTile* tiles[8];
    int n = g_mesh->getTilesAt(tx, ty, tiles, 8);
    for (int t = 0; t < n; ++t)
    {
        const dtMeshTile* tile = tiles[t];
        dtPolyRef base = g_mesh->getPolyRefBase(tile);
        printf("tile header: polys=%d verts=%d detailMeshes=%d walkableHeight=%.3f radius=%.3f climb=%.3f bmin=(%.1f %.1f %.1f)\n",
               tile->header->polyCount, tile->header->vertCount, tile->header->detailMeshCount,
               tile->header->walkableHeight, tile->header->walkableRadius, tile->header->walkableClimb,
               tile->header->bmin[2], tile->header->bmin[0], tile->header->bmin[1]);
        for (int i = 0; i < tile->header->polyCount; ++i)
        {
            const dtPoly* poly = &tile->polys[i];
            if (poly->getType() != DT_POLYTYPE_GROUND)
                continue;
            dtPolyRef ref = base | (dtPolyRef)i;
            float z0, z1, cx, cy;
            int area, flags;
            polyInfo(ref, &z0, &z1, &cx, &cy, &area, &flags);
            if (std::hypot(cx - x, cy - y) > r || z1 < zmin || z0 > zmax)
                continue;
            int c = pass(poly, NAV_GROUND | NAV_WATER, g_exc) ? componentOf(ref, NAV_GROUND | NAV_WATER, g_exc) : -1;
            printf("poly %d area=%d flags=%s comp=%d(size %d) verts=%d\n", i, area, flagStr(flags), c,
                   c >= 0 ? g_compSize[c] : 0, poly->vertCount);
            for (int j = 0; j < poly->vertCount; ++j)
            {
                const float* v = &tile->verts[poly->verts[j] * 3];
                unsigned short nei = poly->neis[j];
                char nb[32];
                if (nei == 0)
                    strcpy(nb, "wall");
                else if (nei & DT_EXT_LINK)
                    snprintf(nb, sizeof(nb), "ext%d", nei & 0xff);
                else
                    snprintf(nb, sizeof(nb), "poly %d", nei - 1);
                printf("    v%-5d (%8.2f %8.2f %8.2f) edge-> %s\n", poly->verts[j], v[2], v[0], v[1], nb);
            }
        }
    }
}

// Nodes: each line "id x y z". Output: height of the navmesh under / over the node.
static void cmdNodes(dtNavMeshQuery* q, const char* file)
{
    FILE* f = fopen(file, "r");
    if (!f)
    {
        fprintf(stderr, "cannot open %s\n", file);
        return;
    }
    dtQueryFilter flt;
    flt.setIncludeFlags(0xffff);
    flt.setExcludeFlags(0);
    char line[512];
    while (fgets(line, sizeof(line), f))
    {
        long id;
        float x, y, z;
        if (sscanf(line, "%ld %f %f %f", &id, &x, &y, &z) != 4)
            continue;
        loadAround(x, y, 0);
        if (!g_loaded.count({gridOf(x), gridOf(y)}))
        {
            printf("%ld\tNOTILE\n", id);
            continue;
        }
        auto levels = column(q, x, y);
        // nearest level in height
        float best = 1e9f;
        float below = 1e9f; // nearest level at or below the node (node - level >= -0.5)
        for (auto& l : levels)
        {
            float d = z - l.z;
            if (std::fabs(d) < std::fabs(best))
                best = d;
            if (d >= -0.5f && d < below)
                below = d;
        }
        float p[3], closest[3];
        toDt(x, y, z, p);
        float ext[3] = {5, 5, 5};
        dtPolyRef ref = 0;
        float d3 = -1;
        if (dtStatusSucceed(q->findNearestPoly(p, ext, &flt, &ref, closest)) && ref)
            d3 = dtVdist(closest, p);
        printf("%ld\t%zu\t%.2f\t%.2f\t%.2f\n", id, levels.size(), levels.empty() ? 9999.f : best,
               below > 1e8f ? 9999.f : below, d3);
    }
    fclose(f);
}

int main(int argc, char** argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "usage: navq <mmapsDir> <mapId> chain|path|pathv|near|col|dump|polys|nodes ..., see README.md\n");
        return 1;
    }
    if (getenv("NAVQ_STEEP"))
        g_exc = NAV_MAGMA | NAV_SLIME;
    g_dir = argv[1];
    g_map = (uint32_t)atoi(argv[2]);
    if (!initMesh())
        return 1;
    std::string cmd = argv[3];
    dtNavMeshQuery* q = dtAllocNavMeshQuery();
    q->init(g_mesh, 65535);
    auto A = [&](int i) { return (float)atof(argv[i]); };
    if (cmd == "col" && argc >= 6)
        cmdCol(q, A(4), A(5));
    else if (cmd == "near" && argc >= 7)
        cmdNear(q, A(4), A(5), A(6));
    else if ((cmd == "path" || cmd == "pathv") && argc >= 10)
        cmdPath(g_mesh, A(4), A(5), A(6), A(7), A(8), A(9), argc > 10 ? atoi(argv[10]) : 74, argc > 11 ? atoi(argv[11]) : 1024,
                cmd == "pathv");
    else if (cmd == "chain" && argc >= 10)
        cmdChain(g_mesh, A(4), A(5), A(6), A(7), A(8), A(9));
    else if (cmd == "dump" && argc >= 9)
        cmdDump(q, A(4), A(5), A(6), A(7), A(8));
    else if (cmd == "polys" && argc >= 9)
        cmdPolys(A(4), A(5), A(6), A(7), A(8));
    else if (cmd == "nodes" && argc >= 5)
        cmdNodes(q, argv[4]);
    else
    {
        fprintf(stderr, "bad command\n");
        return 1;
    }
    return 0;
}
