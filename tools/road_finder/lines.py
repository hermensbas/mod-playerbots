"""From the paint of a road to points in its middle, 2 to 3 yards apart."""
import numpy as np
from scipy import ndimage
from scipy.spatial import cKDTree

from paint import CORNER

LEAST_PAINT = 38  # of 255, after the blur: a narrow path is only some grains of paint
BRIGHTER = 1.4  # times as much paint as around it. Some zones have the paint of a road thinly on their normal ground
AROUND = 20  # yards
SMALLEST_SPOT = 60  # yards x yards
LARGEST_HOLE = 220  # yards x yards. A wide road has holes in its paint
WIDEST = 22  # yards from the middle to the side. A wider field of paint is no road
LARGEST_SQUARE = 700  # yards x yards of such a field: smaller ones are crossings and squares in a town
LONGEST_GAP = 80  # yards, for a bridge, or a piece without paint


def find_lines(heights, paint, row, column):
    """The points on the roads of this part of the grid: x, y and z in the numbers of the game."""
    road = find_road(paint.astype(np.float32))
    points = np.argwhere(make_thin(road)).astype(float)
    if len(points) < 5:
        return np.zeros((0, 3))
    points = thin_out(straighten(points))
    rows = np.clip(points[:, 0].astype(int), 0, heights.shape[0] - 1)
    columns = np.clip(points[:, 1].astype(int), 0, heights.shape[1] - 1)
    places = np.c_[CORNER - row - points[:, 0] - 0.5, CORNER - column - points[:, 1] - 0.5, heights[rows, columns]]
    places = np.r_[places, close_gaps(points, places)]
    return places[np.isfinite(places).all(1)]


def find_road(paint):
    """Which cells are a road."""
    blurred = ndimage.gaussian_filter(paint, 1.6)
    road = blurred > np.maximum(LEAST_PAINT, BRIGHTER * ndimage.gaussian_filter(paint, AROUND))
    road = ndimage.binary_closing(np.pad(road, 8), iterations=3)[8:-8, 8:-8]
    road |= get_sizes(~road, False) < LARGEST_HOLE
    road &= get_sizes(road) > SMALLEST_SPOT

    # Without the fields that are too wide.
    middle = ndimage.distance_transform_edt(road) > WIDEST
    fields = middle & (get_sizes(middle) > LARGEST_SQUARE)
    if fields.any():
        road &= ndimage.distance_transform_edt(~fields) > 14
        road &= get_sizes(road) > SMALLEST_SPOT
    return road


def get_sizes(cells, with_corners=True):
    """For each cell that is set: how many cells hang together with it. Huge for the others."""
    numbers, _ = ndimage.label(cells, np.ones((3, 3)) if with_corners else None)
    sizes = np.bincount(numbers.ravel())
    return np.where(cells, sizes[numbers], np.iinfo(np.int64).max if not with_corners else 0)


def make_thin(cells):
    """Takes cells away from both sides until a line is left (Zhang and Suen)."""
    cells = np.pad(cells, 1).astype(np.uint8)
    while True:
        removed = 0
        for is_second in (False, True):
            around = [np.roll(cells, step, (0, 1))
                      for step in ((1, 0), (1, -1), (0, -1), (-1, -1), (-1, 0), (-1, 1), (0, 1), (1, 1))]
            north, _, east, _, south, _, west, _ = around
            count = sum(around)
            starts = sum(((around[i] == 0) & (around[(i + 1) % 8] == 1)).astype(np.uint8) for i in range(8))
            if is_second:
                is_side = (north * east * west == 0) & (north * south * west == 0)
            else:
                is_side = (north * east * south == 0) & (east * south * west == 0)
            gone = (cells == 1) & (count >= 2) & (count <= 6) & (starts == 1) & is_side
            removed += gone.sum()
            cells[gone] = 0
        if not removed:
            return cells[1:-1, 1:-1].astype(bool)


def straighten(points):
    """Puts each point on the line through its neighbours: the cells make small steps."""
    for _ in range(3):
        moved = points.copy()
        for i, near in enumerate(cKDTree(points).query_ball_point(points, 7)):
            if len(near) > 4:
                middle = points[near].mean(0)
                direction = np.linalg.svd(points[near] - middle, full_matrices=False)[2][0]
                moved[i] = middle + direction * ((points[i] - middle) @ direction)
        points = moved
    return points


def thin_out(points):
    """One point for each 2 to 3 yards."""
    keep, is_gone, tree = [], np.zeros(len(points), bool), cKDTree(points)
    for i, point in enumerate(points):
        if not is_gone[i]:
            keep.append(i)
            is_gone[tree.query_ball_point(point, 2.2)] = True
    return points[keep]


def close_gaps(points, places):
    """Points between two ends of a road that look at each other."""
    ends = []
    for i, near in enumerate(cKDTree(points).query_ball_point(points, 11)):
        away = points[i] - points[near].mean(0)
        # In the middle of a road the neighbours are on both sides.
        if len(near) >= 3 and np.linalg.norm(away) > 3.6:
            ends.append((i, away / np.linalg.norm(away)))

    gaps = []
    for a, (i, direction) in enumerate(ends):
        for b, (k, other_direction) in enumerate(ends[a + 1:], a + 1):
            way = points[k] - points[i]
            length = np.linalg.norm(way)
            if not 5 < length < LONGEST_GAP:
                continue
            fit = min(direction @ way, -(other_direction @ way)) / length
            if fit > (0.5 if length < 20 else 0.75) and abs(places[i, 2] - places[k, 2]) < length * 0.4 + 3:
                gaps.append((length, a, b))

    used, between = set(), [np.zeros((0, 3))]
    for length, a, b in sorted(gaps):
        if a not in used and b not in used:
            used |= {a, b}
            between.append(np.linspace(places[ends[a][0]], places[ends[b][0]], int(length / 2.5) + 2)[1:-1])
    return np.concatenate(between)
