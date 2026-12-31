# Travel nodes: help for a long journey

**The navmesh leads, the travel nodes assist.** A bot finds its own way over the navmesh, from where it stands to where
it wants to go. That keeps movement alive: another start, another goal or another situation gives another way. The
nodes only help where that does not arrive, on long journeys, and to another map or continent.

So never build a network of roads out of nodes. Then all bots walk the same trail, and that looks like a machine.

For owners of a server, with the commands and pictures: [the wiki](../../../wiki/playerbots-travelnode-system.md). How
a bot moves at all: [movement](movement.md). The code: `src/bot/behaviour/movement/travel/TravelNode`.

## Why nodes are needed

One search has [limits](movement.md#how-far-one-search-gets), and the next one goes on from where it ended. Behind a
mountain that is often a dead end: from Northshire to Stormwind each first step goes the wrong way. And no search finds
a ship, a portal or a flight.

```
start ── navmesh ──> [node] ── link ──> [node] ── ship ──> [node] ── link ──> [node] ── navmesh ──> goal
```

| Word | What it is | Table |
|---|---|---|
| **Node** | A place that is worth to go to or to come past: an inn, a dock, the entrance of a cave | `playerbots_travelnode` |
| **Link** | "You can go from this node to that one." It goes one way, and has a cost | `playerbots_travelnode_link` |
| **Path** | The points of a walking link, one after the other | `playerbots_travelnode_path` |
| **Route** | The nodes of one journey. Searched for each journey, never stored | |

## How a journey uses them

`JourneyTo` asks `ResolveMovePath`:

1. **It still has a way** to the same goal? It goes on with that one.
2. **The goal is near** (`SightDistance`): only the navmesh.
3. **Farther:** `TravelNodeMap::getFullPath` first tries the navmesh alone, with up to 40 searches in a row
   (`BotPathGenerator`). Does it arrive within 10 yards? Then that is the way, and **no node is used**.
4. **It does not arrive, or the goal is on another map:** `getRoute` takes nodes near the start and near the goal, and
   searches the cheapest route between them (A*). The walk to the first node and from the last one is a fresh navmesh
   path of this bot.
5. **Is walking still faster** than a flight or a ship? Then it walks (`IsWalkFaster`).
6. **No way at all:** the move fails and is counted. From a roof or a tent beside its goal, where it landed with its
   mount, the bot jumps down (`JumpDown`). Before it gives up, it does one larger search (`FindWayWithLastTry`). Then it
   chooses another goal. It is never teleported as a repair.

A way arrives when it ends within reach of the goal and no wall or floor is in between (`WorldPosition::IsReachedBy`):
a chest stands on a table, and a plant grows on a rock.

The way is a list of points with a type: walk, area trigger, portal, ship, flight. `HandleSpecialMovement` does each
one that is not a walk.

## Why bots do not all walk the same way

| | |
|---|---|
| Where it starts and ends | Each journey is searched from the place of the bot. At the goal it takes a random spot beside it |
| Which goal | One of the nearest places of a quest, by chance |
| Which way round | On a journey of 2,000 yards or more it draws: the shortest way, over a town, over a town farther away, or with a flight master (`RouteProbWeight`, `NewRpgHelpers::ChooseRoute`) |
| Who it is | The cost of a link depends on its level and the enemies on the way, its side, its money, the flights that it knows, and whether it walks on water |
| What happens | A fight, a stop on the way, or a quest giver: after that it searches again |

Keep it like this. When you want bots to walk more nicely, look at the navmesh and at these choices, not at more nodes.

## Where nodes come from

`TravelNodeMap::generateNodes` reads the data of the game:

| Function | Nodes |
|---|---|
| `generateStartNodes` | Where each race begins |
| `generateNpcNodes` | Innkeepers, flight masters, spirit healers, bosses |
| `generateAreaTriggerNodes` | Both sides of the entrance of a dungeon or a cave |
| `generateTransportNodes` | Each stop of a ship, zeppelin, tram or lift, with a dock beside it |
| `generatePortalNodes` | Both sides of a portal that you click |
| `generateZoneMeanNodes` | One in the middle of each area |
| `addManualNodes` | A few that stand in the code |

Two within 5 yards become one. Creatures and portals of an event do not count: they are not always there.

- **A node stands where a bot can stand.** `SnapToGround` puts it on the walking map, `SnapToWater` at the surface of a
  lake. No ground near it? Then there is no node: nobody can go to a dragon in the air. Only the stops of ships and
  lifts hang where the ride stops: their dock is on the ground.
- **An entrance** is an area trigger, and its middle often hangs high in the air: at the raid entrance of Ulduar 75
  yards. The bot must stand *inside* the trigger, so the node is on the ground in there (`FindGroundInTrigger`). A
  trigger without ground has no node: it catches who falls down, or belongs to an arena. Only a dungeon always keeps its
  way out.
- **The middle of an area** is the place nearest to it from which a bot can walk away (`HasWayOut`), and not a room
  without a door.
- **A generated node without any link goes out** at the end (`RemoveNodesWithoutLinks`): no bot can use it.
- **In a dungeon** the generator needs the height of the ground too, and no copy of the dungeon exists yet. So
  `WorldPosition::getMap` gives the base map while the nodes are made (`IsGenerating`).
- **A lift** stops where it stands still. Some still move a few hundredths of a yard while they wait (Shattrath, the
  Stormspire), so less than 0.1 yards in a second counts as well (`generateElevatorNodes`). What moves less than 12.5
  yards up or down is no lift, but a door, a gate or a pump (`GetLiftAnimation`).

**By hand,** for one place that bots cannot reach: the commands and the steps are in
[the wiki](../../../wiki/playerbots-travelnode-system.md#bots-cannot-reach-a-place). `tools/missing_node_finder` reads
the log and says where one is needed.

**The origin.** `playerbots_travelnode.origin` is `generated` or `manual` (`TravelNode::IsManual`).

- **`manual`:** from `addnode`, or from the set of cmangos when the generator cannot make it (teleports in instances,
  battlegrounds). Nothing ever moves or removes one, only `remnode`.
- **`generated`:** `generatenode` moves it to its place in the game data (`RemoveDoubleNodes`), but never into the air,
  and removes it when nothing is there any more (`RemoveStaleNodes`). The middle of an area only moves when no bot can
  go there, and stays unless another one is within 50 yards. An old node takes the place of one new node: a town can
  have two flight masters with the same name. A part of the generator that looks up an existing node itself must put it
  in `foundNodes`, or the node is removed.
- **Nobody loses nodes in a crash:** `saveNodeStore` writes all of them in one transaction. So the three tables must
  stay InnoDB.
- **An update with a new set of nodes** may only delete the rows with `generated`. The manual ones get a new number
  behind the last one of the set, and `linked = 0`: the next start makes their links.

## How a link is made

`generateWalkPathMap` takes each node with all others up to 2,000 yards away (`PathSearch.TravelNode.MaxDistance`, but
always 2,000 for a node that a game master adds while people play), and `TravelNode::BuildPath` tries the walk:

1. **`BotPathGenerator` calculates the path,** the same search and the same rules that a bot uses when it walks: no
   steep ground, no lava, water only when it must. So a link is only a promise that a bot can keep.
2. It goes around camps of enemies: the ground within 50 yards of them costs more, and within 20 yards much more
   (`SetMobAvoidArea`).
3. Did it arrive? Then the link and its points are saved, and also the way back. When only one direction works, the
   other one is that path turned around.
4. Too steep, too short for the distance, or not arrived: no link.
5. **`EdgeDistance` moves the points off the walls and the cliffs,** where there is room. A search takes the shortest
   line, so it cuts each corner on the edge of the walking map, half a yard from the wall. Then it brings each point
   between its neighbours, or a bot would sway. Not in cmangos. Only here: the own path of a bot is not moved.
6. A link that is no better than the way over a third node goes out again (`cropUselessLinks`). That keeps the search
   fast.
7. An old link comes back when there is no other way between its nodes (`RestoreNeededLinks`), but only when it still
   goes from node to node (`GetWayOfOldLink`). cmangos has no such step: it begins with empty tables.

The points of a way over water lie a little above the surface. So ask `WorldPosition::IsSwimPlace` how far a bot swims,
not `isInWater`: with that one, and in cmangos, nearly all swimming counts as running.

The other links need no walk. The type is in the table:

| Type | | Found by |
|---|---|---|
| 1 `walk` | The path above | `BotPathGenerator` |
| 2 `portal` | An area trigger | The data of the game |
| 3 `transport` | Ship, zeppelin, tram, lift | The data of the game |
| 4 `flightPath` | Flight master | The flights of the game |
| 5 `teleportSpell` | Hearthstone, teleport of a mage | Made for one search, never stored |
| 6 `staticPortal` | A portal that you click | The data of the game |

`generatenode` makes these new too (`RemoveLinks`), or an old portal with a wrong goal would stay for ever. Only a
portal or a ride of a manual node that is not in the data of the game comes back (`RestoreManualLinks`).

From one node to another there is only one link. A flight takes the place of a walk, but not of the only way on foot.
The core starts a flight only at the taxi point nearest to the flight master. So the others get no link
(`generateTaxiPaths`).

`getCost` says what a link costs for this bot, in time. `-1` = not for this bot: too low for Northrend, the wrong side,
an unknown flight, a portal with a condition, a flight master that is not there.

**An inn or a flight master can be missing for a bot.** Some areas look different before and after a quest: in the
Shadow Vault are only enemies until "If He Cannot Be Turned" is done. Ask `TravelMgr::IsThere` before you send a bot to
an NPC from the data. `GetTeleportLocations`, `GetNearestInn` and `GetNearestFlightMasterInfo` do it already.

## Threads

Routes are searched in the threads of all maps at the same time, under a shared lock (`m_nMapMtx`). Only `addnode` and
`remnode` change the graph: in the world thread, with the exclusive lock. `generatenode` only stores a request, and the
next start of the server does the work before any map runs. So never add a node or a link while a bot searches
([core](core.md)).

## A bot does not get there

First look what it is: the walking map, a missing node, or a place without a way on foot. The table is in
[the wiki](../../../wiki/playerbots-travelnode-system.md#bots-cannot-reach-a-place). `partial-fallback` in `debug move`
means that it follows a way that does not arrive: look at the reason behind it.

**Make the set of the module on own walking maps** (`make playerbot-map`). The downloaded ones do not mark ground of 50
to 60 degrees: on those, 11,900 steps of the ways went up a cliff that no player can climb, and one in five links led
over a place without a connection on own maps. The other way round it fits.

**Before a push of new nodes, check each node.** The numbers of `rndbot nodes` do not show a wrong one. A node is wrong
when:

- it has no link, or no ground and no water within 2 yards,
- there is less than 1.8 yards of room above it,
- it is the entrance of an area trigger, and does not stand inside it.

Only the stops of ships and lifts hang in the air. Then compare with the old set: each place that a bot could reach must
still have a node that it can reach. And generate twice: the nodes must stay the same. About 3 of 100 links differ each
time, because two ways are equally good.

A wrong manual node is corrected in the update with the new set, a wrong generated one in the generator. Name a manual
node that goes out in that file, or it comes back as a node of the owner.

Then draw new pictures with `make node-images`. They come in a new folder in `travelnodes/`, with the date and the time.
Git ignores those folders, except the one of the nodes of the module: put the new folder in its place, and its name in
`travelnodes/.gitignore`. And copy its `worldmap.svg` and `worldmap.webp` to
`travelnodes/`: the README shows them. The second one needs Chrome or Chromium on the computer.

The numbers on the world map are those of `rndbot nodes` (`TravelNodeMap::GetReport`): `report.py` of the tool counts
them again from the database. Change both together.
