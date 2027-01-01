"""Where everything comes in a picture. In a picture x goes to the right (east), and y goes down (south)."""
import math
from dataclasses import dataclass, field, replace

from nodes import LinkType

CONTINENTS = {0: 'Eastern Kingdoms', 1: 'Kalimdor', 530: 'Outland', 571: 'Northrend'}
COLUMNS = ((1,), (571, 530), (0,))  # the world map from left to right, and each column from top to bottom
# The zones of the blood elves and the draenei are on the map of Outland. The world map of the game draws them somewhere
# else (WorldMapTransforms.dbc): map, lowest and highest x, lowest and highest y, the other map, and how far they move.
MOVED_ZONES = ((530, 4800, 16000, -10133, -2667, 0, -2400, 2400),
               (530, -6933, 533, -16000, -8000, 1, 10133, 17600))

MARGIN = 1600  # yards around the nodes of a continent, for its land
GAP = 1000  # yards between two continents
CONTINENT_TITLE = 1000  # yards above a continent, for its name

FRAME = 2800, 2000  # the width and the height of the frame of a dungeon
FRAME_TITLE = 220  # the part of that height for its name
FILLED = 0.85  # how much of its frame a dungeon fills
SMALLEST = 150  # yards. A smaller place, such as an arena, shows more of what is around it
SHIP = 100  # yards from the middle of an airship to its ends

LONG = 500  # A shorter lift or portal gets no line in the picture: the rings are enough


@dataclass
class Map:
    """A continent, or a dungeon, raid or battleground. All places on it are in yards."""
    id: int
    name: str
    zone: str = ''  # where the entrance is
    client: str = ''  # its folder in the game client, or the file of an airship
    title: int = FRAME_TITLE  # the room for its name
    nodes: list = field(default_factory=list)
    places: list = field(default_factory=list)  # one for each node
    ways: list = field(default_factory=list)  # the places along each link on foot
    pieces: list = field(default_factory=list)  # of a continent: each piece of a way, with its GroundKind
    highest: float = -math.inf  # the highest place where a bot can stand
    borders: list = field(default_factory=list)  # the places along each line between two zones
    zones: list = field(default_factory=list)  # the name, the place and the width
    # Its place in the picture:
    frame: tuple = ()  # left, top, width and height
    move: tuple = (0, 0)
    scale: float = 1

    @property
    def is_ship(self):
        """An airship is a map of its own, but it has a model and no land."""
        return self.client.endswith('.wmo')

    def bounds(self):
        """The lowest and the highest x, and the lowest and the highest y, of all nodes and ways."""
        if self.is_ship:
            return -SHIP, SHIP, -SHIP, SHIP
        xs, ys = zip(*self.places, *(place for way in self.ways for place in way))
        return min(xs), max(xs), min(ys), max(ys)

    def find(self, x, y):
        """A place on this map in the picture."""
        return round(x * self.scale + self.move[0], 1), round(y * self.scale + self.move[1], 1)

    def view(self):
        """The piece of the map that you see in the frame, under the title: left, top, width and height in yards."""
        x, y, width, height = self.frame
        return ((x - self.move[0]) / self.scale, (y + self.title - self.move[1]) / self.scale,
                width / self.scale, (height - self.title) / self.scale)


@dataclass
class Ride:
    """A long lift, ship, zeppelin or portal, with its ends in the picture."""
    name: str
    is_portal: bool
    start: tuple
    end: tuple


def find_place(map_id, x, y):
    """From a place in the game to the map that shows it, and the place on that map."""
    for old_map, low_x, high_x, low_y, high_y, new_map, move_x, move_y in MOVED_ZONES:
        if map_id == old_map and low_x <= x <= high_x and low_y <= y <= high_y:
            map_id, x, y = new_map, x + move_x, y + move_y
            break
    # In the game x is north and y is west.
    return map_id, -y, -x


def add_nodes(maps, nodes):
    """Give each map its nodes and the ways on foot between them."""
    for node in nodes:
        map_id, x, y = find_place(node.map, node.x, node.y)
        # The server of an owner can have a map that the game does not have.
        area = maps.setdefault(map_id, Map(map_id, f'Map {map_id}'))
        area.nodes.append(node)
        area.places.append((x, y))
        area.highest = max(area.highest, node.z)
        for link in node.links:
            if link.type == LinkType.WALK and link.points:
                area.ways.append([find_place(*point[:3])[1:] for point in link.points])
                area.highest = max(area.highest, *(z for _, _, _, z in link.points))


def arrange_continents(continents):
    """Give each continent its frame on the world map. Returns the width and the height of all of them together. One
    without nodes has no frame."""
    def height_of(area):
        """The height that the frame of this continent needs."""
        _, _, top, bottom = area.bounds()
        return bottom - top + 2 * MARGIN + area.title

    columns = [[continents[map_id] for map_id in column if map_id in continents] for column in COLUMNS]
    columns = [column for column in columns if column]
    if not columns:
        return 0, 0
    heights = [sum(map(height_of, column)) + GAP * (len(column) - 1) for column in columns]
    x = 0
    for column, column_height in zip(columns, heights):
        width = max(right - left for left, right, _, _ in map(Map.bounds, column)) + 2 * MARGIN
        # All columns get the height of the highest one: the frames of the others grow.
        room = (max(heights) - column_height) / len(column)
        y = 0
        for area in column:
            height = height_of(area) + room
            area.frame = x, y, width, height
            put_in_middle(area)
            y += height + GAP
        x += width + GAP
    return x - GAP, max(heights)


def take_page(area):
    """A copy of a continent for a picture of its own, with the same frame as on the world map."""
    page = replace(area, frame=(0, 0, *area.frame[2:]))
    put_in_middle(page)
    return page


def fill_frame(area):
    """Give a dungeon its frame, and draw it as large as fits in it."""
    width, height = FRAME
    left, right, top, bottom = area.bounds()
    area.frame = 0, 0, width, height
    area.scale = FILLED * min(width / max(right - left, SMALLEST), (height - area.title) / max(bottom - top, SMALLEST))
    put_in_middle(area)


def put_in_middle(area):
    """Move a map to the middle of its frame, under the title."""
    x, y, width, height = area.frame
    left, right, top, bottom = area.bounds()
    area.move = (x + width / 2 - (left + right) / 2 * area.scale,
                 y + area.title + (height - area.title) / 2 - (top + bottom) / 2 * area.scale)


def find_rides(maps):
    """The long lifts, ships, zeppelins and portals with both ends in the picture."""
    rides = {}
    for node in (node for area in maps.values() for node in area.nodes):
        for link in node.links:
            if link.type not in (LinkType.RIDE, LinkType.PORTAL, LinkType.CLICK_PORTAL):
                continue
            ends = [(maps.get(map_id), x, y) for map_id, x, y in
                    (find_place(end.map, end.x, end.y) for end in (node, link.end))]
            if not all(area for area, _, _ in ends):
                continue

            start, end = (area.find(x, y) for area, x, y in ends)
            is_portal = link.type != LinkType.RIDE
            if math.dist(start, end) >= LONG:
                # Both directions together are one line.
                rides.setdefault((is_portal, frozenset((start, end))), Ride(node.name.strip(), is_portal, start, end))
    return list(rides.values())
