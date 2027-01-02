# Travel nodes: help for a long journey

**The navmesh leads, the travel nodes assist.** A bot finds its own way over the navmesh, from where it stands to where
it wants to go. That keeps movement alive: another start, another goal or another situation gives another way. The
nodes only help where that does not arrive, on long journeys, and to another map or continent.

The way **between** two nodes may follow a road, as a human would walk. But never add many nodes to build a network of
roads: then bots walk from node to node in place of their own way, all on the same trail, and that looks like a machine.

**Most journeys need no node:** about 11 of 100 use one. But those are the long ones, with 44% of all yards on foot. Up
to 250 yards it is 2 of 100, over 2,000 yards about 70 of 100
([all numbers](../../../src/bot/pathgenerator/README.md#how-often-bots-use-the-travel-nodes)).

For owners of a server, with the commands and pictures: [the wiki](../../../wiki/playerbots-travelnode-system.md). How
a bot moves at all: [movement](movement.md). The code: `src/bot/pathgenerator/travelnode/`.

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
   The time limit of the journey counts this way (`GiveTimeForWay`), and not the straight line as in cmangos. With
   the same links, 92% of the journeys over nodes arrive with it, and 88% without.
5. **Is walking still faster** than a flight or a ship? Then it walks (`IsWalkFaster`).
6. **No way at all:** the move fails and is counted. From a roof or a tent beside its goal, where it landed with its
   mount, the bot jumps down (`JumpDown`). Before it gives up, it does one larger search (`FindWayWithLastTry`). Then it
   chooses another goal. It is never teleported as a repair.

A way arrives when it ends within reach of the goal and no wall or floor is in between (`WorldPosition::IsReachedBy`):
a chest stands on a table, and a plant grows on a rock.

The way is a list of points with a type: walk, area trigger, portal, ship, flight. `HandleSpecialMovement` does each
one that is not a walk. **On foot the bot does not follow it point by point:** it takes a goal on it, 40 yards
ahead, and searches its own way to that goal ([movement](movement.md#from-the-plan-to-the-step)).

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
| `addManualNodes` | Those that stand in the code: of cmangos, and ours at places that bots did not reach |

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

**One node for everybody** goes into `addManualNodes`, so that each `generatenode` makes it again. First prove that it
helps: how many quest places around it can a bot reach from their 5 nearest nodes, before and after? No connection may
get lost. Put it where no enemies stand, and where nodes around it can link to it. A calculation alone is no proof: one
node in a crater brought 7 more quest places in reach on paper, and in the game no more bots arrived there.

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

`generateWalkPathMap` takes each node with all others up to 2,000 yards away (`TravelNodePathGenerator.Search.MaxDistance`, but
always 2,000 for a node that a game master adds while people play), and `TravelNode::BuildPath` tries the walk:

**On the four continents** (`TravelNodeWays`) a link is the way that a human would take. It works as the route planner
of a car: each ground has a price, and the cheapest way wins.

| Ground | Price of a yard | Who finds it (`TravelNodeTerrain`) |
|---|---|---|
| Road | 1 | The table `playerbots_travelnode_road`: points in the middle of each road, from the textures of the game client (`tools/road_finder`) |
| Open ground | 2 | So a way follows a road as long as it is not twice as long |
| Road with enemies beside it | 1.5 | The creatures of the world database, 20 yards around each |
| Enemies | 7 | The same. A patrol counts on its whole path, every 10 yards: patrols often walk on roads |
| Water | 12 | The walking map |
| Steeper than 50 degrees | 40 | The shape of the walking map. A player slides down there, and not all maps mark it |

**The prices of open ground, enemies, a road with enemies and water are settings** (`TravelNodePathGenerator.Search.Price`). Do not
change them without a full test: they count for all ways at once. The road is 1, because only the relation counts, and steep
ground stays in the code.

1. **`TravelNodePathGenerator` searches the ways** from a node to all nodes around it at once. Small searches in a row
   end in dead ends, and that made spikes in the ways. It goes over more than 6 yards of ground that is too steep? Then
   it searches the best way around that ground.
   - `GroundNet` is the walking map of the whole continent as a net: its polys, and the borders between them. Detour
     looks at 65,535 polys in one search at most, and in Kalimdor 1 of 5 searches needed more.
   - `GroundSearch` searches over that net (Dijkstra). It has no limit, so it always finds the cheapest way.
2. **It finds none?** Then the search of the bots tries it, because that one can also swim from the open sea, dive, and
   go on over a small gap in the ground. Only where that can help (`CanHaveOtherWay`): a node is not on the ground, or
   there is such a gap near both nodes.
3. **`LinkNet` takes the links out that only lie next to others:** when the way over other nodes costs less than 20%
   more, in each direction that the link goes. It counts the price and not the yards, or a straight way on a road would
   lose against one through the grass. A new node with `linked = 0` gets its links by the same rule at the next start,
   and the links that were there before stay (`LinkNewNodes`).
4. An old link comes back when there is no other way between its nodes (`RestoreNeededLinks`), but only when it still
   goes from node to node (`GetWayOfOldLink`). cmangos has no such step: it begins with empty tables.
5. **`WayShaper` gives each way that stays the shape of a walk:** to the middle of the road, in curves, 2 yards from a
   wall. A point moves only when the lines to its neighbours stay free. At the end the points on a straight line go out,
   so that the saved ways are small.

The marks for all this are on the walking map itself, in areas that only this search knows, and they go away when the
links are ready. So bots and creatures never see them. The same trail goes there and back.

**In dungeons, raids and battlegrounds** there are no roads. The search of the bots makes the
link, it goes around camps (`SetMobAvoidArea`), `EdgeDistance` moves the points off the walls, and `cropUselessLinks`
takes the useless ones out. A node that a game master adds while people play gets its first links in that way too. The
next start of the server makes them again.

The points of a way over water lie a little above the surface. So ask `WorldPosition::IsSwimPlace` how far a bot swims,
not `isInWater`: with that one, and in cmangos, nearly all swimming counts as running.

The other links need no walk. The type is in the table:

| Type | | Found by |
|---|---|---|
| 1 `walk` | The path above | `TravelNodeWays`, or `BotPathGenerator` |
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

**On which walking maps?** The downloaded ones do not mark ground of 50 to 60 degrees. On the continents that makes no
difference: `TravelNodeTerrain` finds it itself. In dungeons it does, so make the set of the module on own maps
(`make playerbot-map`).

**Before a push of new nodes, check each node.** The numbers of `travel stats` do not show a wrong one. A node is wrong
when:

- it has no link, or no ground and no water within 2 yards,
- there is less than 1.8 yards of room above it,
- it is the entrance of an area trigger, and does not stand inside it.

**And each way:** no step between two of its points may be longer than 11 yards (`TravelPath::MAX_HOP_SQ`), or a bot
ends its step there. Start the server with the new set and look at the line "walk path ends trimmed": more than a few
dozen are a fault of the set. And no step may go over a cliff. At the end of `generatenode` the server counts both
(`CheckWalks`), and writes an error when it is more than 5 of 1,000. A way with a cliff that nobody can explain? Follow
one of them point by point: our guess (jumps) was wrong, it were winding stairs in towers.

Only the stops of ships and lifts hang in the air. Then compare with the old set: each place that a bot could reach must
still have a node that it can reach. And generate twice: the nodes must stay the same. Less than 1 of 100 links
differs each time, because two ways are equally good.

A wrong manual node is corrected in the update with the new set, a wrong generated one in the generator. Name a manual
node that goes out in that file, or it comes back as a node of the owner.

Then draw new pictures with `make node-images`. They come in a new folder in `travelnodes/`, with the date and the time.
Git ignores those folders, except the one of the nodes of the module: put the new folder in its place, and its name in
`travelnodes/.gitignore`. And copy its `worldmap.webp` to `travelnodes/`: the README shows it.

**Measure again how many journeys arrive,** after each change of the nodes, the links, the search or the time limit of a
journey, and before the push. The numbers are in three places, and must be the same in all of them:

1. The first page of the project, under the world map: the whole table.
2. The README of `pathgenerator`: the same table, with all conditions
   ([how many bots reach their destination](../../../src/bot/pathgenerator/README.md#how-many-bots-reach-their-destination)).
3. The wiki, without the counts
   ([which way a bot takes](../../../wiki/playerbots-travelnode-system.md#which-way-does-a-bot-take)).

Measure it as that chapter describes, or the new numbers cannot be compared:

- Free bots, and not the same journeys on two servers: that test has a strict time limit, and only compares links.
- Arrived / (arrived + died first + took too long + found no way). Write down how many did something else first.
- Leave out everything below 50 yards: 9 of 100 "journeys" began at their goal already.
- With the code and the links that you push, not with an earlier state.

The numbers on the world map are those of `travel stats` (`TravelNodeMap::GetReport`): `report.py` of the tool counts
them again from the database. Change both together.
