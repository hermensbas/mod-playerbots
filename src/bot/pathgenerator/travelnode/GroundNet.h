/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GROUNDNET_H
#define PLAYERBOTS_GROUNDNET_H

#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include "NavMarks.h"
#include <array>
#include <limits>
#include <span>
#include <vector>

/// The walking map of a continent as a net: its polys, and the borders where one goes over into the next. Detour looks
/// at 65,535 polys in one search at most, and a continent has up to 2.4 million. This net has no such limit, and a
/// search over it is faster. It never changes, so all threads use the same one.
class GroundNet
{
public:
    // No poly and no border has this number.
    static constexpr uint32 NONE = std::numeric_limits<uint32>::max();

    /// The line between two polys. A way crosses it in the middle.
    struct Border
    {
        NavPoint middle{};
        std::array<uint32, 2> polys{};
    };

    /// A piece of the ground. A search reads millions of them, so it is small: only what each step needs.
    struct Poly
    {
        // Of a yard.
        float price = 0.0f;
        // The place of its first border in the list of all polys.
        uint32 firstBorder : 31 = 0;
        uint32 isSteep : 1 = 0;
    };

    /// Reads the whole map, with the marks that are on it now. `filter`: where a way may go, and what a yard costs.
    GroundNet(dtNavMesh const& navMesh, dtQueryFilter const& filter);

    /// The number of a poly.
    [[nodiscard]] uint32 GetNumber(dtPolyRef poly) const;
    /// The poly with this number.
    [[nodiscard]] Poly const& GetPoly(uint32 number) const { return _polys[number]; }
    /// The name of this poly in Detour. 0 = nobody may walk there.
    [[nodiscard]] dtPolyRef GetRef(uint32 number) const { return _refs[number]; }
    /// The ground that hangs together with this poly: all of its polys have the same number.
    [[nodiscard]] uint32 GetIsland(uint32 number) const { return _islands[number]; }
    /// The border with this number.
    [[nodiscard]] Border const& GetBorder(uint32 number) const { return _borders[number]; }
    /// How many borders there are.
    [[nodiscard]] uint32 GetBorderCount() const { return static_cast<uint32>(_borders.size()); }
    /// The numbers of the borders around a poly.
    [[nodiscard]] std::span<uint32 const> GetBordersOf(uint32 poly) const
    {
        // Behind the last poly is one more, so this is good for the last one too.
        uint32 const first = _polys[poly].firstBorder;
        return {_bordersOfPolys.data() + first, _polys[poly + 1].firstBorder - first};
    }
    /// Is there ground between these two without a gap?
    [[nodiscard]] bool IsConnected(dtPolyRef first, dtPolyRef second) const;

private:
    /// Calls `visit` with each tile, and the number of its first poly.
    template <typename Visit>
    void VisitTiles(Visit const& visit) const;
    /// Finds the polys where a way may go.
    void ReadPolys(dtQueryFilter const& filter);
    /// Finds the borders of one poly. Each border is found only from one of its sides.
    void ReadBorders(dtMeshTile const& tile, dtPoly const& poly, uint32 number);
    /// Makes the list of the borders of each poly.
    void SortBorders();
    /// Gives all polys that hang together the same number.
    void FindIslands();

    dtNavMesh const& _navMesh;
    std::vector<uint32> _firstPolys;  // of each tile
    std::vector<Poly> _polys;
    std::vector<dtPolyRef> _refs;
    std::vector<uint32> _islands;
    std::vector<Border> _borders;
    std::vector<uint32> _bordersOfPolys;
};

#endif
