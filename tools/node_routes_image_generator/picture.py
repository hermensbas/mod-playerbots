"""Makes a picture: the numbers on the left, and one or more maps on the right. svg.py and paint.py draw it."""
import math

from ground_kinds import GroundKind, count_percent
from layout import find_rides
from report import GROUND_NAMES
from shapes import Box, Dots, Ground, Lines, Picture, Style, Text

TOLERANCE = 0.5  # yards. A point of a way that is nearer than this to a straight line is left out

BACKGROUND = '#202024'
SEAS = {'Eastern Kingdoms': '#00212e', 'Kalimdor': '#00212e', 'Northrend': '#214268'}  # the others are black
YELLOW, RED, GREEN, ORANGE, PINK, WHITE = '#ffc928', '#ff2a2a', '#3cff6e', '#ff9600', '#ff6eff', '#ffffff'
PURPLE, BLUE, DARK = '#ff8cf0', '#35b4ff', '#101010'

BORDER = Style('border', WHITE, 1.5, (7, 5))
WALK = Style('walk', YELLOW, 1.3)
PORTAL_LINE, RIDE_LINE = Style('portal_line', PINK, 2.5, hover=7), Style('ride_line', ORANGE, 2.5, hover=7)
# A stop or a portal has a ring: a large dot, with a dark one and the node on it.
PORTAL_RING, RIDE_RING, INSIDE = Style('portal', PINK, 13), Style('ride', ORANGE, 10), Style('inside', BACKGROUND, 7)
GENERATED, MANUAL = Style('generated', WHITE, 5), Style('manual', GREEN, 5)

# A road is a line, and all other ground is dots. What comes later is on top.
GROUND_COLORS = {GroundKind.OPEN: RED, GroundKind.WATER: BLUE, GroundKind.BELOW: PURPLE, GroundKind.ROAD: YELLOW}
DOTS = 0.1, 5
# A dark edge, so that the ways are clear on the bright snow too.
EDGE, EDGE_OF_DOTS = Style('edge', DARK, 4), Style('edge_of_dots', DARK, 4, DOTS)
# For the line below the name of a continent.
SHORT_NAMES = {GroundKind.ROAD: 'road', GroundKind.OPEN: 'short cut', GroundKind.WATER: 'water',
               GroundKind.BELOW: 'below the ground'}

# The text, in sizes of a letter.
LINE = 1.45  # from one line to the next one
COLUMN = 34  # the width of all numbers
NUMBER = 5  # the width of one number
WIDEST_COLUMN = 0.7  # of the width of the maps
FIELD = 1000  # yards. The browser only draws the fields that you see, so zooming stays fast

LARGEST_ZONE = 420  # yards. The name of a zone is not larger
BEND = 12  # steps in the bend of a ride


def make_picture(title, areas, size, grounds, tables):
    """areas are the maps by number, with their frames. grounds are the images of each of them."""
    rides = find_rides(areas)
    colors = list_colors(list(areas.values()), rides)

    # The numbers are as high as the maps. When there are few of them, or for a narrow map, the text stays smaller.
    width, height = size
    lines_of_text = sum(len(table.rows) + 2 for table in tables) + len(colors) + 1
    letter = min(height / lines_of_text / LINE, height / 40, width * WIDEST_COLUMN / COLUMN)
    column, side = COLUMN * letter, 2 * letter
    picture = Picture(title, BACKGROUND, [round(number) for number in (-column - 2 * side, -side,
                                                                       column + width + 3 * side, height + 2 * side)])
    # What comes later is on top.
    for map_id, area in areas.items():
        picture.shapes += make_map(area, grounds[map_id])
    picture.shapes += map(make_ride, rides)
    for area in areas.values():
        picture.shapes += make_nodes(area)
    picture.shapes += make_numbers(tables, colors, round(-column - side), column, letter)
    return picture


# ---- The maps ----

def make_map(area, ground):
    """All of a map that is under the rides and the nodes."""
    x, y, width, height = (round(number) for number in area.frame)
    middle, title = x + width // 2, area.title
    numbers = f'{len(area.nodes)} node{"s" * (len(area.nodes) != 1)}, {len(area.ways):,} links on foot'
    if area.pieces:
        numbers += ': ' + ', '.join(f'{number}% {SHORT_NAMES[kind]}' for kind, number in count_percent([area]).items())
    yield Box(x, y, width, height, title * 0.3, SEAS.get(area.name, '#000000'))
    for piece in ground:
        yield Ground(*area.find(piece.left, piece.top), piece.width * area.scale, piece.height * area.scale, piece.webp)
    yield Text(area.name, middle, y + title * 0.65, title * 0.55, 'middle')
    yield Text(f'{area.zone}: {numbers}' if area.zone else numbers, middle, y + title * 0.93, title * 0.25, 'middle')

    for style, lines in ((BORDER, area.borders), (WALK, () if area.pieces else area.ways)):
        for places in lines:
            yield Lines(style, [make_line(area, places)])
    yield from make_ground_kinds(area)
    for zone, x, y, zone_width in area.zones:
        yield Text(zone, *area.find(x, y), min(zone_width / len(zone) * 1.3, LARGEST_ZONE), 'middle')


def make_ground_kinds(area):
    """The ways of a continent, in the colour of the ground below them. All ways in one field are one shape."""
    fields = {kind: {} for kind in GROUND_COLORS}
    for kind, places in area.pieces:
        x, y = places[len(places) // 2]
        fields[kind].setdefault((x // FIELD, y // FIELD), []).append(make_line(area, places))
    for kind in GROUND_COLORS:
        is_road = kind == GroundKind.ROAD
        style = Style(f'ground_{kind.name.lower()}', GROUND_COLORS[kind], 2.5, () if is_road else DOTS)
        for lines in fields[kind].values():
            yield Lines(EDGE if is_road else EDGE_OF_DOTS, lines)
            yield Lines(style, lines)


def make_line(area, places):
    """The places of a line in the picture, without the ones that nobody would miss."""
    return [area.find(*place) for place in simplify(places)]


def simplify(places):
    """The same line with fewer points (Ramer-Douglas-Peucker)."""
    keep = {0, len(places) - 1}
    parts = [(0, len(places) - 1)]
    while parts:
        first, last = parts.pop()
        # Which point is the farthest from a straight line between the ends of this part?
        farthest, distance = None, TOLERANCE
        for i in range(first + 1, last):
            away = measure_to_line(places[i], places[first], places[last])
            if away > distance:
                farthest, distance = i, away
        # Too far: that point stays, and both sides of it get the same question.
        if farthest:
            keep.add(farthest)
            parts += [(first, farthest), (farthest, last)]
    return [places[i] for i in sorted(keep)]


def measure_to_line(place, start, end):
    """How far a place is from the line between two others. Not from an endless line: a way can go past its end and come
    back, and that detour must stay."""
    (x, y), (ax, ay), (bx, by) = place, start, end
    length = (bx - ax) ** 2 + (by - ay) ** 2
    # Which part of the line is the nearest: 0 is its start, and 1 its end.
    part = min(1, max(0, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / length)) if length else 0
    return math.hypot(x - ax - part * (bx - ax), y - ay - part * (by - ay))


def make_ride(ride):
    """A line with a small bend, so that it does not look like a way on foot."""
    (x, y), (end_x, end_y) = ride.start, ride.end
    bend_x, bend_y = (x + end_x) / 2 + (end_y - y) / 8, (y + end_y) / 2 - (end_x - x) / 8
    # A Bezier curve: near its start the start counts the most, and near its end the end.
    parts = [i / BEND for i in range(BEND + 1)]
    line = [((1 - part) ** 2 * x + 2 * (1 - part) * part * bend_x + part ** 2 * end_x,
             (1 - part) ** 2 * y + 2 * (1 - part) * part * bend_y + part ** 2 * end_y) for part in parts]
    return Lines(PORTAL_LINE if ride.is_portal else RIDE_LINE, [line], ride.name)


def make_nodes(area):
    """The dots, and the rings around some of them."""
    nodes = [(node, area.find(*place)) for node, place in zip(area.nodes, area.places)]
    portals = [place for node, place in nodes if node.has_portal]
    rides = [place for node, place in nodes if node.has_ride]
    for style, places in ((PORTAL_RING, portals), (RIDE_RING, rides), (INSIDE, portals + rides)):
        if places:
            yield Dots(style, places)
    # The manual ones on top.
    for node, place in sorted(nodes, key=lambda entry: entry[0].is_manual):
        yield Dots(MANUAL if node.is_manual else GENERATED, [place], node.name)


# ---- The numbers ----

def list_colors(areas, rides):
    """What the colours in this picture mean: the colour, how it looks, and the text."""
    nodes = [node for area in areas for node in area.nodes]
    manual = sum(node.is_manual for node in nodes)
    portals = sum(ride.is_portal for ride in rides)
    colors = [(WHITE, 'dot', len(nodes) - manual, 'generated'), (GREEN, 'dot', manual, 'manual'),
              (ORANGE, 'dot', sum(node.has_ride for node in nodes), 'at a lift or ship'),
              (PINK, 'dot', sum(node.has_portal for node in nodes), 'at a portal or entrance')]
    if any(area.pieces for area in areas):
        colors += [(GROUND_COLORS[kind], 'line' if kind == GroundKind.ROAD else 'dots', f'{number}%',
                    GROUND_NAMES[kind]) for kind, number in count_percent(areas).items()]
    else:
        colors.append((YELLOW, 'line', sum(len(area.ways) for area in areas), 'links on foot'))
    colors += [(ORANGE, 'line', len(rides) - portals, 'ships, zeppelins and lifts'), (PINK, 'line', portals, 'portals'),
               (WHITE, 'line', sum(len(area.borders) for area in areas), 'borders of zones')]
    return [(color, look, f'{count if isinstance(count, str) else format(count, ",")} {text}')
            for color, look, count, text in colors if count and count != '0%']


def make_numbers(tables, colors, left, width, letter):
    """All tables under each other, and then the colours."""
    y = letter
    for table in tables:
        yield from make_table(table, left, y, width, letter)
        y += (len(table.rows) + 2) * LINE * letter
    yield Text('In this picture', left, y, letter, is_bold=True)
    for i, color in enumerate(colors, 1):
        yield from make_color(*color, left, y + i * LINE * letter, letter)


def make_table(table, left, y, width, letter):
    """The title, and then on each line a text on the left and the numbers on the right."""
    def make_columns(texts, y):
        """The numbers of one line, or their names above them. The last one is at the right side."""
        for i, text in enumerate(reversed(texts)):
            yield Text(text, left + width - i * NUMBER * letter, y, letter, 'end')

    yield Text(table.title, left, y, letter, is_bold=True)
    yield from make_columns(table.columns, y)
    for text, *numbers in table.rows:
        y += LINE * letter
        yield Text(text, left, y, letter)
        yield from make_columns([f'{number:,}' for number in numbers], y)


def make_color(color, look, text, left, y, letter):
    """A dot, a short line or some dots in this colour, and what it means."""
    height = y - 0.35 * letter  # the middle of the letters
    middle = left + 0.6 * letter
    # The styles of a legend have the size of the letters, so each picture has its own.
    style = Style(f'legend_{look}_{color[1:]}', color, (0.7 if look == 'dot' else 0.2) * letter,
                  (0.01 * letter, 0.27 * letter) if look == 'dots' else (), is_legend=True)
    yield (Dots(style, [(middle, height)]) if look == 'dot'
           else Lines(style, [[(middle - 0.5 * letter, height), (middle + 0.5 * letter, height)]]))
    yield Text(text, left + 1.7 * letter, y, letter)
