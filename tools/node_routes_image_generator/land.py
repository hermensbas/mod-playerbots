"""How high the land is at a place, and the water on it, from the map files of the game client."""
import functools
import struct

from client import open_client

MIDDLE = 32  # the tile in the middle of a map
TILE = 1600 / 3  # yards
PIECE = TILE / 16
SQUARE = PIECE / 8


class Land:
    """The land of one continent. It reads a tile when somebody asks for a place on it."""

    def __init__(self, client, folder):
        self._client, self._folder = client, folder

    def measure(self, x, y):
        """The height of the land and of the water, in the numbers of the game. None where there is none."""
        # In the game x is north and y is west, and the first tile is in the north-west.
        tile = self._read_tile(int(MIDDLE - y / TILE), int(MIDDLE - x / TILE))
        piece = tile.get((int((MIDDLE - y / TILE) % 1 * 16), int((MIDDLE - x / TILE) % 1 * 16))) if tile else None
        if not piece:
            return None, None

        north, west, heights, holes, water = piece
        down, right = (min(max(value / SQUARE, 0), 7.999) for value in (north - x, west - y))
        row, column = int(down), int(right)
        is_hole = holes >> (row // 2 * 4 + column // 2) & 1
        return None if is_hole else find_height(heights, row, column, down - row, right - column), water[row][column]

    @functools.lru_cache(maxsize=64)
    def _read_tile(self, column, row):
        """The 256 pieces of a tile, or None when there is no land."""
        data = open_client(self._client).read(f'World\\Maps\\{self._folder}\\{self._folder}_{column}_{row}.adt')
        if not data:
            return None
        starts, water, position = [], None, 0
        while position + 8 <= len(data):
            name, size = struct.unpack_from('<4sI', data, position)
            if name == b'KNCM':
                starts.append(position)
            elif name == b'O2HM':
                water = position + 8
            position += 8 + size
        return {(i % 16, i // 16): read_piece(data, start, water, i) for i, start in enumerate(starts)}


def read_piece(data, start, water, number):
    """Where a piece of 33 yards begins, its heights, its holes, and the water on each of its 8 x 8 squares."""
    offset, = struct.unpack_from('<I', data, start + 8 + 20)
    holes, = struct.unpack_from('<H', data, start + 8 + 60)
    north, west, base = struct.unpack_from('<3f', data, start + 8 + 0x68)
    heights = [base + height for height in struct.unpack_from('<145f', data, start + offset + 8)]
    return north, west, heights, holes, read_water(data, water, number)


def read_water(data, start, number):
    """The surface of the water on each square of a piece, or None."""
    squares = [[None] * 8 for _ in range(8)]
    if start is None:
        return squares
    first, count = struct.unpack_from('<2I', data, start + 12 * number)
    for i in range(count):
        highest, left, top, width, height, mask = struct.unpack_from('<8xf4BI', data, start + first + 24 * i)
        for j in range(width * height):
            # Without a mask there is water on all of it.
            if not mask or data[start + mask + j // 8] >> j % 8 & 1:
                squares[top + j // width][left + j % width] = highest
    return squares


def find_height(heights, row, column, down, right):
    """The height on a square, from its four corners and the point in the middle: four triangles."""
    corner = 17 * row + column
    middle = heights[corner + 9]
    north_west, north_east, south_west, south_east = (heights[corner + i] for i in (0, 1, 17, 18))
    if down <= right and down <= 1 - right:
        return north_west * (1 - down - right) + north_east * (right - down) + middle * 2 * down
    if right < down and right <= 1 - down:
        return north_west * (1 - down - right) + south_west * (down - right) + middle * 2 * right
    if down > right:
        return south_west * (down - right) + south_east * (down + right - 1) + middle * 2 * (1 - down)
    return north_east * (right - down) + south_east * (down + right - 1) + middle * 2 * (1 - right)
