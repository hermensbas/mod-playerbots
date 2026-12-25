# Draw the travel nodes

This tool makes the pictures in `travelnodes/`: one for each zone, with the travel nodes in yellow and the walking links
between them in blue. Use it after a generation of the nodes, to see what changed.

You need Python 3.9 or later with Pillow (`pip install Pillow`, version 10.1 or later).

## Use

Run it in the folder of the module:

```bash
python travelnodes/tool/draw.py --client "C:/Games/WoW 3.3.5a"
```

It takes about 15 seconds and writes over the pictures in `travelnodes/`.

| Option | What it does |
|---|---|
| `--client <folder>` | The folder of your WoW 3.3.5a client. The tool takes the map under the nodes from its files, and changes nothing there. Without this option, the background is grey. |
| `--conf <file>` | The `playerbots.conf` of your server. The tool then draws the nodes of your database, for example after `.playerbots travel generatenode`. Without this option, it draws the nodes in the SQL files of the module. |
| `--out <folder>` | Another folder for the pictures. |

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
