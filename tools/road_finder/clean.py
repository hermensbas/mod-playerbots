"""Takes out what looks like a road on one tile, but is none on the whole map."""
import numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from scipy.spatial import cKDTree

MOST_POINTS = 46  # within 25 yards: more than a crossing has. That is the floor of a temple or a town
LEAST_LINE = 0.62  # from 0 (a patch) to 1 (a straight line)
NEIGHBOUR = 7  # yards
SHORTEST = 110  # yards. A shorter piece leads nowhere


def clean(points):
    """The points that belong to a road."""
    return drop_short(drop_ragged(drop_floors(points)))


def drop_floors(points):
    """Without the places that are full of points."""
    tree = cKDTree(points)
    full = [i for i, near in enumerate(tree.query_ball_point(points, 25)) if len(near) > MOST_POINTS]
    is_gone = np.zeros(len(points), bool)
    for near in tree.query_ball_point(points[full], 8) if full else []:
        is_gone[near] = True
    return points[~is_gone]


def drop_ragged(points):
    """Without the places where the points are not in a line."""
    tree, lines = cKDTree(points), np.zeros(len(points))
    for i, near in enumerate(tree.query_ball_point(points, 14)):
        if len(near) > 3:
            # How far the points are spread across the line, and along it.
            across, along = np.linalg.eigvalsh(np.cov(points[near, :2].T, bias=True))
            lines[i] = 1 - np.sqrt(max(across, 0) / max(along, 1e-6))
    return points[[lines[near].mean() > LEAST_LINE for near in tree.query_ball_point(points, 30)]]


def drop_short(points):
    """Without the pieces that are too short."""
    pairs = cKDTree(points).query_pairs(NEIGHBOUR, output_type='ndarray')
    graph = coo_matrix((np.ones(len(pairs)), (pairs[:, 0], pairs[:, 1])), shape=(len(points),) * 2)
    count, pieces = connected_components(graph, directed=False)
    lengths = np.array([np.ptp(points[pieces == piece, :2], axis=0).max() for piece in range(count)])
    return points[lengths[pieces] > SHORTEST]
