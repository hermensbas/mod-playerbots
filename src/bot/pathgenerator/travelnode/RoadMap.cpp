/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "RoadMap.h"
#include <cmath>

namespace
{
// A road on a bridge and the one below it are two roads.
constexpr float MAX_HEIGHT = 6.0f;
// The direction of a road comes from its points this near.
constexpr float DIRECTION_RANGE = 8.0f;
}  // namespace

RoadMap::RoadMap(std::vector<NavPoint> const& points)
{
    _places.reserve(points.size());
    for (NavPoint const& point : points)
    {
        _fields[GetField(point[0], point[2])].push_back(static_cast<uint32>(_places.size()));
        _places.push_back({point});
    }

    for (Place& place : _places)
    {
        FindDirection(place);
    }
}

uint64 RoadMap::GetField(float y, float x)
{
    auto const row = static_cast<uint32>(static_cast<int32>(std::floor(y / MAX_RANGE)));
    auto const column = static_cast<uint32>(static_cast<int32>(std::floor(x / MAX_RANGE)));
    return static_cast<uint64>(row) << 32 | column;
}

template <typename Visit>
void RoadMap::VisitFields(NavPoint const& position, Visit const& visit) const
{
    for (float const y : {-MAX_RANGE, 0.0f, MAX_RANGE})
    {
        for (float const x : {-MAX_RANGE, 0.0f, MAX_RANGE})
        {
            auto const field = _fields.find(GetField(position[0] + y, position[2] + x));
            if (field == _fields.end())
            {
                continue;
            }

            for (uint32 const number : field->second)
            {
                visit(number);
            }
        }
    }
}

RoadMap::Place const* RoadMap::FindNearest(NavPoint const& position, float range) const
{
    Place const* nearest = nullptr;
    VisitFields(position,
                [&](uint32 number)
                {
                    Place const& place = _places[number];
                    float const distance = std::hypot(place.point[0] - position[0], place.point[2] - position[2]);
                    if (distance < range && std::fabs(place.point[1] - position[1]) < MAX_HEIGHT)
                    {
                        range = distance;
                        nearest = &place;
                    }
                });
    return nearest;
}

std::vector<uint32> RoadMap::FindAround(NavPoint const& position, float range) const
{
    std::vector<uint32> numbers;
    VisitFields(position,
                [&](uint32 number)
                {
                    NavPoint const& point = _places[number].point;
                    if (std::hypot(point[0] - position[0], point[1] - position[1], point[2] - position[2]) < range)
                    {
                        numbers.push_back(number);
                    }
                });
    return numbers;
}

// The main axis of a group of points: the direction in which they are spread the most.
void RoadMap::FindDirection(Place& place) const
{
    std::vector<uint32> const numbers = FindAround(place.point, DIRECTION_RANGE);
    float middleY = 0.0f;
    float middleX = 0.0f;
    for (uint32 const number : numbers)
    {
        middleY += _places[number].point[0] / numbers.size();
        middleX += _places[number].point[2] / numbers.size();
    }

    float spreadY = 0.0f;
    float spreadX = 0.0f;
    float spreadBoth = 0.0f;
    for (uint32 const number : numbers)
    {
        float const y = _places[number].point[0] - middleY;
        float const x = _places[number].point[2] - middleX;
        spreadY += y * y;
        spreadX += x * x;
        spreadBoth += y * x;
    }

    float const angle = 0.5f * std::atan2(2.0f * spreadBoth, spreadY - spreadX);
    place.directionY = std::cos(angle);
    place.directionX = std::sin(angle);
}
