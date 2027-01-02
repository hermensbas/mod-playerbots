# The travel nodes: help on long journeys

> **Advanced.** It works out of the box. You only need this page when bots cannot reach a place, or when you are curious.

**A bot finds its own way.** It searches on the walking map, from where it stands to where it wants to go. So bots do not walk on rails: another start or another goal gives another way.

**The travel nodes help where that is not enough:** on a long journey, behind a mountain, in a cave, or on another continent. They are thousands of places, such as inns, flight masters, docks and cave entrances, with tested **links** between them. `.playerbots travel stats` shows how many.

```mermaid
flowchart LR
    bot([Bot]) -- "walks its own way" --> a((node)) -- link --> b((node)) -- ship --> c((node)) -- "walks its own way" --> goal([Goal])
```

**[Pictures of all nodes](#pictures)** · [Commands](#commands) · [Which way a bot takes](#which-way-does-a-bot-take) · [How a way from A to B is found](#how-a-way-from-a-to-b-is-found) · [Walking map and ships](#the-walking-map-navmesh) · [Bots cannot reach a place](#bots-cannot-reach-a-place) · [Tools](#tools)

## Commands

For a game master, in the game. `stats`, `missing`, `savenode` and `generatenode` also work in the console, without the dot.

| Command | What it does |
|---|---|
| `.playerbots travel show` | Shows the nodes and links of this zone as lights, for a minute. Only one of them: `show node` or `show link`. In a battleground: the ways of the bots |
| `.playerbots travel stats` | How many nodes and links there are now: manual and generated, of each kind, and on each continent. Also how many places of the game have a node |
| `.playerbots travel missing` | The places without a node, or that no bot can get to. The list is in the console |
| `.playerbots travel addnode <name>` | Makes a node where you stand. Bots use it at once |
| `.playerbots travel remnode` | Removes the nearest one, up to 50 yards away. Not one with a flight, ship, lift or portal |
| `.playerbots travel savenode` | Saves your changes. Without it they are gone after a restart. Your nodes are **manual**: nothing changes them any more |
| `.playerbots travel generatenode` | At the next start: makes the **generated** nodes and all walking links new. Your own nodes stay. That start takes a few minutes longer. Make a [backup](installation-database-and-config.md#backups) first |

More numbers with [queries](advanced-queries.md#travel-nodes).

Whisper `nc +debug move` to a bot, and it tells you for each step how it goes.

## Which way does a bot take?

1. **It tries to walk there by itself.** Does that work? Then it uses no node at all.
2. **It does not work, or the goal is on another continent?** Then it takes the nodes that are fastest for this bot. A low bot goes around strong enemies.
3. **On a long journey it draws,** so that not all bots walk the same trail: the shortest way, through a town, through a town farther away, or by flight. [You set the chances](Playerbot-Configuration.md#how-weights-work).
4. **No way at all?** It chooses something else to do.

**How often do bots use the nodes, and how often do they arrive?** The longer the journey, the more often it goes over the nodes:

| Length of the journey | Share of all journeys | Uses travel nodes | Arrives |
|---|---|---|---|
| 50 to 250 yards | 63% | 2% | 98% |
| 250 to 500 yards | 15% | 7% | 95% |
| 500 to 1,000 yards | 10% | 18% | 93% |
| 1,000 to 2,000 yards | 5% | 34% | 91% |
| More than 2,000 yards | 4% | 70% | 90% |
| To another continent | 3% | 95% | 91% |
| **All journeys** | | 11% | **96%** |

Most bots walk short ways, to the next quest or enemy, and those they find themselves. But the long journeys count: 44% of all yards on foot are in journeys that use the nodes. A bot that dies on its way did not arrive. [How we measure it](../src/bot/pathgenerator/README.md#how-many-bots-reach-their-destination)

## Nodes, links and paths

| | What it is | Example | Does it change? |
|---|---|---|---|
| **Node** | A place | The innkeeper of Goldshire | See the origin below |
| **Link** | You can go from this node to that one | Goldshire → Stormwind, on foot | `generatenode` makes the walking links new |
| **Path** | The points of a walking link, one after the other | Every bend of the road to Stormwind | Made new together with its link |

- **Where nodes come from:** the column `origin` in the table `playerbots_travelnode` says it.

| Origin | Which nodes | What `generatenode` does |
|---|---|---|
| `generated` | The server finds them itself in the data of the game: innkeepers, flight masters, spirit healers, bosses, entrances, portals, docks, and the middle of each area | Moves them to the right place on the ground, adds new ones, and removes what is not in the game any more, or where no bot can stand |
| `manual` | Yours, made with `addnode`, and some special ones that came with the module | Nothing. They only get new links |

- **Where links come from:** the server searches each one first, [along the roads, as you would walk](#how-a-way-from-a-to-b-is-found). It ends at a wall, or before the other node? Then there is no link. Flights, ships and portals come from the game.
- **When do you need `generatenode`?** After new walking maps, or when NPCs or entrances of the world database have moved. A normal restart changes nothing. Only a node without links, such as your own new one, gets them: only those that are needed, and the old ones stay.
- **What does `generatenode` cost?** Only that one start takes longer, and it needs more memory: with 24 threads the whole start takes less than 2 minutes, and up to 9 GB. With fewer cores it takes longer.

## How a way from A to B is found

There are two searches on the same [walking map](#the-walking-map-navmesh), because there are two jobs. The **server** connects the nodes, one time, and takes its time for the best way: many bots will walk it. A **bot** searches on each journey, and must be fast: nobody should wait for it.

**One time: the server connects the nodes**

It works as the route planner of your car. A road is cheap, open ground costs double, and it stays away from enemies, water and cliffs. So a way follows a road, and takes a short cut when the road goes too far around.

```text
node 1 ──► node 2          two nodes, at most 2,000 yards apart
        │
        ▼
the cheapest way           road 1, open ground 2, enemies 7, water 12, steep mountain 40
        │
        ├─ it does not arrive ──► no link
        ▼
the shape of a walk        in the middle of the road, in curves, 2 yards from a wall
        │
        ▼
a link                     all points of the way are saved in the database
```

A link that is no better than the way over other nodes goes out again. In dungeons there are no roads: there the search of the bots makes the links.

**Each journey: a bot goes from A to B**

```text
1. Its own search:    A ──────────────────────► B       It arrives? Then the bot walks, and needs no node

2. It does not arrive, or B is on another continent:

   A ─────────► node 1 ═══► node 2 ═══► node 3 ─────────► B
     its own             the saved way,           its own
     search              in short steps           search
```

So a bot can trust a saved way: it goes only where a bot can walk. And a long journey costs the server little: between the nodes the bot only searches a short step at a time, to a point of the saved way 40 yards ahead. So it follows the saved way, but not exactly: it can always correct its way.

| | The links between the nodes | A bot on its way |
|---|---|---|
| **When** | At a start of the server, after `generatenode` | All the time |
| **From where to where** | From node to node | To its goal, or to the first node and from the last one |
| **Its settings** | `TravelNodePathGenerator.Search.` ..., in dungeons `BotPathGenerator.Search.TravelNode.` ... | `BotPathGenerator.Search.World.` ..., and for dungeons, raids and battlegrounds their own |
| **One search** | The whole continent, for the ways to all nodes near by | 1024 pieces of the map, in dungeons and raids more. 592 yards |
| **Searches in a row** | 1, and a second one around steep mountains | 40 |
| **It does not arrive** | No link | One large search. Then the bot chooses something else |
| **The result** | Saved: `playerbots_travelnode_link` and `playerbots_travelnode_path` | Forgotten after the journey |

What each setting does: [how far one search reaches](#how-far-one-search-reaches). They are in chapter 32 of `playerbots.conf`.

> **Which walking maps?** The links that come with the module fit the ready-made maps (`make download-map`) and your own ones (`make playerbot-map`). They were made on own maps, because in dungeons only those mark ground that is too steep to walk.

## The walking map (navmesh)

A bot has no eyes. It has the **navmesh**: a map of all ground where somebody can walk, made of flat pieces that touch each other. The files are the `mmaps`.

- **What is in it:** ground, roads, stairs, bridges, floors of buildings, and water to swim in.
- **What is not:** walls, trees, too steep hills, and everything that **moves**.
- **How a bot uses it:** it searches a way from piece to piece, and gets a list of points to walk to. Longer ways are put together from several searches.

### How far one search reaches

> **Warning: do not tweak this, unless you are 100% sure what you do.** Not these settings, and not the settings of the map generator (`mmaps-config.yaml`). A wrong number can stop the server for a moment for all players, or makes bots give up. Creatures walk on the same maps too. A bot cannot reach a place? [Add one node](#bots-cannot-reach-a-place).

**How it works:** a bot looks at one piece of the map after the other, the most promising ones first, until it is at the goal or has looked at `MaxNodes` pieces. Then it takes the way to the piece that is nearest to the goal, and searches again from there.

All settings are in chapter 32 of `playerbots.conf`. Their names begin with the part of the code that uses them, and then say where they count:

| `Playerbots.` ... | Where |
|---|---|
| `BotPathGenerator.Search.World.` | A bot in the open world. Thousands of bots search there all the time, so it is small and fast |
| `BotPathGenerator.Search.Dungeon.` `.Raid.` `.Battleground.` | A bot there. Arenas count as battlegrounds. Bots that follow you do not use the travel nodes, so the first search looks at more |
| `BotPathGenerator.Search.TravelNode.` | The links between the travel nodes in dungeons, raids and battlegrounds, and where a bot has to swim. Made one time |
| `TravelNodePathGenerator.Search.` | The links between the travel nodes on the four continents. Made one time, without a limit |

| Setting | What it means | Ours | cmangos |
|---|---|---|---|
| `MaxNodes` | How hard one search looks: how many pieces of the map it may look at, from 128 to 65535. **Not a distance.** Each piece needs about 40 bytes of memory, for every map and every copy of a dungeon | Open world 1024, dungeon 3072, raid 4096, battleground 2048, links 1024 | 1024 everywhere |
| `LastTryMaxNodes` | One large search, only at the moment that a bot would give up a journey of its own. It finds a way in about half of the cases, and takes about 5 ms. Not in battlegrounds, and not for bots that follow you. 0 = no such search | 8192 | Does not have it |
| `MaxYards` | The longest way of one search, in yards, from 296 to 1184. With many small pieces it ends sooner. A longer journey goes on with the next search, so with a higher number bots do not come farther | 592 | 592 |
| `MaxSearches` | How many searches in a row for one journey, each from where the last one ended, from 1 to 200 | 40 | 40 |
| `TravelNodePathGenerator.Search.MaxDistance` | How far apart two nodes may be for a link, in a straight line, in yards. In dungeons too. 0 = no limit: about 8 times the work, for hardly any links | 2000 | 2000 |

**What does a higher `MaxNodes` bring?** One search of 6 to 150 yards, with the time in millionths of a second:

| | | 1024 | 2048 | 3072 | 4096 | 8192 |
|---|---|---|---|---|---|---|
| **Open world** | Finds the way | **89.5%** | 93.5% | 94.9% | 95.5% | 96.5% |
| | Time, and the slowest one | **20**, 159 | 29, 338 | 33, 507 | 38, 681 | 54, 1650 |
| **Dungeons** | Finds the way | 91.8% | 94.3% | **94.7%** | 94.8% | 94.8% |
| | Time, and the slowest one | 9, 153 | 12, 299 | **12**, 471 | 13, 654 | 14, 1291 |
| **Raids** | Finds the way | 92.4% | 95.5% | 96.4% | **96.8%** | 97.3% |
| | Time, and the slowest one | 8, 142 | 11, 288 | 12, 436 | **14**, 588 | 16, 1315 |
| **Battlegrounds** | Finds the way | 99.2% | **99.8%** | 99.8% | 99.9% | 100% |
| | Time, and the slowest one | 4, 124 | **5**, 243 | 5, 360 | 5, 502 | 6, 1193 |

Bold is what we use. Measured with a test program on our own walking maps, and for battlegrounds on the ready-made ones. A search that does not find the way is not lost: in the open world the travel nodes help.

- **Why not higher in the open world?** Thousands of bots share one processor core there. In the game, 2048 did not give more finished quests, and the longest wait for one bot went from about 35 to 65 ms.
- **Why not higher in a raid?** When 40 bots follow you to a place that they cannot reach, each of them searches again and again, and each time it is the slowest one.

**What the ground costs** (`TravelNodePathGenerator.Search.Price.`). The links on the continents are made as the route planner of a car does it: the cheapest way wins.

| Setting | Ground | Price of a yard | Higher means |
|---|---|---|---|
| | Road | 1, always | |
| `RoadWithEnemies` | A road with enemies beside it | 1.5 | They leave such a road sooner |
| `Ground` | Open ground | 2: a way follows the road, as long as that is not twice as far | They stay longer on the roads, and the ways get longer |
| `Enemies` | Open ground within 20 yards of an enemy | 7 | A larger way around camps |
| `Water` | Swimming | 12 | They swim less, and walk around a lake |
| | Steep mountain | 40, always | |

> **Do not touch the prices.** One wrong number changes the ways of **all** bots, and you only see it after days. They count after `.playerbots travel generatenode` and a restart, and for a node that you add yourself. The nodes that come with the module are made with these numbers.

**How far away may a node be for a bot?** There is no limit, and so no setting. It takes the 5 nodes that are nearest to it, and the 5 nearest to its goal, as in cmangos. `MaxDistance` is only for making the links.

Did you change a number for the links? Then type `.playerbots travel generatenode` and restart the server.

**The maps decide how large a piece is,** at most 21 yards. An open field has large pieces, so 1024 of them reach far. A city, stairs or a cave has many small ones, so there the same 1024 end much sooner.

- **More exact maps** have more and smaller pieces. The bot walks more nicely, but one search reaches less far.
- **A hole in the maps** cannot be solved with a higher number. The bot only looks longer, and still finds nothing. [Better maps](install-guide-core-map-generation.md#step-5-advised-make-better-mmaps) help.

### Ships, zeppelins and lifts: why a bot teleports

They move, so they are not in the navmesh. The tool of AzerothCore that makes the walking maps leaves them out. The tool of cmangos can make a small navmesh for each ship, so its bots can walk on board. Ours cannot: a bot on a deck would have no ground.

| | What a bot does |
|---|---|
| **Ship or zeppelin** | It walks to the dock, waits until the ship is there, and **teleports to the other dock**. No ship for 10 minutes? Then it teleports anyway |
| **Lift** | It crosses at once |
| **Bots in your group** | They ride along with you, on ships, zeppelins, lifts and the tram |
| **Flights, portals** | As a player: it really flies, and clicks the portal |

No waiting at the dock: `Playerbots.TransportTeleportType = 2`.

## Bots cannot reach a place

**First look what it is:**

| What you see | What helps |
|---|---|
| A bot walks against a wall or through a fence | Better walking maps: `make playerbot-map`. A node does not help |
| Bots walk along a mountain, and give up | **One** node at the pass or the entrance that they miss |
| Bots cannot get out of a cave | One node at the junction in the cave |
| Bots stand on a plateau, an island or a roof | There is no way on foot. A node only helps when there is a portal or a lift |

**Then add the node:**

1. Stand there **on the ground**, for example at the junction in the cave, and type `.playerbots travel addnode my junction`.
2. Look at it with `.playerbots travel show`: are there links to both sides?
3. Send a bot there: type `.gps` at the goal, and whisper a bot that stands outside `go <x>,<y>` with those numbers.
4. Good? `savenode`. Not good? `remnode`.

Add only a few. One node solves it for all bots, and costs nothing. With many of them, all bots walk the same trail. And do not raise `Playerbots.BotPathGenerator.Search.World.MaxNodes` for one place: every bot pays for it.

> Your own nodes stay, also after `generatenode` and after an update of the module.

## Pictures

They are in the folder [travelnodes](https://github.com/hermensbas/mod-playerbots/tree/master/travelnodes):

- `worldmap.webp`: a photo of the whole world, with the ships and portals between the continents. On the left are all numbers of `travel stats`.
- `continent/`: each continent as an `.svg` that you can zoom, and a photo of it.
- `dungeons/`, `raids/` and `battlegrounds/`: one picture for each of them, as `.svg` and as `.webp`.

**White** dot = generated, **green** dot = manual. A way on foot: **yellow** line = on a road, **red** dots = a short cut over open ground, **blue** dots = over the water, **purple** dots = below the ground. **Orange** = a ship or a lift, **pink** = a portal or an entrance, **white, dashed** = the border of a zone.

**To look closer:** download a file and open it in your browser. Turn the wheel of the mouse to zoom, drag the picture, and point at a dot to see its name.

## Tools

| Tool | What it does |
|---|---|
| [Missing node finder](https://github.com/hermensbas/mod-playerbots/tree/master/tools/missing_node_finder) | Reads the log of your server, and tells you which spot needs a node |
| [Node routes image generator](https://github.com/hermensbas/mod-playerbots/tree/master/tools/node_routes_image_generator) | Draws these pictures with the nodes of your server: `make node-images`. For all numbers, first type `playerbots travel stats` in the console |
| [Client map extractor](https://github.com/hermensbas/mod-playerbots/tree/master/tools/client_map_extractor) | Better walking maps: `make playerbot-map` |

## More

- [Queries](advanced-queries.md#travel-nodes) to look into the nodes in the database.
- [How it works in the code](../.agents/docs/systems/travel-nodes.md), for developers: the tables, how links are calculated, and the search for a route.
