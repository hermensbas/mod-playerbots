#!/usr/bin/env python3
"""Find the roads of the game in the files of a WoW 3.3.5a client, and write them as SQL for the travel nodes. See
README.md."""
import argparse
from concurrent.futures import ProcessPoolExecutor
from functools import partial

import numpy as np

from clean import clean
from lines import find_lines
from paint import CONTINENTS, CORNER, read_tile

TILES = 64  # in a row
MARGIN = 110  # yards of the next tiles, so that the roads of two tiles fit together
ROWS = 1000  # of the table in one line of SQL
TABLE = 'playerbots_travelnode_road'
HEAD = f'''-- The roads of the four continents, for the ways between the travel nodes: points in the middle of each one.
-- From the textures of the game client, made with tools/road_finder.
DROP TABLE IF EXISTS `{TABLE}`;
CREATE TABLE `{TABLE}` (
`id` int unsigned NOT NULL AUTO_INCREMENT,
`map_id` smallint unsigned NOT NULL,
`x` float NOT NULL,
`y` float NOT NULL,
`z` float NOT NULL,
PRIMARY KEY (`id`),
KEY `map_id` (`map_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='Roads for the travel nodes';
'''


def main():
    """Reads all tiles, finds the lines on each of them, and writes the file."""
    options = read_options()
    lines = [HEAD]
    with ProcessPoolExecutor(options.processes) as pool:
        for map_id, name in CONTINENTS.items():
            places = [(x, y) for x in range(TILES) for y in range(TILES)]
            tiles = pool.map(partial(read_tile, options.client, map_id), *zip(*places), chunksize=16)
            tiles = {place: tile for place, tile in zip(places, tiles) if tile}
            jobs = [join_tiles(tiles, place) for place in tiles]
            points = clean(np.concatenate(list(pool.map(find_tile_lines, jobs))))
            print(f'{name}: {len(points):,} points, about {len(points) * 2.6:,.0f} yards of road')
            lines += write_rows(map_id, points)
    with open(options.out, 'w', encoding='utf-8', newline='\n') as file:
        file.writelines(lines)


def read_options():
    """The options of the command. The README has a table with the same ones."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--client', required=True, help='folder of a WoW 3.3.5a client')
    parser.add_argument('--out', default='roads.sql', help='the file that it writes')
    parser.add_argument('--processes', type=int, help='how many tiles at the same time')
    return parser.parse_args()


def join_tiles(tiles, place):
    """A tile with a margin of its neighbours: its place and size on the grid, the heights and the paint."""
    tile = tiles[place]
    rows, columns = tile.roads.shape
    heights = np.full((rows + 2 * MARGIN, columns + 2 * MARGIN), np.nan, np.float32)
    roads = np.zeros(heights.shape, np.uint8)
    for x in range(place[0] - 1, place[0] + 2):
        for y in range(place[1] - 1, place[1] + 2):
            other = tiles.get((x, y))
            if not other:
                continue
            row, column = other.row - tile.row + MARGIN, other.column - tile.column + MARGIN
            top, left = max(row, 0), max(column, 0)
            bottom = min(row + other.roads.shape[0], heights.shape[0])
            right = min(column + other.roads.shape[1], heights.shape[1])
            if top < bottom and left < right:
                part = slice(top - row, bottom - row), slice(left - column, right - column)
                heights[top:bottom, left:right], roads[top:bottom, left:right] = other.heights[part], other.roads[part]
    return tile.row, tile.column, rows, columns, heights, roads


def find_tile_lines(job):
    """The points on one tile. Those in the margin belong to its neighbours."""
    row, column, rows, columns, heights, roads = job
    points = find_lines(heights, roads, row - MARGIN, column - MARGIN)
    south, east = CORNER - row - points[:, 0], CORNER - column - points[:, 1]
    return points[(south >= 0) & (south < rows) & (east >= 0) & (east < columns)]


def write_rows(map_id, points):
    """The SQL for the points of one map."""
    for start in range(0, len(points), ROWS):
        rows = ',\n'.join(f'({map_id},{x:.1f},{y:.1f},{z:.1f})' for x, y, z in points[start:start + ROWS])
        yield f'INSERT INTO `{TABLE}` (`map_id`, `x`, `y`, `z`) VALUES\n{rows};\n'


if __name__ == '__main__':
    main()
