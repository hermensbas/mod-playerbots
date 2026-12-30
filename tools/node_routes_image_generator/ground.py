"""The ground under the nodes, put together from the pictures of the minimap in the game client.

There are two kinds: the land, in square tiles, and the rooms of buildings. All places are in yards: x goes to the east,
and y to the south."""
import functools
import io
import math
import re
import struct
from dataclasses import dataclass

from PIL import Image, ImageChops, ImageEnhance

from client import open_client, read_chunks, read_name
from layout import CONTINENTS, find_place
from model import draw_model

LAND_FOLDERS = {0: 'Azeroth', 1: 'Kalimdor', 530: 'Expansion01', 571: 'Northrend'}
TILE = 1600 / 3  # yards of a tile of the land
TILE_PIXELS = 256
MIDDLE = 32  # the tile in the middle of a map
BLOCK = 4  # tiles in a row that make one image of a continent, so that a browser only loads what you see
BORDER = 2.5  # tiles of land around each node of a continent

ROOM_TILE = 128  # yards of a tile of a room
ROOM_PIXELS = 2  # for each yard of a room
WIDEST = 4000  # pixels of the ground of a dungeon
SHIP_WIDTH = 2000  # pixels of the ground of an airship
ABOVE = 5  # yards. A room so far above all nodes and ways has nobody in it, and hides the floor
# This building is only the roof of the cave above Ahn'kahet. It hangs around the place, and hides the floor too.
ROOFS = (r'wmo\dungeon\azjol_lowercity\azjol_lowercityroof',)

# The colours of places without land: the sea, the space around Outland, and what was never drawn.
EMPTY = ((0, 29, 40), (29, 57, 90), (0, 0, 0), (32, 36, 56), (66, 66, 66), (240, 242, 240), (229, 138, 117))
HOLE = (48, 0, 0)  # a hole in the land, under a building
LAND_LIGHT, ROOM_LIGHT = 1.15, 1.5  # the pictures of the game are dark, most of all the rooms
QUALITY = 60  # how exact the images are, from 0 to 100


@dataclass
class Piece:
    """An image of the ground, and its place on the map."""
    left: float
    top: float
    width: float
    height: float
    webp: bytes


@dataclass
class RoomTile:
    """A picture of a room, or a part of it."""
    height: float  # the middle between the floor and the ceiling
    file: str
    x: float  # the place of the building
    y: float
    turn: float  # how far the building is turned
    left: float  # the lower left corner of the picture, from the middle of the building
    bottom: float


def make_piece(image, left, top, width, height):
    """Make the image small enough for the SVG file, with its place on the map."""
    data = io.BytesIO()
    image.save(data, 'WEBP', quality=QUALITY)
    return Piece(left, top, width, height, data.getvalue())


def draw_ground(client_folder, map_id, folder, places, view, highest):
    """The ground of one map. This runs in its own process, so it only gets what it needs."""
    client = open_client(client_folder)
    if map_id in CONTINENTS:
        return list(draw_continent(client, map_id, places))
    if not folder:
        return []

    left, top, width, height = view
    if folder.endswith('.wmo'):
        image = draw_model(client, folder, view, SHIP_WIDTH)
    else:
        image = draw_dungeon(client, folder, view, highest)
    return [make_piece(image, left, top, width, height)] if image.getbbox() else []


# ---- The names of the pictures ----

@functools.cache
def read_names(client):
    """The names of all pictures of the minimap, and the file of each one."""
    lines = client.read('textures\\Minimap\\md5translate.trs').decode('latin-1').splitlines()
    return dict(line.lower().split('\t') for line in lines if '\t' in line)


@functools.cache
def read_room_names(client):
    """The pictures of the rooms of each building: the number of the room, the column, the row, and the file."""
    buildings = {}
    for name, file in read_names(client).items():
        room = re.fullmatch(r'(wmo\\.+)_(\d+)_(\d+)_(\d+)\.blp', name)
        if room:
            buildings.setdefault(room[1], []).append((int(room[2]), int(room[3]), int(room[4]), file))
    return buildings


def read_picture(client, file):
    """One picture of the minimap."""
    return Image.open(io.BytesIO(client.read(f'textures\\Minimap\\{file}')))


# ---- The land ----

def read_land(client, folder):
    """The tiles of the land of a map: the left, the top, and the file."""
    for name, file in read_names(client).items():
        tile = re.fullmatch(r'(.+)\\map(\d+)_(\d+)\.blp', name)
        if tile and tile[1] == folder.lower():
            yield (int(tile[2]) - MIDDLE) * TILE, (int(tile[3]) - MIDDLE) * TILE, file


def read_tile(client, file):
    """One tile of the land, or None when there is nothing on it. Places without land are transparent."""
    tile = read_picture(client, file).convert('RGB')
    size = tile.width * tile.height
    colors = tile.getcolors(size)
    count, most = max(colors)

    # The sea can have the colour of something else. So it must be the colour of a large part of the tile.
    nothing = []
    if count > 0.3 * size and any(max(abs(a - b) for a, b in zip(most, empty)) < 4 for empty in EMPTY):
        nothing.append(most)
    if any(color == HOLE and count > 0.03 * size for count, color in colors):
        nothing.append(HOLE)

    land = Image.new('L', tile.size, 255)
    for color in nothing:
        difference = ImageChops.difference(tile, Image.new('RGB', tile.size, color)).convert('L')
        land = ImageChops.darker(land, difference.point(lambda value: 255 if value > 5 else 0))
    if not land.getbbox():
        return None

    tile = ImageEnhance.Brightness(tile).enhance(LAND_LIGHT)
    tile.putalpha(land)
    return tile.resize((TILE_PIXELS, TILE_PIXELS))


def draw_continent(client, map_id, places):
    """The land around these places, in blocks of some tiles."""
    # Many nodes are on the same tile: look only one time.
    corners = {(round(x / TILE) * TILE, round(y / TILE) * TILE) for x, y in places}
    blocks = {}
    for land_id, folder in LAND_FOLDERS.items():
        for left, top, file in read_land(client, folder):
            # A tile of Outland can belong to another continent. Its middle decides.
            shown_on, x, y = find_place(land_id, -top - TILE / 2, -left - TILE / 2)
            left, top = x - TILE / 2, y - TILE / 2
            if shown_on != map_id or not any(abs(x - left) < BORDER * TILE and abs(y - top) < BORDER * TILE
                                             for x, y in corners):
                continue

            tile = read_tile(client, file)
            if tile:
                # A quarter more: a calculated place is a very little next to the edge of a tile, or in its middle.
                column, row = (math.floor(place / TILE + 0.25) // BLOCK for place in (left, top))
                # A zone of Outland comes on top, and does not fit in the same rows.
                blocks.setdefault((land_id != map_id, column, row), []).append((left, top, tile))
    for _, tiles in sorted(blocks.items(), key=lambda block: block[0]):
        yield join_tiles(tiles)


def join_tiles(tiles):
    """One image of some tiles next to each other."""
    west, north = min(left for left, _, _ in tiles), min(top for _, top, _ in tiles)
    places = [(round((left - west) / TILE), round((top - north) / TILE), tile) for left, top, tile in tiles]
    columns, rows = max(column for column, _, _ in places) + 1, max(row for _, row, _ in places) + 1
    image = Image.new('RGBA', (columns * TILE_PIXELS, rows * TILE_PIXELS))
    for column, row, tile in places:
        image.paste(tile, (column * TILE_PIXELS, row * TILE_PIXELS))
    # Two yards more, or thin lines show between the images.
    return make_piece(image, west, north, columns * TILE + 2, rows * TILE + 2)


# ---- The rooms ----

def read_buildings(client, folder):
    """The buildings on a map: the file, x, y, the height, and how far it is turned. A dungeon is often one building."""
    path = f'World\\Maps\\{folder}\\{folder}'
    overview = read_chunks(client.read(f'{path}.wdt'))
    # The overview says which of the 64 by 64 pieces of land there are. Each one has its own list of buildings.
    lands = [i for i in range(64 * 64) if overview['MAIN'][i * 8] & 1]
    files = [overview, *(read_chunks(client.read(f'{path}_{i % 64}_{i // 64}.adt')) for i in lands)]

    buildings = {}  # by number: a building on the edge of two pieces is in both lists
    for chunks in files:
        names = chunks.get('MWMO', b'')
        starts = [start for start, in struct.iter_unpack('<I', chunks.get('MWID', b''))] or [0]
        for index, number, x, height, y, _, turn, *_ in struct.iter_unpack('<2I6f24x4H', chunks.get('MODF', b'')):
            # The files count from the corner of the map. A map that is only one building says 0: that is the middle.
            place = (x - MIDDLE * TILE, y - MIDDLE * TILE) if x or y else (0, 0)
            buildings[number] = read_name(names, starts[index]), *place, height, math.radians(turn)
    return buildings.values()


def read_rooms(client, folder, highest):
    """The pictures of all rooms on a map where somebody can be, the lowest first."""
    tiles = []
    for name, x, y, height, turn in read_buildings(client, folder):
        building = re.sub(r'^world\\|\.wmo$', '', name.lower())
        pictures = read_room_names(client).get(building)
        if not pictures or building in ROOFS:
            continue

        # Of each room: the flags, the lowest x, y and z, the highest x, y and z, and its name.
        rooms = list(struct.iter_unpack('<I6fi', read_chunks(client.read(name))['MOGI']))
        for number, column, row, file in pictures:
            if number >= len(rooms):
                continue
            _, left, bottom, floor, _, _, ceiling, _ = rooms[number]
            if height + floor <= highest + ABOVE:
                tiles.append(RoomTile(height + (floor + ceiling) / 2, file, x, y, turn, left + column * ROOM_TILE,
                                      bottom + row * ROOM_TILE))
    return sorted(tiles, key=lambda tile: (tile.height, tile.file))


def draw_dungeon(client, folder, view, highest):
    """The land and the rooms in this piece of a map."""
    left, top, width, height = view
    sharpness = min(WIDEST / width, ROOM_PIXELS)  # pixels for each yard. More than the rooms have shows nothing new
    image = Image.new('RGBA', (round(width * sharpness), round(height * sharpness)))

    for x, y, file in read_land(client, folder):
        # Only the tiles that you can see.
        if left - TILE < x < left + width and top - TILE < y < top + height:
            tile = read_tile(client, file)
            if tile:
                paste(image, tile, view, lambda at_x, at_y: ((at_x - x) / TILE * TILE_PIXELS,
                                                             (at_y - y) / TILE * TILE_PIXELS))
    for room in read_rooms(client, folder, highest):
        picture = read_picture(client, room.file).convert('RGBA')
        if picture.getbbox():
            paste(image, lighten(picture), view, functools.partial(find_in_room, room, picture.height))
    return image


def lighten(picture):
    """The same picture of a room with more light. The transparent places stay as they are."""
    shape = picture.getchannel('A')
    picture = ImageEnhance.Brightness(picture).enhance(ROOM_LIGHT)
    picture.putalpha(shape)
    return picture


def find_in_room(room, height, x, y):
    """The pixel of the picture of a room that shows this place on the map."""
    # Turn the place back to how the building was made. The core does the same in ModelInstance.
    sine, cosine = math.sin(room.turn), math.cos(room.turn)
    x_in = sine * (x - room.x) + cosine * (y - room.y)
    y_in = cosine * (x - room.x) - sine * (y - room.y)
    # The picture starts at the lower left corner, and its rows go down.
    return (x_in - room.left) * ROOM_PIXELS, height - (y_in - room.bottom) * ROOM_PIXELS


def paste(image, part, view, to_part):
    """Draw a part on the image of this view. to_part gives the pixel of the part for a place on the map."""
    left, top, width, _ = view
    yard = image.width / width  # pixels

    # From a pixel of the image to a pixel of the part is always: (a * x + b * y + x0, d * x + e * y + y0).
    (x0, y0), (x1, y1), (x2, y2) = to_part(left, top), to_part(left + 1, top), to_part(left, top + 1)
    a, b, d, e = (x1 - x0) / yard, (x2 - x0) / yard, (y1 - y0) / yard, (y2 - y0) / yard

    # The other way around for the four corners: only the piece of the image between them is calculated.
    size = a * e - b * d
    corners = [((e * (x - x0) - b * (y - y0)) / size, (a * (y - y0) - d * (x - x0)) / size)
               for x in (0, part.width) for y in (0, part.height)]
    low_x, low_y = (max(0, math.floor(min(corner[i] for corner in corners))) for i in (0, 1))
    high_x, high_y = (min(image.size[i], math.ceil(max(corner[i] for corner in corners))) for i in (0, 1))
    if low_x >= high_x or low_y >= high_y:
        return

    piece = part.transform((high_x - low_x, high_y - low_y), Image.Transform.AFFINE,
                           (a, b, x0 + a * low_x + b * low_y, d, e, y0 + d * low_x + e * low_y),
                           Image.Resampling.BILINEAR)
    image.alpha_composite(piece, (low_x, low_y))
