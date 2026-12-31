/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "FlightPath.h"
#include "BotMovementFlags.h"
#include "DBCStores.h"
#include "Map.h"
#include "ModelIgnoreFlags.h"
#include "Player.h"
#include "TravelNode.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr float PART_LENGTH = 300.0f;
constexpr float MIN_FLY_HEIGHT = 15.0f;
// cmangos: a tenth of the distance, and not more than this.
constexpr float MAX_FLY_HEIGHT = 100.0f;
constexpr uint32 CLIMB_ATTEMPTS = 6;
// Around a no-fly zone, in radians.
constexpr float TURN_STEP = 0.3f;
constexpr float TURN_MAX = 2.7f;
// cmangos isOutside: nothing above the place up to this height.
constexpr float OPEN_SKY_HEIGHT = 500.0f;
constexpr uint8 LANDING_SEARCH_STEPS = 3;

/// May somebody fly here?
bool IsFlyingAllowed(Player const* bot, float x, float y, float z)
{
    AreaTableEntry const* area = sAreaTableStore.LookupEntry(bot->GetMap()->GetAreaId(bot->GetPhaseMask(), x, y, z));
    return area && area->IsFlyable() && !(area->flags & AREA_FLAG_NO_FLY_ZONE) &&
           !sTravelMgr.IsInNoFlyZone(WorldPosition(bot->GetMapId(), x, y, z));
}

/// Can the bot land here: on the ground or in shallow water, and under the open sky?
bool CanLandAt(Player const* bot, WorldPosition const& position)
{
    if (position.GetMapId() != bot->GetMapId())
    {
        return false;
    }

    float const x = position.GetPositionX();
    float const y = position.GetPositionY();
    float const z = position.GetPositionZ();

    // A little higher: a place on the bottom of the water, or of the lava, can be just below the ground, where this
    // core sees no liquid. In a liquid the bot cannot mount again.
    // And a little lower: a point of a path on deep water is up to a yard above it.
    float const aboveGround = std::max(z, bot->GetMap()->GetGridHeight(x, y)) + 0.5f;
    float const belowSurface = z - 1.1f;
    auto const isInWater = [&](float height)
    { return bot->GetMap()->IsInWater(bot->GetPhaseMask(), x, y, height, bot->GetCollisionHeight()); };

    return IsFlyingAllowed(bot, x, y, z) && !isInWater(std::fabs(aboveGround - z) < 3.0f ? aboveGround : z) &&
           (!isInWater(belowSurface) || bot->GetMapHeight(x, y, z) > belowSurface) &&
           FlightPath::IsUnderOpenSky(bot, position);
}
}  // namespace

bool FlightPath::IsUnderOpenSky(Player const* bot, WorldPosition const& position)
{
    Map* map = bot->GetMap();
    float const x = position.GetPositionX();
    float const y = position.GetPositionY();
    float const z = position.GetPositionZ();

    // The terrain is not part of the line of sight: in a cave it is above the position.
    if (map->GetGridHeight(x, y) > z + BotMovementFlags::LANDED_HEIGHT)
    {
        return false;
    }

    return map->isInLineOfSight(x, y, z + 2.0f, x, y, z + OPEN_SKY_HEIGHT, bot->GetPhaseMask(), LINEOFSIGHT_ALL_CHECKS,
                                VMAP::ModelIgnoreFlags::Nothing);
}

bool FlightPath::FindLanding(Player* bot, WorldPosition start, WorldPosition goal, TravelPath& lastPath,
                             WorldPosition& landing)
{
    if (CanLandAt(bot, goal))
    {
        landing = goal;
        return true;
    }

    // From the end of the trip that is in progress to its start.
    if (!lastPath.empty() && lastPath.getBack().distance(goal) < start.distance(goal) * 0.1f)
    {
        std::vector<PathNodePoint> const& points = lastPath.GetPathRef();
        for (auto point = points.rbegin(); point != points.rend(); ++point)
        {
            // Not at a point of a ship or a flight, but the bot can go to a portal.
            if (!point->isWalkable() && point->type != PathNodeType::NODE_AREA_TRIGGER &&
                point->type != PathNodeType::NODE_STATIC_PORTAL)
            {
                continue;
            }

            if (CanLandAt(bot, point->point))
            {
                landing = point->point;
                return true;
            }
        }

        return false;
    }

    // In the air a path is a straight line, and its other end is the place of the bot itself.
    if (start.GetMapId() != goal.GetMapId() || bot->CanFly())
    {
        return false;
    }

    for (WorldPosition const& point : start.getPathFromPath({goal}, bot, LANDING_SEARCH_STEPS))
    {
        if (CanLandAt(bot, point))
        {
            landing = point;
            return true;
        }
    }

    return false;
}

FlightPath::FlightPath(Player const* bot, WorldPosition const& start, WorldPosition const& landing, float& side)
    : _bot(bot), _start(start), _landing(landing), _distance(start.GetExactDist2d(&landing))
{
    SetPoints(0.0f);
    if (!IsAllowed())
    {
        TurnAround(side);
    }

    ClimbOverObstacles();
    if (_isLanding)
    {
        _points.emplace_back(landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ());
    }
}

bool FlightPath::IsAllowed() const
{
    // Down a cliff two points can be 200 yards apart.
    constexpr float MAX_GAP = 2.0f * STEP;
    for (size_t i = 0; i < _points.size(); ++i)
    {
        G3D::Vector3 const& from = _points[i ? i - 1 : 0];
        G3D::Vector3 const way = _points[i] - from;
        uint32 const parts = std::max(1u, uint32(std::ceil(way.length() / MAX_GAP)));
        for (uint32 part = 1; part <= parts; ++part)
        {
            G3D::Vector3 const point = from + way * (float(part) / float(parts));
            if (!IsFlyingAllowed(_bot, point.x, point.y, point.z))
            {
                return false;
            }
        }
    }

    return true;
}

float FlightPath::GetLength() const
{
    float length = 0.0f;
    for (size_t i = 1; i < _points.size(); ++i)
    {
        length += (_points[i] - _points[i - 1]).length();
    }

    return length;
}

// The highest ground, roof or water at this place.
float FlightPath::GetTop(float x, float y) const
{
    Map* map = _bot->GetMap();
    float const grid = map->GetGridHeight(x, y);
    float const water = map->GetWaterLevel(x, y);
    // Not into a deep valley, and not into the void: between the islands of Outland the ground is 500 yards below them,
    // or there is none.
    float const lowest = std::min(_start.GetPositionZ(), _landing.GetPositionZ());
    float const from = std::max({grid, _start.GetPositionZ(), _landing.GetPositionZ()}) + OPEN_SKY_HEIGHT;
    // Down to the ground: Naxxanar is 1,300 yards below a flight to the Storm Peaks.
    float const range = from - std::max(grid, lowest);
    float top = std::max({grid, water, map->GetHeight(_bot->GetPhaseMask(), x, y, from, true, range)});

    // Under Dalaran: over the city, the server takes the mount away.
    if (top > grid + 2.0f * MAX_FLY_HEIGHT && !IsFlyingAllowed(_bot, x, y, top + MIN_FLY_HEIGHT))
    {
        top = std::max(grid, water);
    }

    return std::max(top, lowest);
}

void FlightPath::SetPoints(float turn)
{
    _groundLength = turn ? PART_LENGTH / 2.0f : std::min(_distance, PART_LENGTH);
    _isLanding = !turn && _groundLength >= _distance;
    uint32 const steps = std::max(1u, uint32(std::ceil(_groundLength / STEP)));
    float const stepLength = _groundLength / steps;
    float const angle = _start.GetAngle(&_landing) + turn;
    auto const getX = [&](uint32 step) { return _start.GetPositionX() + std::cos(angle) * stepLength * step; };
    auto const getY = [&](uint32 step) { return _start.GetPositionY() + std::sin(angle) * stepLength * step; };

    // One step more than the bot flies, to see what comes.
    std::vector<float> tops;
    for (uint32 i = 0; i <= steps + 1; ++i)
    {
        tops.push_back(GetTop(getX(i), getY(i)));
    }

    _points.clear();
    _points.emplace_back(_start.GetPositionX(), _start.GetPositionY(), _start.GetPositionZ());
    bool const isNear = _distance < STEP;
    float const climb = std::max(tops[0], tops[1]) + MIN_FLY_HEIGHT;
    if (climb > _start.GetPositionZ() + 1.0f && !isNear)
    {
        _points.emplace_back(_start.GetPositionX(), _start.GetPositionY(), climb);
    }

    _firstPoint = _points.size();
    if (isNear)
    {
        return;
    }

    float const height = std::clamp(_distance / 10.0f, MIN_FLY_HEIGHT, MAX_FLY_HEIGHT);
    for (uint32 i = 1; i <= steps; ++i)
    {
        // Lower near the landing place.
        float const rest = _distance - stepLength * i;
        float const above = turn ? height : std::min(height, MIN_FLY_HEIGHT + rest / 2.0f);
        _points.emplace_back(getX(i), getY(i), std::max({tops[i - 1], tops[i], tops[i + 1]}) + above);
    }
}

// The smallest turn that is free, and always to the same side. Without one the way stays straight.
void FlightPath::TurnAround(float& side)
{
    for (float turn = TURN_STEP; turn <= TURN_MAX; turn += TURN_STEP)
    {
        for (float const newSide : {1.0f, -1.0f})
        {
            if (side && side != newSide)
            {
                continue;
            }

            SetPoints(turn * newSide);
            if (IsAllowed())
            {
                side = newSide;
                return;
            }
        }
    }

    side = 0.0f;
    SetPoints(0.0f);
}

// The tops are single places. Between two of them can be a tower or a tree.
void FlightPath::ClimbOverObstacles()
{
    for (uint32 attempt = 0; attempt < CLIMB_ATTEMPTS; ++attempt)
    {
        bool isClear = true;
        for (size_t i = _firstPoint; i < _points.size(); ++i)
        {
            G3D::Vector3& from = _points[i - 1];
            G3D::Vector3& to = _points[i];
            if (_bot->GetMap()->isInLineOfSight(from.x, from.y, from.z, to.x, to.y, to.z, _bot->GetPhaseMask(),
                                                LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
            {
                continue;
            }

            isClear = false;
            to.z += STEP;
            if (i > 1)
            {
                from.z += STEP;
            }
        }

        if (isClear)
        {
            return;
        }
    }
}
