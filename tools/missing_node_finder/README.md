# Missing node finder

Finds the places where a travel node would help the bots.

Bots search their way on the movement maps. One search only looks at a limited number of places, so a bot on a hill does
not always find the entrance of the mine below it. A travel node at the right place solves that for every bot, and it
costs nothing while the server runs.

Before a bot gives up a journey, it does one much larger search. That is slow, and it shows where a node is missing.

The tool reads the log of a server, takes the journeys that needed that search or ended without a way, and searches each
of them again: with the search size of the bots, and with a size without a limit. Where only the big search arrives, it
follows that way and looks for one place that the bots can reach from both sides. It only reads: nothing changes in the
server or the database. The answer goes to the screen and to the folder `output`.

## What you need

- The core, compiled once (for the Detour library), and its movement maps (`mmaps`).
- Python 3.8 or newer, `g++`, and the `mysql` client.
- A `Playerbots.log` with debug lines, of at least half an hour. In `worldserver.conf`:

```
Appender.Playerbots = 2,5,1,Playerbots.log,w
Logger.playerbots = 5,Console Playerbots
```

## Use

```bash
cd modules/mod-playerbots/tools/missing_node_finder
./build.sh                       # once; or ./build.sh /path/to/azerothcore
python3 find_nodes.py /path/to/logs/Playerbots.log \
  --mmaps /path/to/data/mmaps \
  --mysql "mysql -uacore -pacore acore_playerbots"
```

| Option | Default | |
|---|---|---|
| `--size` | 1024 | The search size of the bots. `NAV_QUERY_NODES` in `src/Mgr/Navigation/BotPathGenerator.cpp` |
| `--top` | 40 | How many places, the worst ones first |
| `--jobs` | 4 | How many searches at the same time |
| `--navq` | `./navq` | The program that `build.sh` made |
| `--output` | `output` | The folder for the answer. It is made when it is not there |

The folder gets two files, and a new run writes over them:

- `report.txt`: the same text as on the screen
- `places.csv`: one line for each place, with the coordinates of the node, for a spreadsheet or a script

## The answers

| Answer | Meaning | What to do |
|---|---|---|
| `ADD A NODE` | One node solves it. The line below has the place | See below |
| `two nodes` | The way is too long or too winding for one node | Look at the place in the game |
| `node exists` | There is a node already, but the bots do not get there | Check its links with `.playerbots debug zone showpath=all` |
| `creatures` | The small search arrives. The tool does not know the creatures on the way, and bots walk around them | Usually nothing |
| `no way` | No search arrives, at any size. The goal is on a roof or in a closed room, or the bot was stuck | No node helps. The goal of the quest or the spot of the bot is wrong |

## Add a node

1. Go to the place with the `.go xyz` line. Stand on the ground there, with flying off.
2. `.playerbots travel addnode <name>`. Bots use it at once.
3. Look at it with `.playerbots debug zone showpath=all`, and watch some bots go there.
4. Good: `.playerbots travel savenode`. Not good: `.playerbots travel remnode`.

Add few nodes, and test each one. More is in [how bots find their way](../../wiki/playerbots-travelnode-system.md).

## navq

`find_nodes.py` uses it, but it also answers single questions. Coordinates are those of the game (x y z).

```bash
./navq <mmaps> <map> chain <x y z> <x y z>   # the way as a bot searches it, step by step
./navq <mmaps> <map> path <x y z> <x y z>    # one search
./navq <mmaps> <map> near <x y z>            # the ground at a place
./navq <mmaps> <map> col <x y>               # all floors at a place
```

`NAVQ_NODES=1024` in front of it sets the size of a search, `NAVQ_STEEP=1` also allows steep ground.
