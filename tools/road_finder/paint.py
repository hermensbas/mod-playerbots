"""Reads one tile of the land from a WoW 3.3.5a client: how high the ground is, and where a road is painted on it.

All numbers are on a grid with one cell for each yard. Its first cell is in the north-west corner of the world."""
import math
import struct
import sys
from dataclasses import dataclass
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'node_routes_image_generator'))
from client import open_client  # noqa: E402

CONTINENTS = {0: 'Azeroth', 1: 'Kalimdor', 530: 'Expansion01', 571: 'Northrend'}
CORNER = 17100  # yards from the middle of the world to the corner of the grid
PIECE = 1600 / 48  # yards: a tile has 16 x 16 of these pieces
SQUARE = PIECE / 8

# The name of a texture says that it is a road. In Northrend one of them is the normal ground of a whole zone.
ROAD_WORDS = ('road', 'path', 'cobble', 'street')
NO_ROADS = {(571, 'bonewastesroad.blp')}

COMPRESSED = 0x200  # a flag of a layer
ROAD_PAINT = 80  # of 255. With less than this nowhere, a tile has no road


@dataclass
class Tile:
    """A part of the grid. row and column say where it begins."""
    row: int
    column: int
    heights: np.ndarray  # not a number where the land has a hole
    roads: np.ndarray  # from 0 to 255: how much you see of a road


def read_tile(folder, map_id, x, y):
    """One tile, or None when it is not there or has no road."""
    name = CONTINENTS[map_id]
    data = open_client(folder).read(f'World\\Maps\\{name}\\{name}_{x}_{y}.adt')
    if not data:
        return None
    textures, pieces = read_parts(data)
    parts = [read_piece(data, start, textures, map_id) for start in pieces]
    if not any((roads > ROAD_PAINT).any() for _, _, _, roads in parts):
        return None

    row, column = min(part[0] for part in parts), min(part[1] for part in parts)
    size = (max(part[0] + part[2].shape[0] for part in parts) - row,
            max(part[1] + part[2].shape[1] for part in parts) - column)
    tile = Tile(row, column, np.full(size, np.nan, np.float32), np.zeros(size, np.uint8))
    for first_row, first_column, heights, roads in parts:
        place = (slice(first_row - row, first_row - row + heights.shape[0]),
                 slice(first_column - column, first_column - column + heights.shape[1]))
        tile.heights[place], tile.roads[place] = heights, roads
    return tile


def read_parts(data):
    """The names of the textures, and where each of the 256 pieces begins."""
    textures, pieces, position = [], [], 0
    while position + 8 <= len(data):
        name, size = struct.unpack_from('<4sI', data, position)
        if name == b'XETM':
            names = data[position + 8:position + 8 + size].decode('latin-1').lower().split('\0')
            textures = [texture.rpartition('\\')[2] for texture in names if texture]
        elif name == b'KNCM':
            pieces.append(position)
        position += 8 + size
    return textures, pieces


def read_piece(data, start, textures, map_id):
    """One piece of 33 yards: its first row and column on the grid, the heights, and the paint of the roads."""
    header = struct.unpack_from('<16I', data, start + 8)
    north, west, base = struct.unpack_from('<3f', data, start + 8 + 0x68)
    rows = np.arange(math.ceil(CORNER - north), math.ceil(CORNER - north + PIECE))
    columns = np.arange(math.ceil(CORNER - west), math.ceil(CORNER - west + PIECE))
    # The place of each cell in this piece, in squares from its corner.
    down, right = np.meshgrid(np.clip((north - CORNER + rows) / SQUARE, 0, 7.9999),
                              np.clip((west - CORNER + columns) / SQUARE, 0, 7.9999), indexing='ij')
    heights = read_heights(data, start + header[5] + 8, down, right) + base
    holes = header[15] & 0xffff
    heights[(holes >> ((down // 2).astype(int) * 4 + (right // 2).astype(int)) & 1).astype(bool)] = np.nan
    paint = read_road_paint(data, start, header, textures, map_id)
    return rows[0], columns[0], heights, paint[(down * 8).astype(int), (right * 8).astype(int)]


def read_heights(data, start, down, right):
    """The height of each cell. A square has its four corners and a fifth point in the middle: four triangles."""
    values = np.frombuffer(data, np.float32, 145, start)
    corners = np.array([values[17 * i:17 * i + 9] for i in range(9)])
    middles = np.array([values[17 * i + 9:17 * i + 17] for i in range(8)])
    i, j = down.astype(int), right.astype(int)
    u, v = down - i, right - j
    middle = middles[i, j]
    north_west, north_east = corners[i, j], corners[i, j + 1]
    south_west, south_east = corners[i + 1, j], corners[i + 1, j + 1]
    north = north_west * (1 - u - v) + north_east * (v - u) + middle * 2 * u
    west = north_west * (1 - u - v) + south_west * (u - v) + middle * 2 * v
    south = south_west * (u - v) + south_east * (u + v - 1) + middle * 2 * (1 - u)
    east = north_east * (v - u) + south_east * (u + v - 1) + middle * 2 * (1 - v)
    return np.select([(u <= v) & (u <= 1 - v), (v < u) & (v <= 1 - u), u > v], [north, west, south], east)


def read_road_paint(data, start, header, textures, map_id):
    """How much you see of a road on the 64 x 64 points of a piece: a layer of paint covers the ones below it."""
    layers = []
    for number in range(header[3]):
        texture, flags, offset, _ = struct.unpack_from('<4I', data, start + header[7] + 8 + 16 * number)
        paint = read_paint(data, start + header[9] + 8 + offset, flags) if number else np.full((64, 64), 255.0)
        layers.append((textures[texture], paint))

    roads = np.zeros((64, 64), np.float32)
    for number, (texture, paint) in enumerate(layers):
        if (map_id, texture) in NO_ROADS or not any(word in texture for word in ROAD_WORDS):
            continue
        seen = paint.astype(np.float32)
        for _, cover in layers[number + 1:]:
            seen = seen * (1 - cover / 255)
        roads = np.maximum(roads, seen)
    return roads


def read_paint(data, position, flags):
    """A layer of paint: 64 x 64 values from 0 to 255."""
    if not flags & COMPRESSED:
        pairs = np.frombuffer(data, np.uint8, 2048, position)
        return np.stack((pairs & 15, pairs >> 4), 1).reshape(64, 64) * 17.0

    values = bytearray()
    while len(values) < 4096:
        count, is_same = data[position] & 127, data[position] & 128
        position += 1
        if is_same:
            values += data[position:position + 1] * count
            position += 1
        else:
            values += data[position:position + count]
            position += count
    return np.frombuffer(bytes(values[:4096]), np.uint8).reshape(64, 64).astype(np.float32)
