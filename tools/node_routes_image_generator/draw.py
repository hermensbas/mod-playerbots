#!/usr/bin/env python3
"""Draw the travel nodes and the links between them: a map of the world, and a picture of each dungeon, raid and
battleground. See README.md."""
import argparse
import csv
import re
from concurrent.futures import ProcessPoolExecutor
from datetime import datetime
from pathlib import Path

from ground import draw_ground
from layout import CONTINENT_TITLE, CONTINENTS, FRAME, Map, add_nodes, arrange_continents, fill_frame, find_place
from nodes import read_nodes
from photo import take_photo
from picture import write_picture
from report import count_links, count_nodes, make_report

HERE = Path(__file__).resolve().parent
MODULE = HERE.parent.parent


def main():
    """Reads the nodes, finds the place of everything, and writes all pictures in a new folder."""
    options = read_options()
    nodes = read_nodes(options.conf)

    # 1. Which maps there are, and what is on them.
    continents = read_continents()
    dungeons, folders = read_dungeons()
    maps = continents | dungeons
    add_nodes(maps, nodes)
    dungeons = {map_id: area for map_id, area in maps.items() if map_id not in continents and area.nodes}

    # 2. The place of each one in its picture. The ground needs that, to know how much of it you see.
    world_size = arrange_continents(continents)
    for area in dungeons.values():
        fill_frame(area)
    grounds = draw_grounds(continents | dungeons, options)

    # 3. The files. Each run has its own folder, so nothing is written over. Windows allows no colon in a name.
    out = Path(options.out) / datetime.now().isoformat(sep='_', timespec='milliseconds').replace(':', '-')
    write_picture(out / 'worldmap.svg', 'Travel nodes', continents, world_size, grounds,
                  make_report(nodes, options.log))
    for map_id, area in dungeons.items():
        write_picture(out / folders.get(map_id, 'other') / f'{file_name(area.name)}.svg', area.name, {map_id: area},
                      FRAME, grounds, [count_nodes(area.nodes), count_links(area.nodes)])
    print(f'{out}: {len(nodes):,} nodes, a map of the world and {len(dungeons)} other pictures')

    # 4. The first page of the project on GitHub shows a photo of the world map.
    if not take_photo(out / 'worldmap.svg'):
        print('Without worldmap.webp, the photo for the first page on GitHub: that needs Chrome or Chromium.')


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


def file_name(name):
    """The name of a map with only small letters, numbers and lines: Zul'Farrak becomes zulfarrak."""
    return re.sub(r'\W+', '_', name.lower().replace("'", '')).strip('_')


if __name__ == '__main__':
    main()
