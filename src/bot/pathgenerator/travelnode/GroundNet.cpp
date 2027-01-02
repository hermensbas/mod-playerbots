/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GroundNet.h"
#include "DetourCommon.h"

namespace
{
/// Is there a link from this poly to the other one?
bool HasLink(dtMeshTile const& tile, dtPoly const& poly, dtPolyRef other)
{
    for (unsigned int i = poly.firstLink; i != DT_NULL_LINK; i = tile.links[i].next)
    {
        if (tile.links[i].ref == other)
        {
            return true;
        }
    }

    return false;
}

/// The middle of the line where a link leaves its poly. At the edge of a tile it can be a part of that line.
NavPoint GetMiddle(dtMeshTile const& tile, dtPoly const& poly, dtLink const& link)
{
    constexpr unsigned char INSIDE_TILE = 0xff;
    constexpr float FULL = 255.0f;
    bool const isPart = link.side != INSIDE_TILE;
    float const from = isPart ? link.bmin / FULL : 0.0f;
    float const to = isPart ? link.bmax / FULL : 1.0f;
    NavPoint middle{};
    dtVlerp(middle.data(), &tile.verts[poly.verts[link.edge] * 3],
            &tile.verts[poly.verts[(link.edge + 1) % poly.vertCount] * 3], (from + to) / 2.0f);
    return middle;
}
}  // namespace

GroundNet::GroundNet(dtNavMesh const& navMesh, dtQueryFilter const& filter) : _navMesh(navMesh)
{
    ReadPolys(filter);
    VisitTiles(
        [this](dtMeshTile const& tile, uint32 first)
        {
            for (int i = 0; i < tile.header->polyCount; ++i)
            {
                if (_refs[first + i])
                {
                    ReadBorders(tile, tile.polys[i], first + i);
                }
            }
        });
    SortBorders();
    FindIslands();
}

uint32 GroundNet::GetNumber(dtPolyRef poly) const
{
    unsigned int salt = 0;
    unsigned int tile = 0;
    unsigned int number = 0;
    _navMesh.decodePolyId(poly, salt, tile, number);
    return _firstPolys[tile] + number;
}

bool GroundNet::IsConnected(dtPolyRef first, dtPolyRef second) const
{
    return _islands[GetNumber(first)] == _islands[GetNumber(second)];
}

template <typename Visit>
void GroundNet::VisitTiles(Visit const& visit) const
{
    for (int i = 0; i < _navMesh.getMaxTiles(); ++i)
    {
        dtMeshTile const* tile = _navMesh.getTile(i);
        if (tile && tile->header)
        {
            visit(*tile, _firstPolys[i]);
        }
    }
}

void GroundNet::ReadPolys(dtQueryFilter const& filter)
{
    uint32 count = 0;
    for (int i = 0; i < _navMesh.getMaxTiles(); ++i)
    {
        _firstPolys.push_back(count);
        dtMeshTile const* tile = _navMesh.getTile(i);
        count += tile && tile->header ? tile->header->polyCount : 0;
    }

    _polys.resize(count + 1);
    _refs.resize(count + 1);
    VisitTiles(
        [&](dtMeshTile const& tile, uint32 first)
        {
            dtPolyRef const base = _navMesh.getPolyRefBase(&tile);
            for (int i = 0; i < tile.header->polyCount; ++i)
            {
                dtPoly const& poly = tile.polys[i];
                if (filter.passFilter(base | i, &tile, &poly))
                {
                    _refs[first + i] = base | i;
                    _polys[first + i].price = filter.getAreaCost(poly.getArea());
                    _polys[first + i].isSteep = poly.getArea() == NAV_AREA_STEEP;
                }
            }
        });
}

void GroundNet::ReadBorders(dtMeshTile const& tile, dtPoly const& poly, uint32 number)
{
    bool const isJump = poly.getType() == DT_POLYTYPE_OFFMESH_CONNECTION;
    for (unsigned int i = poly.firstLink; i != DT_NULL_LINK; i = tile.links[i].next)
    {
        dtLink const& link = tile.links[i];
        uint32 const other = link.ref ? GetNumber(link.ref) : number;
        if (other == number || !_refs[other])
        {
            continue;
        }

        dtMeshTile const* otherTile = nullptr;
        dtPoly const* otherPoly = nullptr;
        _navMesh.getTileAndPolyByRefUnsafe(link.ref, &otherTile, &otherPoly);
        if (isJump)
        {
            // Only this poly knows where a jump begins and ends. One that goes one way is no use: a link of the travel
            // nodes goes there and back.
            if (HasLink(*otherTile, *otherPoly, _refs[number]))
            {
                float const* place = &tile.verts[poly.verts[link.edge] * 3];
                _borders.push_back({{place[0], place[1], place[2]}, {number, other}});
            }
        }
        else if (number < other && otherPoly->getType() != DT_POLYTYPE_OFFMESH_CONNECTION)
        {
            _borders.push_back({GetMiddle(tile, poly, link), {number, other}});
        }
    }
}

void GroundNet::SortBorders()
{
    std::vector<uint32> counts(_polys.size());
    for (Border const& border : _borders)
    {
        for (uint32 const poly : border.polys)
        {
            ++counts[poly];
        }
    }

    for (std::size_t i = 1; i < _polys.size(); ++i)
    {
        _polys[i].firstBorder = _polys[i - 1].firstBorder + counts[i - 1];
    }

    _bordersOfPolys.resize(_polys.back().firstBorder);
    for (uint32 i = 0; i < _borders.size(); ++i)
    {
        for (uint32 const poly : _borders[i].polys)
        {
            _bordersOfPolys[_polys[poly].firstBorder + --counts[poly]] = i;
        }
    }
}

void GroundNet::FindIslands()
{
    _islands.resize(_polys.size());
    std::vector<uint32> open;
    uint32 island = 0;
    for (uint32 start = 0; start < _polys.size(); ++start)
    {
        if (!_refs[start] || _islands[start])
        {
            continue;
        }

        _islands[start] = ++island;
        open.assign(1, start);
        while (!open.empty())
        {
            uint32 const poly = open.back();
            open.pop_back();
            for (uint32 const border : GetBordersOf(poly))
            {
                for (uint32 const next : _borders[border].polys)
                {
                    if (!_islands[next])
                    {
                        _islands[next] = island;
                        open.push_back(next);
                    }
                }
            }
        }
    }
}
