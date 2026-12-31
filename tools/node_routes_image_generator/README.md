# Node routes image generator

This tool draws the travel nodes of your server and the links between them. Use it after a generation of the nodes, to
see what changed. It makes:

| Picture | What is in it |
|---|---|
| `worldmap.svg` | The map of the game with all four continents, and the ships and portals between them. On the left are all numbers of `playerbots rndbot nodes` |
| `dungeons/`, `raids/`, `battlegrounds/` | One picture for each of them, with its own numbers. The arenas are with the battlegrounds |
| `other/` | The Deeprun Tram, the start area of the death knights, the PvP halls and the airships |

| In the picture | What it is |
|---|---|
| Yellow dot | A node of the generator |
| Red dot | A node that somebody added: `manual` |
| Orange ring | A stop of a lift, tram, ship or zeppelin |
| Pink ring | A portal, or the entrance or exit of a dungeon or a cave |
| Green line | A link on foot |
| Orange line | A ship, a zeppelin or a long lift |
| Pink line | A portal |
| White dashed line | The border between two zones |

A short lift or portal has only its rings, and no line. The routes of flight masters are not drawn. The zones of the
blood elves and the draenei are where the world map of the game has them, so with the Eastern Kingdoms and Kalimdor. The
table "Where they are" counts them with Outland: in the files of the game they are on that map.

A dungeon with floors above each other shows them on top of each other: you look at it from above.

## Use

You need Python 3.9 or later with Pillow 10.1 or later. On Ubuntu 24.04 or Debian 13:

```bash
sudo apt install python3-pil
```

With the folder of your game in `Makefile.env`, type `make node-images`. Or by hand, in the folder of the module:

```bash
python3 tools/node_routes_image_generator/draw.py --client ~/wow_client_data --conf ../../env/dist/etc/modules/playerbots.conf
```

It takes less than a minute. Each time, the pictures go in a new folder with the date and the time, for example
`travelnodes/2026-12-29_22-47-31.042/`. So you can compare two generations, and nothing is written over. Git ignores
these folders: delete them when you do not need them any more.

**Open a picture in your browser.** Turn the wheel of the mouse to zoom, drag the picture, and point at a dot, a ship or
a portal to see its name.

One folder in `travelnodes/` belongs to the nodes that come with the module. **New nodes for the module?** Put the new
folder in its place, and write the name of the new one in `travelnodes/.gitignore`. Copy its `worldmap.svg` to
`travelnodes/` too, and make a picture of it for the first page of the project. GitHub cannot show the large SVG itself:

```bash
google-chrome --headless=new --hide-scrollbars --window-size=3600,1841 --force-device-scale-factor=2 \
    --virtual-time-budget=20000 --screenshot=worldmap.png "file://$PWD/travelnodes/worldmap.svg"
python3 -c "from PIL import Image; Image.open('worldmap.png').convert('RGB').save('travelnodes/worldmap.webp', quality=88)"
```

| Option | What it does |
|---|---|
| `--conf <file>` | The `playerbots.conf` of your server, for the login of its database. You always need this one. |
| `--client <folder>` | The folder of your WoW 3.3.5a client, or the folder with its `.MPQ` files. The tool takes the land and the rooms under the nodes from its files, and changes nothing there. Without this option there is no ground, only the borders and the names of the zones. |
| `--log <file>` | The `Playerbots.log` of your server, for the part "Places in the game" on the world map: only a running server knows those numbers. First type `playerbots rndbot nodes` in the console. Without this option, or with an old log, that part is not in the picture. |
| `--out <folder>` | Another folder than `travelnodes/`. The new folder with the date and the time comes in it. |
| `--processes <number>` | How many maps are drawn at the same time. Without this option: as many as your computer has processors. |

## Where the nodes come from

The nodes come with the module, in the files `data/sql/playerbots/updates/*_travelnode_*.sql`. The server loads them by
itself at its next start after an update of the module.

**You want new nodes**, for example after a change of the map data? Use `.playerbots travel generatenode` and restart
the server. That start takes a few minutes longer. The nodes that you added yourself stay. Then draw the pictures again.

More about travel nodes: [how bots find their way](../../wiki/playerbots-travelnode-system.md).

## The database

The tool uses the login in the line `PlayerbotsDatabaseInfo` of `playerbots.conf`. That is the user of your server, so
you need no root password. It only reads. The program `mysql` must be installed, so run the tool on the computer of the
server. Did you update the module? Start your server one time first: that brings its database up to date.

## Files

| File | What it is |
|---|---|
| `draw.py` | The command. It shows the order of the work: read, find the places, draw the ground, write. |
| `nodes.py` | Reads the nodes and the links from the database. |
| `report.py` | Counts them, with the same rules as `rndbot nodes`. |
| `layout.py` | Decides where everything comes in a picture. |
| `ground.py` | Puts the land and the rooms together, from the pictures of the minimap. |
| `model.py` | Draws an airship from its 3D model. |
| `picture.py` | Writes a picture as an SVG file. |
| `client.py`, `mpq.py` | Read the files and the archives of the game client. |
| `zones.csv` | The name of each zone, and the place for it. |
| `borders.csv` | The lines between the zones, from the area of the ground in the `maps` of the server. |
| `instances.csv` | The name of each dungeon, raid and battleground, its folder, the zone of its entrance, and its folder in the game client. |
