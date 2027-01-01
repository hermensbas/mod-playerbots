"""What is under a way on foot: a road, open ground, water, or rock: then it goes through a cave or a building."""
import math
from collections import Counter
from enum import IntEnum

from land import Land

STEP = 4  # yards between two places that are looked at
SMOOTH = 2  # places on both sides. What is shorter than that is no change
LONGEST = 200  # places in one piece: then a piece is not much larger than what you see of it

NEAR_ROAD = 5  # yards from its middle
FIELD = 8  # yards
DEEP = 6  # yards below the land: in a cave, a tunnel or a city below the ground
WET = 1.2  # yards of water, so that somebody swims


class GroundKind(IntEnum):
    """In the order of the legend."""
    ROAD = 0
    OPEN = 1
    WATER = 2
    BELOW = 3


class Roads:
    """The middle of all roads of a map, to find the one next to a place."""

    def __init__(self, points):
        self._fields = {}
        for point in points:
            self._fields.setdefault((point[0] // FIELD, point[1] // FIELD), []).append(point)

    def is_near(self, place):
        """Is a road at this place?"""
        row, column = place[0] // FIELD, place[1] // FIELD
        return any(math.dist(place, point) < NEAR_ROAD
                   for i in (-1, 0, 1) for j in (-1, 0, 1)
                   for point in self._fields.get((row + i, column + j), ()))


def split_ways(ways, road_points, client, folder):
    """The pieces of all these ways on one map, each one with its kind and its places. Without a game client only the
    roads are known."""
    roads, land = Roads(road_points), Land(client, folder) if client else None
    return [piece for way in ways for piece in split_way(way, roads, land)]


def split_way(points, roads, land):
    """The pieces of one way."""
    places = walk(points)
    kinds = [find_kind(place, roads, land) for place in places]
    kinds = [Counter(kinds[max(0, i - SMOOTH):i + SMOOTH + 1]).most_common(1)[0][0] for i in range(len(kinds))]
    start = 0
    for i in range(1, len(places)):
        if i == len(places) - 1 or kinds[i] != kinds[start] or i - start == LONGEST:
            yield kinds[start], places[start:i + 1]
            start = i


def walk(points):
    """A place on the way for each STEP yards, and its two ends."""
    places = [points[0]]
    rest = STEP
    for start, end in zip(points, points[1:]):
        length, done = math.dist(start[:2], end[:2]), 0
        while length - done >= rest:
            done += rest
            places.append(tuple(a + (b - a) * done / length for a, b in zip(start, end)))
            rest = STEP
        rest -= length - done
    places.append(points[-1])
    return places


def find_kind(place, roads, land):
    """The kind of ground at one place."""
    height, water = land.measure(*place[:2]) if land else (None, None)
    if height is not None and height - place[2] > DEEP:
        return GroundKind.BELOW
    if height is not None and water is not None and water > height + WET and place[2] < water + 1:
        return GroundKind.WATER
    return GroundKind.ROAD if roads.is_near(place) else GroundKind.OPEN


def count_percent(areas):
    """How much of the ways in these areas is on each kind of ground. The numbers add up to 100."""
    yards = dict.fromkeys(GroundKind, 0.0)
    for area in areas:
        for kind, places in area.pieces:
            yards[kind] += sum(map(math.dist, places, places[1:]))
    total = sum(yards.values()) or 1
    percent = {kind: int(100 * length / total) for kind, length in yards.items()}
    # What is left goes to the ones that lost the most.
    for kind in sorted(yards, key=lambda kind: percent[kind] - 100 * yards[kind] / total)[:100 - sum(percent.values())]:
        percent[kind] += 1
    return percent
