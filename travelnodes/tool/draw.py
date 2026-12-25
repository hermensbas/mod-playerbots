#!/usr/bin/env python3
"""Draw the travel nodes and their walking links: one picture for each zone. See README.md."""
import argparse
import glob
import io
import math
import os
import re
import subprocess
from concurrent.futures import ProcessPoolExecutor

from PIL import Image, ImageDraw, ImageEnhance, ImageFont

from mpq import Client

HERE = os.path.dirname(os.path.abspath(__file__))
MODULE = os.path.dirname(os.path.dirname(HERE))
WALK = 1  # playerbots_travelnode_link.type
WIDTH = 1500  # of a picture, in pixels
TILE = 1600 / 3  # yards of a map tile
TILE_FOLDERS = {0: 'Azeroth', 1: 'Kalimdor', 530: 'Expansion01', 571: 'Northrend'}

NUMBER = r'\s*(-?[\d.]+(?:e[-+]?\d+)?)\s*'
NODE = re.compile(rf"\({NUMBER},\s*'(?:[^'\\]|''|\\.)*'\s*,{NUMBER},{NUMBER},{NUMBER},")
LINK = re.compile(rf'\({NUMBER},{NUMBER},{NUMBER},')
POINT = re.compile(rf'\({NUMBER},{NUMBER},{NUMBER},{NUMBER},{NUMBER},{NUMBER},{NUMBER}\)')


def read_files():
    """The newest generated nodes in the SQL files of the module."""
    files = sorted(glob.glob(f'{MODULE}/data/sql/playerbots/updates/*_travelnode_generated*.sql'))
    date = os.path.basename(files[-1])[:10]
    nodes, walks, points, table = [], set(), [], None
    for path in (f for f in files if os.path.basename(f).startswith(date)):
        for line in open(path, encoding='utf-8'):
            if line.startswith('INSERT INTO'):
                table = line.split('`')[1]
            elif table == 'playerbots_travelnode':
                nodes += NODE.findall(line)
            elif table == 'playerbots_travelnode_link':
                walks.update((a, b) for a, b, kind in LINK.findall(line) if int(kind) == WALK)
            elif table == 'playerbots_travelnode_path':
                points += POINT.findall(line)
    return ([(int(m), float(x), float(y)) for _, m, x, y in nodes],
            [(a, b, int(m), float(x), float(y)) for a, b, _, m, x, y, _ in points if (a, b) in walks])


def read_database(conf):
    """The nodes in the database of the server, with the login of playerbots.conf."""
    info = re.search(r'^\s*PlayerbotsDatabaseInfo\s*=\s*"([^"]*)"', open(conf, encoding='utf-8').read(), re.M)[1]
    host, port, user, password, name = info.split(';')[:5]

    def rows(query):
        command = ['mysql', '-h', host, '-P', port, '-u', user, '-N', '-B', name, '-e', query]
        result = subprocess.run(command, env={**os.environ, 'MYSQL_PWD': password}, stdout=subprocess.PIPE, check=True)
        return (line.split('\t') for line in result.stdout.decode('utf-8').splitlines())

    return ([(int(m), float(x), float(y)) for m, x, y in rows('SELECT map_id, x, y FROM playerbots_travelnode')],
            [(a, b, int(m), float(x), float(y)) for a, b, m, x, y in rows(
                'SELECT p.node_id, p.to_node_id, p.map_id, p.x, p.y FROM playerbots_travelnode_path p '
                f'JOIN playerbots_travelnode_link l USING (node_id, to_node_id) WHERE l.type = {WALK} '
                'ORDER BY p.node_id, p.to_node_id, p.nr')])


def group_paths(points):
    """The points of each walking link, as one line. A link and its way back are two lines."""
    paths = {}
    for a, b, map_id, x, y in points:
        paths.setdefault((a, b, map_id), []).append((x, y))
    return paths


def read_background(client, zone, scale):
    """The map tiles of the game client under this zone."""
    names = dict(line.split('\t') for line in client.read('textures\\Minimap\\md5translate.trs').decode('latin-1')
                 .splitlines() if '\t' in line)
    image = Image.new('RGB', (WIDTH, round((zone['top'] - zone['bottom']) * scale)), (20, 20, 30))
    size = math.ceil(TILE * scale)
    for column in range(int(32 - zone['left'] / TILE), int(32 - zone['right'] / TILE) + 1):
        for row in range(int(32 - zone['top'] / TILE), int(32 - zone['bottom'] / TILE) + 1):
            name = names.get(f"{TILE_FOLDERS[zone['map']]}\\map{column}_{row:02d}.blp")
            tile = client.read(f'textures\\Minimap\\{name}') if name else None
            if tile:
                image.paste(Image.open(io.BytesIO(tile)).convert('RGB').resize((size, size), Image.LANCZOS),
                            (round((zone['left'] - (32 - column) * TILE) * scale),
                             round((zone['top'] - (32 - row) * TILE) * scale)))
    return ImageEnhance.Brightness(image).enhance(1.15)


def draw(zone, nodes, paths, client_folder, out):
    scale = WIDTH / (zone['left'] - zone['right'])
    height = round((zone['top'] - zone['bottom']) * scale)
    if client_folder:
        image = read_background(Client(client_folder), zone, scale)
    else:
        image = Image.new('RGB', (WIDTH, height), (45, 45, 50))

    def place(x, y):  # in the game, x goes north and y goes west
        return (zone['left'] - y) * scale, (zone['top'] - x) * scale

    canvas = ImageDraw.Draw(image)
    for path in paths:
        canvas.line([place(*p) for p in path], fill=(70, 170, 255), width=2)
    for x, y in nodes:
        a, b = place(x, y)
        canvas.ellipse((a - 5, b - 5, a + 5, b + 5), fill=(255, 225, 0), outline=(0, 0, 0))

    picture = Image.new('RGB', (WIDTH, height + 38), (28, 28, 30))
    picture.paste(image, (0, 0))
    text = f"{zone['zone']}: {len(nodes)} travel nodes (yellow) and the walking links between them (blue)"
    ImageDraw.Draw(picture).text((12, height + 8), text, font=ImageFont.load_default(18), fill=(235, 235, 235))
    os.makedirs(f"{out}/{zone['folder']}", exist_ok=True)
    picture.save(f"{out}/{zone['folder']}/{zone['zone']}.jpg", quality=74, optimize=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--conf', help='playerbots.conf: read the nodes of the database, not those of the SQL files')
    parser.add_argument('--client', help='folder of a WoW 3.3.5a client, for the map under the nodes')
    parser.add_argument('--out', default=f'{MODULE}/travelnodes', help='folder for the pictures')
    options = parser.parse_args()

    if options.client:
        Client(options.client)  # stops here when the folder is wrong
    nodes, points = read_database(options.conf) if options.conf else read_files()
    paths = group_paths(points)
    print(f'{len(nodes)} nodes, {len(paths)} walking links')

    header, *lines = open(f'{HERE}/zones.csv', encoding='utf-8').read().splitlines()
    with ProcessPoolExecutor() as pool:
        jobs = []
        for line in lines:
            zone = dict(zip(header.split(','), line.split(',')))
            zone.update({key: int(zone[key]) for key in ('map', 'left', 'right', 'top', 'bottom')})

            def inside(x, y):
                return zone['bottom'] <= x <= zone['top'] and zone['right'] <= y <= zone['left']

            here = [(x, y) for m, x, y in nodes if m == zone['map'] and inside(x, y)]
            ways = [p for (_, _, m), p in paths.items() if m == zone['map'] and any(inside(x, y) for x, y in p)]
            jobs.append(pool.submit(draw, zone, here, ways, options.client, options.out))
        for job in jobs:
            job.result()
    print(f'{len(jobs)} pictures in {options.out}')


if __name__ == '__main__':
    main()
