"""The travel nodes and their links, from the database of the server."""
import os
import re
import subprocess
from dataclasses import dataclass, field
from enum import IntEnum

LOGIN = re.compile(r'^\s*PlayerbotsDatabaseInfo\s*=\s*"([^"]*)"', re.M)


class LinkType(IntEnum):
    """The same numbers as TravelNodePathType in TravelNode.h."""
    WALK = 1
    PORTAL = 2  # you walk into it: the entrance of a dungeon, or the Dark Portal
    RIDE = 3
    FLIGHT = 4
    CLICK_PORTAL = 6


@dataclass
class Link:
    """The way from one node to another one, in one direction."""
    type: int
    end: 'Node'
    ride: int  # the number of the lift or ship. 0: the step from the ground to its stop
    points: list = field(default_factory=list)  # only on foot: the map, x, y and z of each step


@dataclass
class Node:
    """A place where bots change direction on a long journey. The numbers are as in the game: x is north, y is west."""
    name: str
    map: int
    x: float
    y: float
    z: float
    is_manual: bool
    links: list = field(default_factory=list)  # the ones that start here

    @property
    def has_ride(self):
        """Is this a stop of a lift, tram, ship or zeppelin?"""
        return any(link.type == LinkType.RIDE and link.ride for link in self.links)

    @property
    def has_portal(self):
        """Does a portal, or the entrance or exit of a dungeon, start here?"""
        return any(link.type in (LinkType.PORTAL, LinkType.CLICK_PORTAL) for link in self.links)


def read_login(conf):
    """The login of the database, from playerbots.conf."""
    with open(conf, encoding='utf-8') as settings:
        login = LOGIN.search(settings.read())
    parts = login[1].split(';') if login else []
    if len(parts) < 5:
        raise SystemExit(f'{conf} needs a line PlayerbotsDatabaseInfo = "host;port;user;password;database"')
    return parts[:5]


def read_nodes(conf):
    """All nodes with their links, with the login of playerbots.conf."""
    login = read_login(conf)
    nodes = connect_nodes(
        query(login, "SELECT id, name, map_id, x, y, z, origin = 'manual' FROM playerbots_travelnode ORDER BY id"),
        query(login, 'SELECT node_id, to_node_id, type, object FROM playerbots_travelnode_link '
                        'ORDER BY node_id, to_node_id'),
        query(login, 'SELECT p.node_id, p.to_node_id, p.map_id, p.x, p.y, p.z FROM playerbots_travelnode_path p '
                        'JOIN playerbots_travelnode_link l USING (node_id, to_node_id) '
                        f'WHERE l.type = {int(LinkType.WALK)} ORDER BY p.node_id, p.to_node_id, p.nr'))
    if not nodes:
        raise SystemExit('The database has no travel nodes. Start your server one time: it loads them by itself.')
    return nodes


def read_roads(conf):
    """The points in the middle of all roads, by map. Empty when the database has no roads yet."""
    login = read_login(conf)
    roads = {}
    if query(login, "SHOW TABLES LIKE 'playerbots_travelnode_road'"):
        for map_id, *point in query(login, 'SELECT map_id, x, y, z FROM playerbots_travelnode_road'):
            roads.setdefault(int(map_id), []).append(tuple(map(float, point)))
    return roads


def query(login, sql):
    """The rows of an answer of the database, each one as a list of texts."""
    host, port, user, password, name = login
    command = ['mysql', '-h', host, '-P', port, '-u', user, '-N', '-B', name, '-e', sql]
    # The password goes in the environment: other users of the computer can see a command.
    try:
        answer = subprocess.run(command, env={**os.environ, 'MYSQL_PWD': password}, stdout=subprocess.PIPE)
    except FileNotFoundError:
        raise SystemExit('The program mysql is missing. On Ubuntu and Debian: sudo apt install mysql-client') from None
    if answer.returncode:
        raise SystemExit('The database gave the error above. Was the server started after the last update?')
    # Only at the end of a line: a name can have other signs that Python takes for one.
    return [line.split('\t') for line in answer.stdout.decode('utf-8').rstrip('\n').split('\n') if line]


def connect_nodes(node_rows, link_rows, point_rows):
    """Make the nodes from the rows of the three tables, and give each one its links."""
    nodes = {number: Node(name, int(map_id), float(x), float(y), float(z), manual == '1')
             for number, name, map_id, x, y, z, manual in node_rows}
    links, lost = {}, 0
    for start, end, kind, ride in link_rows:
        if start not in nodes or end not in nodes:
            # As the server does: a link without one of its nodes does not count.
            lost += 1
            continue
        link = links[start, end] = Link(int(kind), nodes[end], int(ride))
        nodes[start].links.append(link)
    for start, end, map_id, x, y, z in point_rows:
        if (start, end) in links:
            links[start, end].points.append((int(map_id), float(x), float(y), float(z)))
    if lost:
        print(f'{lost:,} links belong to a node that is not there. They are not in the pictures.')
    return list(nodes.values())
