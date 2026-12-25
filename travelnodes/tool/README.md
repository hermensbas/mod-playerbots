# Draw the travel nodes

This tool makes the pictures in `travelnodes/`: one for each zone, with the travel nodes in yellow and the walking links
between them in blue. Use it after a generation of the nodes, to see what changed.

You need Python 3.9 or later with Pillow 10.1 or later. On Ubuntu 24.04 or Debian 13:

```bash
sudo apt install python3-pil
```

## Use

Run it in the folder of the module. The nodes that come with the module:

```bash
python3 travelnodes/tool/draw.py --client ~/wow_client_data
```

The nodes in the database of your server:

```bash
python3 travelnodes/tool/draw.py --client ~/wow_client_data --conf ../../env/dist/etc/modules/playerbots.conf
```

It takes less than a minute and writes over the pictures in `travelnodes/`.

| Option | What it does |
|---|---|
| `--client <folder>` | The folder of your WoW 3.3.5a client, or the folder with its `.MPQ` files. The tool takes the map under the nodes from its files, and changes nothing there. Without this option, the background is grey. |
| `--conf <file>` | The `playerbots.conf` of your server. The tool then draws the nodes of your database, for example after `.playerbots travel generatenode`. Without this option, it draws the nodes in the SQL files of the module. |
| `--out <folder>` | Another folder for the pictures. |

## Where the nodes come from

The nodes come with the module, in the files `data/sql/playerbots/updates/*_travelnode_generated*.sql`: 4,722 nodes and
21,251 links, of which 19,458 are walking links. They are the result of a full generation of 2026-12-25.

- **You do not have to load them.** The server does that by itself at its next start after an update of the module.
- **Did you add nodes yourself** with `.playerbots travel savenode`? The update replaces all nodes, so yours are gone after
  it. Add them again.
- **You want new nodes**, for example after a change of the map data? Use `.playerbots travel generatenode` and restart the
  server. It takes about 20 minutes. Then draw the pictures with `--conf`, because the new nodes are only in your database.

More about travel nodes: [bash-changes.md](../../bash-changes.md#travel-nodes).

## The database

With `--conf`, the tool uses the login in the line `PlayerbotsDatabaseInfo` of that file. That is the user of your
server, so you need no root password. It only reads. The program `mysql` must be installed, so run the tool on the
computer of the server.

## Files

| File | What it is |
|---|---|
| `draw.py` | The tool. |
| `mpq.py` | Reads the files of the game client. |
| `zones.csv` | The name and the borders of each zone, in game coordinates. |
