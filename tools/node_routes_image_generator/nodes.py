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


def read_nodes(conf):
    """All nodes with their links, with the login of playerbots.conf."""
    with open(conf, encoding='utf-8') as settings:
        login = LOGIN.search(settings.read())
    if not login:
        raise SystemExit(f'{conf} has no line PlayerbotsDatabaseInfo = "..."')

    return connect_nodes(
        query(login[1], "SELECT id, name, map_id, x, y, z, origin = 'manual' FROM playerbots_travelnode ORDER BY id"),
        query(login[1], 'SELECT node_id, to_node_id, type, object FROM playerbots_travelnode_link '
                        'ORDER BY node_id, to_node_id'),
        query(login[1], 'SELECT p.node_id, p.to_node_id, p.map_id, p.x, p.y, p.z FROM playerbots_travelnode_path p '
                        'JOIN playerbots_travelnode_link l USING (node_id, to_node_id) '
                        f'WHERE l.type = {int(LinkType.WALK)} ORDER BY p.node_id, p.to_node_id, p.nr'))


def query(login, sql):
    """The rows of an answer of the database, each one as a list of texts."""
    host, port, user, password, name = login.split(';')[:5]
    command = ['mysql', '-h', host, '-P', port, '-u', user, '-N', '-B', name, '-e', sql]
    # The password goes in the environment: other users of the computer can see a command.
    answer = subprocess.run(command, env={**os.environ, 'MYSQL_PWD': password}, stdout=subprocess.PIPE)
    if answer.returncode:
        raise SystemExit('The database gave the error above. Was the server started after the last update?')
    return [line.split('\t') for line in answer.stdout.decode('utf-8').splitlines()]


def connect_nodes(node_rows, link_rows, point_rows):
    """Make the nodes from the rows of the three tables, and give each one its links."""
    nodes = {number: Node(name, int(map_id), float(x), float(y), float(z), manual == '1')
             for number, name, map_id, x, y, z, manual in node_rows}
    links = {}
    for start, end, kind, ride in link_rows:
        link = links[start, end] = Link(int(kind), nodes[end], int(ride))
        nodes[start].links.append(link)
    for start, end, map_id, x, y, z in point_rows:
        links[start, end].points.append((int(map_id), float(x), float(y), float(z)))
    return list(nodes.values())
