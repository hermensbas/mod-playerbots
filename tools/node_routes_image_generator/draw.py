#!/usr/bin/env python3
"""Draw the travel nodes and the links between them: a map of the world, and a picture of each dungeon, raid and
battleground. See README.md."""
import argparse
import csv
import importlib.util
import re
from concurrent.futures import ProcessPoolExecutor
from datetime import datetime
from pathlib import Path

if not importlib.util.find_spec('PIL'):
    raise SystemExit('Pillow is missing. On Ubuntu and Debian: sudo apt install python3-pil')

from ground import LAND_FOLDERS, draw_ground
from ground_kinds import split_ways
from layout import (CONTINENT_TITLE, CONTINENTS, FRAME, Map, add_nodes, arrange_continents, fill_frame, find_place,
                    take_page)
from nodes import LinkType, read_nodes, read_roads
from paint import check_pillow, paint_photo
from picture import make_picture
from report import count_links, count_nodes, make_report, report_continent
from svg import write_svg

HERE = Path(__file__).resolve().parent
MODULE = HERE.parent.parent
SHARP = 2  # pixels in a photo for one of the picture: on a continent the names are small


def main():
    """Reads the nodes, finds the place of everything, and writes all pictures in a new folder."""
    options = read_options()
    check_pillow()
    nodes = read_nodes(options.conf)

    # 1. Which maps there are, and what is on them. A map without nodes has no picture.
    continents = read_continents()
    dungeons, folders = read_dungeons()
    maps = continents | dungeons
    add_nodes(maps, nodes)
    continents = {map_id: area for map_id, area in continents.items() if area.nodes}
    dungeons = {map_id: area for map_id, area in maps.items() if map_id not in CONTINENTS and area.nodes}

    # 2. The place of each one in its picture. The ground needs that, to know how much of it you see.
    world_size = arrange_continents(continents)
    for area in dungeons.values():
        fill_frame(area)
    grounds = draw_grounds(continents | dungeons, options)
    find_pieces(continents, read_roads(options.conf), options)

    # 3. The files. Each run has its own folder, so nothing is written over. Windows allows no colon in a name.
    out = Path(options.out) / datetime.now().isoformat(sep='_', timespec='milliseconds').replace(':', '-')
    with ProcessPoolExecutor(options.processes) as pool:
        jobs = []
        if continents:
            # As an SVG file the whole world is too heavy for a browser, so there is only the photo.
            world = make_picture('Travel nodes', continents, world_size, grounds,
                                 make_report(nodes, continents.values(), options.log))
            jobs.append(pool.submit(paint_photo, world, out / 'worldmap.webp', SHARP))
        for map_id, area in continents.items():
            picture = make_picture(area.name, {map_id: take_page(area)}, area.frame[2:], grounds,
                                   report_continent(area))
            jobs.append(pool.submit(write_files, picture, out / 'continent' / file_name(area.name), SHARP))
        for map_id, area in dungeons.items():
            picture = make_picture(area.name, {map_id: area}, FRAME, grounds,
                                   [count_nodes(area.nodes), count_links(area.nodes)])
            jobs.append(pool.submit(write_files, picture, out / folders.get(map_id, 'other') / file_name(area.name), 1))
        for job in jobs:
            job.result()
    print(f'{out}: {len(nodes):,} nodes, {len(continents)} continents and {len(dungeons)} other pictures')


def write_files(picture, file, sharpness):
    """The picture for the browser, and a photo of it."""
    write_svg(picture, f'{file}.svg')
    paint_photo(picture, f'{file}.webp', sharpness)


def read_options():
    """The options of the command. The README has a table with the same ones."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--conf', required=True, help='playerbots.conf of your server, for the login of the database')
    parser.add_argument('--out', default=MODULE / 'travelnodes', help='the pictures go in a new folder in this one')
    parser.add_argument('--client', help='folder of a WoW 3.3.5a client, for the ground under the nodes')
    parser.add_argument('--log', help='Playerbots.log of your server, for the places in the game')
    parser.add_argument('--processes', type=int, help='how many maps are drawn at the same time')
    return parser.parse_args()


def read_table(name):
    """The rows of a CSV file next to this tool, each one by the names of its columns."""
    with open(HERE / name, encoding='utf-8', newline='') as table:
        return list(csv.DictReader(table))


def read_continents():
    """The four continents, with the names and the borders of their zones."""
    continents = {map_id: Map(map_id, name, title=CONTINENT_TITLE) for map_id, name in CONTINENTS.items()}
    for zone in read_table('zones.csv'):
        # In the game the left side has the highest y, and the top has the highest x.
        left, right, top, bottom = (float(zone[side]) for side in ('left', 'right', 'top', 'bottom'))
        map_id, x, y = find_place(int(zone['map']), (top + bottom) / 2, (left + right) / 2)
        continents[map_id].zones.append((zone['zone'], x, y, left - right))
    for border in read_table('borders.csv'):
        numbers = [int(number) for number in border['points'].split()]
        places = [find_place(int(border['map']), x, y) for x, y in zip(numbers[::2], numbers[1::2])]
        continents[places[0][0]].borders.append([(x, y) for _, x, y in places])
    return continents


def read_dungeons():
    """All other maps of the game, and the folder for the picture of each one."""
    rows = read_table('instances.csv')
    return ({int(row['map']): Map(int(row['map']), row['name'], row['zone'], row['client']) for row in rows},
            {int(row['map']): row['folder'] for row in rows})


def draw_grounds(maps, options):
    """The images of the ground of each map, some maps at the same time. Without a game client there are none."""
    if not options.client:
        return dict.fromkeys(maps, ())
    with ProcessPoolExecutor(options.processes) as pool:
        # A continent also shows the land in the middle of a zone without nodes.
        jobs = {map_id: pool.submit(draw_ground, options.client, map_id, area.client,
                                    area.places + [(x, y) for _, x, y, _ in area.zones], area.view(), area.highest)
                for map_id, area in maps.items()}
        return {map_id: job.result() for map_id, job in jobs.items()}


def find_pieces(continents, roads, options):
    """What is under each way on a continent: a road, open ground, water or rock."""
    with ProcessPoolExecutor(options.processes) as pool:
        jobs = []
        for area in continents.values():
            # The blood elves and the draenei have their zones on the map of Outland, so an area can have two maps.
            for map_id in {node.map for node in area.nodes}:
                ways = [[point[1:] for point in link.points] for node in area.nodes for link in node.links
                        if node.map == map_id and link.type == LinkType.WALK and is_first(node, link)]
                jobs.append((area, map_id, pool.submit(split_ways, ways, roads.get(map_id, []), options.client,
                                                       LAND_FOLDERS[map_id])))
        for area, map_id, job in jobs:
            area.pieces += [(kind, [find_place(map_id, x, y)[1:] for x, y, _ in places])
                            for kind, places in job.result()]


def is_first(node, link):
    """The way there and the way back are the same: only one of them is drawn. But some go only one way."""
    if not link.points:
        return False
    has_way_back = any(other.end is node and other.type == LinkType.WALK for other in link.end.links)
    return not has_way_back or (node.x, node.y, node.z) < (link.end.x, link.end.y, link.end.z)


def file_name(name):
    """The name of a map with only small letters, numbers and lines: Zul'Farrak becomes zulfarrak."""
    return re.sub(r'\W+', '_', name.lower().replace("'", '')).strip('_')


if __name__ == '__main__':
    main()
