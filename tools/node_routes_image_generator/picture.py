"""Writes a picture as an SVG file: the numbers on the left, and one or more maps on the right."""
import base64
import math
import os
from xml.sax.saxutils import escape

from layout import find_rides

WIDTH = 3600  # of a picture, in pixels, where no script can run
TOLERANCE = 0.5  # yards. A point of a way that is nearer than this to a straight line is left out

BACKGROUND = '#202024'
SEAS = {'Eastern Kingdoms': '#00212e', 'Kalimdor': '#00212e', 'Northrend': '#214268'}  # the others are black
YELLOW, RED, GREEN, ORANGE, PINK, WHITE = '#ffe100', '#ff3c3c', '#00ff00', '#ff9600', '#ff6eff', '#ffffff'

# The text, in sizes of a letter.
LINE = 1.45  # from one line to the next one
COLUMN = 34  # the width of all numbers
NUMBER = 5  # the width of one number
LARGEST_ZONE = 420  # yards. The name of a zone is not larger

# Lines and dots keep their size when you zoom in. A dot is a line without a length and with a round end.
STYLE = f"""
svg {{ font-family: sans-serif }}
path {{ fill: none; stroke-linecap: round; stroke-linejoin: round; vector-effect: non-scaling-stroke }}
text {{ fill: #ebebeb; stroke: #202024; stroke-opacity: 0.7; stroke-width: 0.2em; paint-order: stroke }}
.name {{ text-anchor: middle }}
.border {{ stroke: {WHITE}; stroke-width: 1.5; stroke-dasharray: 7 5 }}
.walk {{ stroke: {GREEN}; stroke-width: 1.3 }}
.long {{ stroke-width: 2.5 }}
.long:hover {{ stroke-width: 7 }}
.portal {{ stroke: {PINK}; stroke-width: 13 }}
.ride {{ stroke: {ORANGE}; stroke-width: 10 }}
.inside {{ stroke: #202024; stroke-width: 7 }}
.generated {{ stroke: {YELLOW}; stroke-width: 5 }}
.manual {{ stroke: {RED}; stroke-width: 5 }}
"""
# The wheel of the mouse zooms, and you drag the picture. Not on GitHub: it allows no scripts.
SCRIPT = """
const svg = document.documentElement, view = svg.viewBox.baseVal;
let last = null;
svg.setAttribute('width', '100%');
svg.setAttribute('height', '100%');
// From a place on the screen to a place in the picture.
const place = e => new DOMPoint(e.clientX, e.clientY).matrixTransform(svg.getScreenCTM().inverse());
svg.addEventListener('wheel', e => {
    e.preventDefault();
    // The place under the mouse stays where it is.
    const at = place(e), zoom = Math.exp(e.deltaY / 500);
    view.x = at.x - (at.x - view.x) * zoom;
    view.y = at.y - (at.y - view.y) * zoom;
    view.width *= zoom;
    view.height *= zoom;
}, {passive: false});
svg.addEventListener('pointerdown', e => { last = place(e); });
svg.addEventListener('pointerup', () => { last = null; });
svg.addEventListener('pointermove', e => {
    if (!last || !e.buttons)
        return;
    const now = place(e);
    view.x += last.x - now.x;
    view.y += last.y - now.y;
});
"""


def write_picture(file, title, areas, size, grounds, tables):
    """areas are the maps by number, with their frames. grounds are the images of each of them."""
    rides = find_rides(areas)
    colors = list_colors(areas.values(), rides)

    # The numbers are as high as the maps. When there are few of them, the text does not get too large.
    width, height = size
    lines_of_text = sum(len(table.rows) + 2 for table in tables) + len(colors) + 1
    letter = min(height / lines_of_text / LINE, height / 40)
    column, side = COLUMN * letter, 2 * letter
    view = [round(number) for number in (-column - 2 * side, -side, column + width + 3 * side, height + 2 * side)]

    lines = [f'<svg xmlns="http://www.w3.org/2000/svg" style="background: {BACKGROUND}" width="{WIDTH}" '
             f'height="{round(WIDTH * view[3] / view[2])}" viewBox="{" ".join(map(str, view))}">',
             f'<title>{escape(title)}</title>', f'<style>{STYLE}</style>']
    # What comes later is on top.
    for map_id, area in areas.items():
        lines += write_map(area, grounds[map_id])
    lines += [write_ride(ride) for ride in rides]
    for area in areas.values():
        lines += write_nodes(area)
    lines += [f'<g transform="translate({round(-column - side)} 0)">', *write_numbers(tables, colors, column, letter),
              '</g>', f'<script><![CDATA[{SCRIPT}]]></script>', '</svg>', '']

    os.makedirs(os.path.dirname(file), exist_ok=True)
    with open(file, 'w', encoding='utf-8', newline='\n') as picture:
        picture.write('\n'.join(lines))


# ---- The maps ----

def write_map(area, ground):
    """All of a map that is under the rides and the nodes."""
    x, y, width, height = (round(number) for number in area.frame)
    middle, title = x + width // 2, area.title
    numbers = f'{len(area.nodes)} node{"s" * (len(area.nodes) != 1)}, {len(area.ways):,} links on foot'
    yield (f'<rect x="{x}" y="{y}" width="{width}" height="{height}" rx="{title * 0.3:.0f}" '
           f'fill="{SEAS.get(area.name, "#000000")}"/>')
    yield from (write_image(area, piece) for piece in ground)
    yield write_text(area.name, middle, y + title * 0.65, title * 0.55, 'class="name"')
    yield write_text(f'{area.zone}: {numbers}' if area.zone else numbers, middle, y + title * 0.93, title * 0.25,
                     'class="name"')

    for kind, lines in (('border', area.borders), ('walk', area.ways)):
        for places in lines:
            yield f'<path class="{kind}" d="{write_line([area.find(*place) for place in simplify(places)])}"/>'
    for zone, x, y, zone_width in area.zones:
        yield write_text(zone, *area.find(x, y), min(zone_width / len(zone) * 1.3, LARGEST_ZONE), 'class="name"')


def write_image(area, piece):
    """A piece of the ground, with the image itself in the text of the SVG file."""
    left, top = area.find(piece.left, piece.top)
    return (f'<image x="{left}" y="{top}" width="{piece.width * area.scale:.1f}" '
            f'height="{piece.height * area.scale:.1f}" preserveAspectRatio="none" '
            f'href="data:image/webp;base64,{base64.b64encode(piece.webp).decode()}"/>')


def write_text(text, x, y, size, more=''):
    """A text at this place. more is for other settings of SVG, such as its class."""
    return f'<text x="{x:.0f}" y="{y:.0f}" font-size="{size:.0f}" {more}>{escape(text)}</text>'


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


def write_line(places):
    """A line through these places: the first one, and then the steps, because small numbers are shorter."""
    steps = [f'{write_number(x - old_x)} {write_number(y - old_y)}'
             for (old_x, old_y), (x, y) in zip(places, places[1:])]
    return 'M{} {}l'.format(*map(write_number, places[0])) + ' '.join(steps).replace(' -', '-')


def write_number(number):
    """A number that is exact to 0.1, as short as possible: 5 and not 5.0."""
    return f'{number:.1f}'.removesuffix('.0')


def write_ride(ride):
    """A line with a small bend, so that it does not look like a way on foot."""
    (x, y), (end_x, end_y) = ride.start, ride.end
    bend_x, bend_y = (x + end_x) / 2 + (end_y - y) / 8, (y + end_y) / 2 - (end_x - x) / 8
    return (f'<path class="long" stroke="{PINK if ride.is_portal else ORANGE}" '
            f'd="M{x} {y}Q{bend_x:.0f} {bend_y:.0f} {end_x} {end_y}"><title>{escape(ride.name)}</title></path>')


def write_nodes(area):
    """The dots. A stop or a portal has a ring: a large dot, with a dark one and the node on it."""
    nodes = [(node, area.find(*place)) for node, place in zip(area.nodes, area.places)]
    portals = [place for node, place in nodes if node.has_portal]
    rides = [place for node, place in nodes if node.has_ride]
    for kind, places in (('portal', portals), ('ride', rides), ('inside', portals + rides)):
        yield f'<path class="{kind}" d="{write_dots(places)}"/>'
    # The manual ones on top.
    for node, place in sorted(nodes, key=lambda entry: entry[0].is_manual):
        kind = 'manual' if node.is_manual else 'generated'
        yield f'<path class="{kind}" d="{write_dots([place])}"><title>{escape(node.name)}</title></path>'


def write_dots(places):
    """One path with a dot at each place: go there, and draw a line without a length."""
    return ''.join('M{} {}h0'.format(*map(write_number, place)) for place in places)


# ---- The numbers ----

def list_colors(areas, rides):
    """What the colours in this picture mean: the colour, if it is a dot, how many there are, and the text."""
    nodes = [node for area in areas for node in area.nodes]
    manual = sum(node.is_manual for node in nodes)
    portals = sum(ride.is_portal for ride in rides)
    colors = [(YELLOW, True, len(nodes) - manual, 'generated'), (RED, True, manual, 'manual'),
              (ORANGE, True, sum(node.has_ride for node in nodes), 'at a lift or ship'),
              (PINK, True, sum(node.has_portal for node in nodes), 'at a portal or entrance'),
              (GREEN, False, sum(len(area.ways) for area in areas), 'links on foot'),
              (ORANGE, False, len(rides) - portals, 'ships, zeppelins and lifts'), (PINK, False, portals, 'portals'),
              (WHITE, False, sum(len(area.borders) for area in areas), 'borders of zones')]
    return [color for color in colors if color[2]]


def write_numbers(tables, colors, width, letter):
    """All tables under each other, and then the colours."""
    y = letter
    for table in tables:
        yield from write_table(table, y, width, letter)
        y += (len(table.rows) + 2) * LINE * letter
    yield write_text('In this picture', 0, y, letter, 'font-weight="bold"')
    for i, color in enumerate(colors, 1):
        yield from write_color(*color, y + i * LINE * letter, letter)


def write_table(table, y, width, letter):
    """The title, and then on each line a text on the left and the numbers on the right."""
    def write_columns(texts, y):
        """The numbers of one line, or their names above them. The last one is at the right side."""
        for i, text in enumerate(reversed(texts)):
            yield write_text(text, width - i * NUMBER * letter, y, letter, 'text-anchor="end"')

    yield write_text(table.title, 0, y, letter, 'font-weight="bold"')
    yield from write_columns(table.columns, y)
    for text, *numbers in table.rows:
        y += LINE * letter
        yield write_text(text, 0, y, letter)
        yield from write_columns([f'{number:,}' for number in numbers], y)


def write_color(color, is_dot, count, text, y, letter):
    """A dot or a short line in this colour, and what it means."""
    half, thick = (0, 0.7) if is_dot else (0.5, 0.2)  # a dot is a line without a length
    height = y - 0.35 * letter  # the middle of the letters
    yield (f'<line x1="{(0.6 - half) * letter:.0f}" x2="{(0.6 + half) * letter:.0f}" y1="{height:.0f}" '
           f'y2="{height:.0f}" stroke="{color}" stroke-width="{thick * letter:.0f}" stroke-linecap="round"/>')
    yield write_text(f'{count:,} {text}', 1.7 * letter, y, letter)
