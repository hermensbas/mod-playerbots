"""The numbers of `playerbots rndbot nodes`. The same rules as TravelNodeMap::GetReport: change both together."""
import math
import os
import re
from collections import Counter
from dataclasses import dataclass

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

NEAR = 5  # yards. Two nodes that are nearer to each other are worth a look


@dataclass
class Table:
    """A list of numbers with a title, as the picture shows it."""
    title: str
    rows: list  # a text, and one or more numbers
    columns: tuple = ()  # the names of the numbers, when there is more than one


def make_report(nodes, log):
    """All tables of the world map."""
    outside = sum(node.map not in CONTINENTS for node in nodes)
    return [Table('Travel nodes', [('On the four continents (in this picture)', len(nodes) - outside),
                                   ('In dungeons, raids and battlegrounds', outside), *count_nodes(nodes).rows]),
            count_links(nodes), count_maps(nodes), count_kinds(nodes), *read_places(log, nodes),
            Table('Worth a look', [('Without a link', sum(not node.links for node in nodes)),
                                   (f'With another one within {NEAR} yards', count_near(nodes))])]


def count_nodes(nodes):
    """How many of these nodes the generator made, and how many somebody added."""
    manual = sum(node.is_manual for node in nodes)
    return Table('Travel nodes', [('Total', len(nodes)), ('Of these, generated', len(nodes) - manual),
                                  ('Of these, manual', manual)])


def count_links(nodes):
    """The links that start at these nodes. Each direction counts as one."""
    counts = Counter(link.type for node in nodes for link in node.links)
    return Table('Links', [(name, counts[kind]) for kind, name in LINKS.items()] + [('Total', counts.total())])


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


def read_places(log, nodes):
    """The places in the game, and how many have a node. Only a running server knows them, so they come from the last
    `rndbot nodes` in its log. Gives no table when that was about other nodes."""
    if not log:
        return []

    text = ''
    if os.path.exists(log):
        with open(log, encoding='utf-8', errors='replace') as lines:
            text = lines.read()
    report = text.rpartition('On the four continents:')[2]
    totals = [int(total) for total in re.findall(r'    Total: (\d+)', report)[:2]]
    if totals != [len(nodes), sum(len(node.links) for node in nodes)]:
        print('Without the places in the game. For those, first type in the console: playerbots rndbot nodes')
        return []

    rows = re.findall(r'    ([^:\n]+): (\d+), node (\d+), link (\d+)$', report, re.M)
    return [Table('Places in the game', [(name.strip(), *map(int, numbers)) for name, *numbers in rows],
                  ('All', 'Node', 'Way to it'))]
