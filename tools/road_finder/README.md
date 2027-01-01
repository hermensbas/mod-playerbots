# Road finder

Finds the roads of the game, for the ways between the travel nodes. The walking maps know no roads: for them a road is
ground as any other. But the game client paints each road on the land, so this tool looks at that paint.

You only need it when the roads themselves must change. The result comes with the module, in the file
`data/sql/playerbots/updates/*_travelnode_roads.sql`.

## Use

You need Python 3.9 or later with NumPy and SciPy, and the folder of a WoW 3.3.5a client. On Ubuntu 24.04 or Debian 13:

```bash
sudo apt install python3-numpy python3-scipy
python3 tools/road_finder/find_roads.py --client ~/wow_client_data --out roads.sql
```

It takes about 2 minutes with 4 processors. It only reads the client.

| Option | What it does |
|---|---|
| `--client <folder>` | The folder of your WoW 3.3.5a client, or the folder with its `.MPQ` files. You always need this one |
| `--out <file>` | The file that it writes. Without this option: `roads.sql` |
| `--processes <number>` | How many tiles at the same time. Without this option: as many as your computer has processors |

Then put the file in `data/sql/playerbots/updates/` under a new name with the date, start the server, type
`.playerbots travel generatenode`, and start it again: only then the ways follow the new roads.

## How it works

| File | Its job |
|---|---|
| `paint.py` | Reads one tile of the land: how high it is, and how much you see of a texture with "road", "path", "cobble" or "street" in its name |
| `lines.py` | From the paint to points in the middle of the road, 2 to 3 yards apart. It closes gaps up to 80 yards, for example at a bridge |
| `clean.py` | Takes out what is no road on the whole map: the floor of a temple, ragged patches, pieces shorter than 110 yards |
| `find_roads.py` | Does all tiles of the four continents, and writes the SQL |

**A zone with too many or too few roads?** Look at the numbers at the top of `lines.py` and `clean.py`. In some zones the
paint of a road is thinly on the normal ground as well, so a road must be clearly brighter than what is around it
(`BRIGHTER`). A texture that is no road at all goes in `NO_ROADS` in `paint.py`.
