#!/usr/bin/env python3
"""Tests of this tool, with a few made-up nodes: without a database, a server or a game client. It takes a second.

python3 tools/node_routes_image_generator/test_tool.py"""
import io
import math
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest import mock
from xml.etree import ElementTree

from PIL import Image

import draw
import nodes
from ground import Piece
from ground_kinds import GroundKind, count_percent
from layout import CONTINENTS, add_nodes, arrange_continents, find_place
from paint import paint_photo, split_dashes
from picture import make_picture, simplify
from report import make_report, read_server_report
from svg import write_line, write_svg

NODES = [('1', 'Goldshire innkeeper', '0', '-9460', '60', '56', '0'),
         ('2', "Zul'Gurub <entrance>", '0', '-9300', '400', '60', '1'),
         ('3', 'Crossroads flightMaster', '1', '-440', '-2600', '96', '0')]
LINKS = [('1', '2', '1', '0'), ('2', '1', '1', '0'), ('1', '3', '6', '5')]
POINTS = [('1', '2', '0', '-9460', '60', '56'), ('1', '2', '0', '-9380', '150', '57'),
          ('1', '2', '0', '-9300', '400', '60')]
SERVER = """2027-01-01 10:00:00 Travel nodes:
2027-01-01 10:00:00     On the four continents: 3
2027-01-01 10:00:00     Total: 3 (2 generated, 1 manual)
2027-01-01 10:00:00 Links, each direction counts as one:
2027-01-01 10:00:00     On foot: {walks}
2027-01-01 10:00:00     Total: 3
2027-01-01 10:00:00 Places in the game, how many have a node, and how many of these a bot can get to:
2027-01-01 10:00:00     Innkeepers: 9, node 8, link 7
2027-01-01 10:00:00 [New RPG] something else: 12
"""


def make_world():
    """The continents with the made-up nodes, as draw.py makes them."""
    all_nodes = nodes.connect_nodes(NODES, LINKS, POINTS)
    continents = draw.read_continents()
    add_nodes(continents, all_nodes)
    continents = {map_id: area for map_id, area in continents.items() if area.nodes}
    return all_nodes, continents, arrange_continents(continents)


class TestTool(unittest.TestCase):
    """What must stay true when somebody changes this tool."""

    def test_pictures(self):
        """Both files of a picture can be opened, and have the same size and the names of the nodes."""
        all_nodes, continents, size = make_world()
        ground = io.BytesIO()
        Image.new('RGBA', (8, 8), '#00ff00').save(ground, 'WEBP')
        x, y = continents[0].places[0]
        grounds = {0: [Piece(x - 500, y - 500, 1000, 1000, ground.getvalue())], 1: []}
        picture = make_picture('World', continents, size, grounds, make_report(all_nodes, continents.values(), None))
        with TemporaryDirectory() as folder:
            write_svg(picture, f'{folder}/a/world.svg')
            paint_photo(picture, f'{folder}/a/world.webp', 1)
            svg = ElementTree.parse(f'{folder}/a/world.svg').getroot()
            with Image.open(f'{folder}/a/world.webp') as photo:
                self.assertEqual((photo.width, photo.height), (int(svg.get('width')), int(svg.get('height'))))
                # Beside the node is the green ground.
                place = [round((value - start) * picture.pixels) for value, start in
                         zip(continents[0].find(x + 300, y + 300), picture.view)]
                red, green, blue = photo.convert('RGB').getpixel(tuple(place))
                self.assertTrue(green > 200 and red < 80 and blue < 80)
        titles = {title.text for title in svg.iter('{http://www.w3.org/2000/svg}title')}
        self.assertLessEqual({'World', *(row[1] for row in NODES)}, titles)

    def test_gone_node(self):
        """A link to a node that is not there does not stop the tool."""
        with redirect_stdout(io.StringIO()) as text:
            found = nodes.connect_nodes(NODES[:1], LINKS, POINTS)
        self.assertEqual((len(found), found[0].links), (1, []))
        self.assertIn('3 links', text.getvalue())

    def test_database(self):
        """What can be wrong with the database gives a clear text, and no Python error."""
        with TemporaryDirectory() as folder:
            conf = Path(folder, 'playerbots.conf')
            conf.write_text('PlayerbotsDatabaseInfo = "127.0.0.1;3306;acore"', encoding='utf-8')
            self.assertRaisesRegex(SystemExit, 'needs a line', nodes.read_nodes, conf)
            conf.write_text('PlayerbotsDatabaseInfo = "127.0.0.1;3306;acore;acore;bots"', encoding='utf-8')
            with mock.patch('nodes.subprocess.run', side_effect=FileNotFoundError):
                self.assertRaisesRegex(SystemExit, 'mysql is missing', nodes.read_nodes, conf)
            with mock.patch('nodes.query', return_value=[]):
                self.assertRaisesRegex(SystemExit, 'no travel nodes', nodes.read_nodes, conf)

    def test_server_numbers(self):
        """The places come from the log. When the server counts in another way, the tool says so."""
        all_nodes, continents, _ = make_world()
        with TemporaryDirectory() as folder:
            log = Path(folder, 'Playerbots.log')
            for walks, is_same in ((2, True), (7, False)):
                # An old report comes first: only the last one counts.
                log.write_text(SERVER.format(walks=99) + SERVER.format(walks=walks), encoding='utf-8')
                with redirect_stdout(io.StringIO()) as text:
                    tables = make_report(all_nodes, continents.values(), log)
                places = next(table for table in tables if table.title == 'Places in the game')
                self.assertEqual(places.rows, [('Innkeepers', 9, 8, 7)])
                self.assertEqual('On foot' not in text.getvalue(), is_same)
            self.assertEqual(read_server_report(Path(folder, 'nothing.log')), {})

    def test_places(self):
        """The zones of the blood elves are with the Eastern Kingdoms, and north is at the top."""
        self.assertEqual(find_place(0, 100, 50), (0, -50, -100))
        self.assertEqual(find_place(530, 9500, -7300)[0], 0)
        self.assertEqual(find_place(530, -4000, -12000)[0], 1)
        self.assertEqual(find_place(530, 0, 5000)[0], 530)

    def test_lines(self):
        """A straight line needs two points, and a bend stays."""
        self.assertEqual(simplify([(0, 0), (5, 0.1), (10, 0)]), [(0, 0), (10, 0)])
        self.assertEqual(len(simplify([(0, 0), (5, 9), (10, 0)])), 3)
        self.assertEqual(write_line([(0, 0), (1.5, -2), (1, 3)]), 'M0 0l1.5-2-0.5 5')
        pieces = list(split_dashes([(0, 0), (6, 0), (6, 6)], 2, 3))
        self.assertEqual([piece[0] for piece in pieces], [(0, 0), (5, 0), (6, 4)])
        self.assertAlmostEqual(sum(math.dist(a, b) for piece in pieces for a, b in zip(piece, piece[1:])), 6)

    def test_percent(self):
        """The kinds of ground add up to 100."""
        kinds = GroundKind.ROAD, GroundKind.OPEN, GroundKind.WATER
        area = mock.Mock(pieces=[(kind, [(0, 0), (1, 0)]) for kind in kinds])
        self.assertEqual(sum(count_percent([area]).values()), 100)

    def test_tables(self):
        """The tables beside this tool can be read, and each folder name can be a name of a file."""
        continents = draw.read_continents()
        self.assertEqual(set(continents), set(CONTINENTS))
        self.assertTrue(all(area.zones and area.borders for area in continents.values()))
        dungeons, folders = draw.read_dungeons()
        self.assertEqual(set(dungeons), set(folders))
        self.assertEqual(draw.file_name("Zul'Farrak"), 'zulfarrak')


if __name__ == '__main__':
    unittest.main()
