# Custom commands

These commands are added or changed in this branch, compared with mod-playerbots `test-staging`. All other
commands work as in upstream mod-playerbots.

## GM commands

| Command | Where | What it does |
|---|---|---|
| `.playerbots debug zone showpath=node` | In game | Shows a marker on each travel node in your current zone, for 60 seconds. |
| `.playerbots debug zone showpath=path` | In game | Shows the stored walk paths between those nodes, as a trail of smaller markers. |
| `.playerbots debug zone showpath=all` | In game | Shows the nodes and the paths. |
| `.playerbots travel generatenode` | In game or console | Requests path generation for the nodes and links that are not linked yet. |
| `.playerbots travel generatenode full` | In game or console | Requests a full rebuild: all nodes new, then all paths. |

### Travel node generation

Generation does not run while the server runs, because it uses and changes the navmesh of each map. The
`generatenode` command only stores a request: the file `playerbots_travelnode_generate.request` in
`LogsDir`. At the next server start, the server generates before any map runs, saves the result to the
database, and removes the request file.

Without a request the server never generates. It only writes a log message when the travel node tables are
empty or when some nodes are not linked.

A full generation can take a long time. The server start waits until it is done.

## Bot strategy

| Strategy | What it does |
|---|---|
| `avoid mobs` | Marks the navmesh around hostile mobs, so that bots walk around them (from cmangos). It is on by default. To switch it off for a bot, whisper `nc -avoid mobs`. |

## Debug commands for a bot

Whisper these to your bot.

| Command | What it does |
|---|---|
| `nc +debug move` | The bot whispers one line for each movement step: the route type (node route, direct, partial), the move it sends, special legs such as `transport-teleport`, and failures such as `no-path` and `no-progress`. It also shows its RPG status and its target. `nc -debug move` switches it off. |
| `debug add node [name]` | Adds a travel node where the bot stands. Without a name, the node gets the name of the area. The nodes within 2000 yards are marked to get new paths. |
| `debug rem node` | Removes the nearest travel node, unless it is an important node. |
| `debug save node` | Saves the travel node graph to the database. |
| `debug reset node` | Marks all travel nodes to get new paths at the next generation. |
| `debug reset path` | Removes all walk paths between travel nodes. |
| `debug gen node`, `debug gen path`, `debug crop path` | Disabled. Use `.playerbots travel generatenode` instead. |
| `debug load node` | Disabled. The server loads the stored travel nodes at start. |

### Add a node for guidance

Use a manual node where bots must take a certain way, for example at a junction in a cave:

1. Stand your bot at the junction and whisper `debug add node <name>`.
2. Whisper `debug save node`.
3. Use `.playerbots travel generatenode` and restart the server.
4. Check the result with `.playerbots debug zone showpath=all`.

The changes of `add node`, `rem node`, `reset node` and `reset path` are in memory only. Without
`debug save node` they are lost at the next restart.

## Configuration

| Option | Default | What it does |
|---|---|---|
| `Playerbots.TransportTeleportType` | `1` | `0` or `1`: the bot waits at the dock until its ship or zeppelin is there, then teleports to the far dock (after 10 minutes it teleports anyway). `2`: the bot teleports to the far dock at once. Bots never go on board. Elevators are always crossed at once. |
