"""The numbers of `playerbots rndbot nodes`. The same rules as TravelNodeMap::GetReport: change both together."""
import math
import re
from collections import Counter
from dataclasses import dataclass
from pathlib import Path

from ground_kinds import GroundKind, count_percent
from nodes import LinkType

LINKS = {LinkType.WALK: 'On foot', LinkType.FLIGHT: 'Flight routes',
         LinkType.RIDE: 'Lifts, trams, ships and zeppelins',
         LinkType.PORTAL: 'Entrances and exits, such as dungeons and the Dark Portal',
         LinkType.CLICK_PORTAL: 'Portals that you click'}

CONTINENTS = {0: 'Eastern Kingdoms', 1: 'Kalimdor', 530: 'Outland and the starting zones', 571: 'Northrend'}
OTHER_MAPS = 'Dungeons, raids and battlegrounds'

# The generator gives its nodes these names. The first end that fits counts.
KINDS = (('innkeeper', 'Innkeepers'), ('flightMaster', 'Flight masters'), ('spirithealer', 'Spirit healers'),
         ('spiritguide', 'Spirit guides'), (' entrance', 'Entrances'), (' exit', 'Exits'),
         ('entry', 'Entrances of elevators and trams'), ('dock', 'Docks of ships and zeppelins'), ('portal', 'Portals'),
         (' start', 'Starting places'))
ELEVATORS = 'Elevators and trams'
SHIPS = 'Ships and zeppelins'
OTHER_NODES = 'Middles of areas, bosses, teleports'

GROUND_NAMES = {GroundKind.ROAD: 'on a road', GroundKind.OPEN: 'a short cut over open ground',
                GroundKind.WATER: 'over the water', GroundKind.BELOW: 'below the ground'}

NEAR = 5  # yards. Two nodes that are nearer to each other are worth a look


@dataclass
class Table:
    """A list of numbers with a title, as the picture shows it."""
    title: str
    rows: list  # a text, and one or more numbers
    columns: tuple = ()  # the names of the numbers, when there is more than one


def make_report(nodes, continents, log):
    """All tables of the world map."""
    outside = sum(node.map not in CONTINENTS for node in nodes)
    counted = [count_links(nodes), count_maps(nodes), count_kinds(nodes),
               Table('Worth a look', [('Without a link', sum(not node.links for node in nodes)),
                                      (f'With another one within {NEAR} yards', count_near(nodes))])]
    return [Table('Travel nodes', [('On the four continents (in this picture)', len(nodes) - outside),
                                   ('In dungeons, raids and battlegrounds', outside), *count_nodes(nodes).rows]),
            *count_ground(continents), *counted[:-1], *read_places(log, nodes, counted), counted[-1]]


def report_continent(area):
    """The tables for the picture of one continent."""
    return [count_nodes(area.nodes), *count_ground([area]), count_links(area.nodes), count_kinds(area.nodes)]


def count_ground(continents):
    """Where the ways on foot go."""
    if not any(area.pieces for area in continents):
        return []
    return [Table('The ways on foot, in %', [(GROUND_NAMES[kind].capitalize(), number)
                                             for kind, number in count_percent(continents).items()])]


def count_nodes(nodes):
    """How many of these nodes the generator made, and how many somebody added."""
    manual = sum(node.is_manual for node in nodes)
    return Table('Travel nodes', [('Total', len(nodes)), ('Of these, generated', len(nodes) - manual),
                                  ('Of these, manual', manual)])


def count_links(nodes):
    """The links that start at these nodes. Each direction counts as one."""
    counts = Counter(link.type for node in nodes for link in node.links)
    return Table('Links', [(name, counts[kind]) for kind, name in LINKS.items()] + [('Total', sum(counts.values()))])


def count_maps(nodes):
    """How many nodes and links each continent has. The starting zones of Outland's map stay with Outland here."""
    counts = {name: [0, 0] for name in (*CONTINENTS.values(), OTHER_MAPS)}
    for node in nodes:
        count = counts[CONTINENTS.get(node.map, OTHER_MAPS)]
        count[0] += 1
        count[1] += len(node.links)
    return Table('Where they are', [(name, *count) for name, count in counts.items()], ('Nodes', 'Links'))


def count_kinds(nodes):
    """What the nodes are: innkeepers, entrances, docks and so on."""
    ships = find_ships(nodes)

    def find_kind(node):
        """The kind of one node, by its links and by its name."""
        # The stop of a lift or ship has the name of the ride. So its links count, and not its name.
        ride = next((link.ride for link in node.links if link.type == LinkType.RIDE and link.ride), None)
        if ride:
            return SHIPS if ride in ships else ELEVATORS
        return next((kind for end, kind in KINDS if node.name.endswith(end)), OTHER_NODES)

    counts = Counter(map(find_kind, nodes))
    return Table('Kinds of nodes', [(kind, counts[kind])
                                    for kind in (*(kind for _, kind in KINDS), ELEVATORS, SHIPS, OTHER_NODES)])


def find_ships(nodes):
    """The numbers of the rides that are a ship or zeppelin. The server asks the game data, but the nodes show it too:
    a ship has a dock at one of its stops, and a lift an entrance."""
    names, lifts, docked = {}, set(), set()
    for node in nodes:
        links = [link for link in node.links if link.type == LinkType.RIDE]
        rides = {link.ride for link in links if link.ride}
        steps = [link.end.name for link in links if not link.ride]
        names.update(dict.fromkeys(rides, node.name))
        if any(name.endswith('dock') for name in steps):
            docked |= rides
        if any(name.endswith('entry') for name in steps):
            lifts |= rides
    # A few have none of the two. In the game only lifts have such a technical name.
    unknown = {ride for ride, name in names.items() if not name.startswith('Doodad')} - lifts
    return docked | unknown


def count_near(nodes):
    """How many nodes have another one very near."""
    maps = {}
    for node in nodes:
        maps.setdefault(node.map, []).append((node.x, node.y, node.z))
    # A node always finds itself, so there must be two.
    return sum(sum(math.dist(place, other) < NEAR for other in places) > 1
               for places in maps.values() for place in places)


def read_places(log, nodes, counted):
    """The places in the game, and how many have a node. Only a running server knows them, so they come from the last
    `rndbot nodes` in its log. Gives no table when that was about other nodes."""
    if not log:
        return []

    server = read_server_report(log)
    links = sum(len(node.links) for node in nodes)
    if server.get('Travel nodes', {}).get('Total', [0])[0] != len(nodes) or server['Links']['Total'] != [links]:
        print('Without the places in the game. For those, first type in the console: playerbots rndbot nodes')
        return []

    # This file counts by the same rules as the server. Did somebody change only one of them?
    for table in counted:
        for name, *numbers in table.rows:
            if server.get(table.title, {}).get(name) != numbers:
                print(f'"{table.title}: {name}" is {numbers} here, and {server.get(table.title, {}).get(name)} on the '
                      'server: report.py and TravelNodeMap::GetReport do not count in the same way any more.')
    places = server.get('Places in the game', {})
    return [Table('Places in the game', [(name, *numbers) for name, numbers in places.items()],
                  ('All', 'Node', 'Way to it'))]


def read_server_report(log):
    """The numbers of the last `rndbot nodes` in this log: by the title of their table, and then by their name."""
    tables, rows = {}, None
    if not Path(log).exists():
        return tables
    # A log can have millions of lines, so it never comes into the memory as a whole.
    with open(log, encoding='utf-8', errors='replace') as lines:
        for line in lines:
            text = re.sub(r'^\d+-\d+-\d+ \d+:\d+:\d+ ', '', line.rstrip())
            if text == 'Travel nodes:':
                tables = {}
            title = re.fullmatch(r'(Travel nodes|Links|Where they are|Kinds of nodes|Places in the game|Worth a look)'
                                 r'\b.*:', text)
            number = re.fullmatch(r'    (.+?): (\d.*)', text)
            if title:
                rows = tables.setdefault(title[1], {})
            elif number and rows is not None:
                rows[number[1]] = [int(value) for value in re.findall(r'\d+', number[2])]
            else:
                rows = None
    return tables
