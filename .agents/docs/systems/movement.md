# Movement: how a bot gets there

This part must be perfect, and it may be complex ([design.md](../design.md)). A player sees every step.

## The parts

| Part | Where | Job |
|---|---|---|
| **Moves** | `MovementActions.cpp`: `MoveTo`, `Move`, `ReachCombatTo`, `Flee` | One walk on this map |
| Following | `MovementActions.cpp`: `Follow`, `FollowActions.cpp` | Stay with the player |
| **Journeys** | `MovementActionsTravel.cpp`: `JourneyTo` | The long way, over zones and continents, step by step |
| Search | `src/bot/pathgenerator/bot/BotPathGenerator` | Real-time pathing for bots: a path on the walking maps, at the moment that a bot wants to go |
| Travel nodes | `src/bot/pathgenerator/travelnode/TravelNode` | The long way: links between fixed points, also ships, portals and flights |
| Flying | `MovementActionsTravel.cpp`: `FlyDirect`, `src/bot/pathgenerator/bot/FlightPath` | On an own flying mount |
| Flight master, ships, lifts | `UseTaxi`, `HandleSpecialMovement`, `LeaveTransport` | Transports |
| Mount up | `CheckMountStateAction.cpp` | On and off the mount |
| Stuck | `UnstuckAction.cpp`, the triggers "move stuck", "move long stuck", "movement loop stuck" | The last help |

**Two words, two things:** a **move** (`MoveTo`) is one walk on this map, a **journey** (`JourneyTo`) is the long way
to a goal and is made of many moves. We say journey, not trip.

## Rules

- **cmangos leads.** Compare the complete function before you change one, and say in a comment what is different and
  why.
- **The walking maps decide where a bot can walk.** No tricks around them. A missing way gets one travel node.
- **Two searches, each for its own job.** `BotPathGenerator` finds the way of a bot, all the time: a balance of speed
  and quality. `TravelNodePathGenerator` makes the links between the travel nodes, one time: the best way, without a
  limit (see [how a link is made](travel-nodes.md#how-a-link-is-made)).
- **Never make one generator with parameters out of the two.** A change for one must not harm the other, and live bots
  must not pay for a question that is not theirs. A feature of the new one that bots should have too becomes a small
  separate part of `BotPathGenerator`, and only after its speed is measured. The reasons and the numbers:
  [the README of the folder](../../../src/bot/pathgenerator/README.md).
- **The navmesh leads, the travel nodes assist.** The direct way goes first, so that each bot finds its own way. See
  [travel nodes](travel-nodes.md).
- **A goal can hang in the air.** A path ends on the ground, and 1 of 60 creatures stands 2 to 5 yards above or below
  it. So `IsReachedBy` decides whether a way arrives at a goal, not `isPathTo` alone.
- **A goal can be on a thing.** No walk goes up the lid of a cauldron. `GetSpotToUse` gives the nearest spot beside it.
- **No teleport as a repair.** A bot that cannot get there ends the journey, and does something else. Find out why.
- **On its own mount a bot plans while it flies,** in parts of 300 yards, without travel nodes. It keeps away from the
  no-fly zones of the game, and from the creatures of `Playerbots.NoFlyZone`. One function decides: `IsFlyingAllowed`.
- **Only one part moves a bot at a time.** Look at `LastMovement` and `IsWaitingForLastMove` before a new order.
- **Never touch the core for it** when the module can do it. Real players and creatures move as before.

## How far one search gets

**Do not tweak these numbers, or `mmaps-config.yaml`, unless you are 100% sure what you do** and measure before and
after. A bot that cannot reach a place needs a better map or one travel node, not a higher number.

| Limit | Default | Setting | What it is |
|---|---|---|---|
| How hard it looks | 1024. In a dungeon 3072, a raid 4096, a battleground 2048. In the last try 8192 | `BotPathGenerator.Search.World.MaxNodes`, the same of `Dungeon`, `Raid`, `Battleground`, and `LastTryMaxNodes` | The pieces (polys) of the navmesh that it may look at. Not a distance |
| How hard the travel nodes look | The whole continent, in a dungeon 1024 | None, in a dungeon `BotPathGenerator.Search.TravelNode.MaxNodes` | The same for the links between the nodes, only while they are made |
| How long the way is | 592 yards | `BotPathGenerator.Search.World.MaxYards`, `BotPathGenerator.Search.TravelNode.MaxYards` | 148 points, one every 4 yards. The core has 74, so 296 yards |
| How many pieces are in the way | 74 | Goes along with `MaxYards`: half of the points | Many small pieces end a way before 592 yards |

In a dungeon the last two grow with the distance, up to 4 times (`ApplyPathScale`). `getPathFromPath` puts up to 40
searches in a row (`BotPathGenerator.Search.World.MaxSearches`, `BotPathGenerator.Search.TravelNode.MaxSearches`), so a journey can be much longer.

**Dungeons, raids and battlegrounds have numbers of their own** (`PlayerbotAIConfig::GetPathSearch`), and the arenas have those
of the battlegrounds. Different from cmangos on purpose. Bots that follow a player do not use travel nodes there, and do not
make the last try (`FindWayWithLastTry` is only for journeys of their own, and never in a battleground). So the first search
must find the way. In the open world a higher number costs too much: thousands of bots search there, and a plan of a journey
always uses its whole limit.

**The walking maps decide what a piece is.** The generator of the core cuts the ground into squares of 21 yards (80
cells of 0.27 yards), and no piece is larger than its square. An open field has large pieces; a city, stairs or a cave
has many small ones. So the same 1024 reach far on a field, and not so far in a city.

| In `mmaps-config.yaml` of the core | What it changes for the search |
|---|---|
| `verticesPerMapEdge`, `verticesPerTileEdge`, `maxSimplificationError` | How large and how exact the pieces are. More exact means more pieces, so 1024 of them reach less far |
| `walkableSlopeAngle`, `walkableClimb`, `walkableHeight`, `walkableRadius` | Where there is ground at all. No search finds a way over a hole: it looks at all its pieces, and costs the most |

**The maps have versions, and a server refuses others.** `make start` says it when they are too old. The builder is in
the core, in `src/common/Navigation`, with our repairs in
`TileRepairs`: steep ground is marked (`NAV_GROUND_STEEP`), ground wins over water, and spiral ramps stay in one piece.
Only maps that somebody made with our core have them (`make playerbot-map`, `make client-map`).

- **Some ground is closed for everybody** (`Map::IsImpassable`). That ground has no walking map, a bridge or a house on it
  does. What moves without a walking map must ask itself: jumps, knockbacks and a dive use
  `BotPathGenerator::EntersImpassable`. It counts all that is above the lowest ground of such a piece, so also a bridge.
  A bot far out at sea does not ask: a straight line is its last way out.
- **The deep sea has no walking map,** not for its surface and not for its floor. A bot out there swims in a straight line
  to a goal within 225 yards (`BuildPathFromOpenSea`).
- **Water is a set of marks, not one value.** Deep sea is `OCEAN` and `DARK_WATER` together: test with `&`, never with
  `==` or a `switch`.

The creatures of the world walk on the same maps. The links of the travel nodes are made on them too, with a
search of their own (`TravelNodePathGenerator`, and in dungeons `BotPathGenerator::SetTravelNodeGeneration`): after new
maps they must be made again (`generatenode`). The `Bot` settings change nothing for them.

## From the plan to the step

**A bot does not walk along its plan.** The plan only says where to go next (`DispatchMovement`):

```text
the plan:   A ─────────────────────────────────────────────► B     all points, over nodes or not
                        │
                        ▼
the move:   the bot ──────────► a goal on the plan, 40 yards ahead (STEP_DISTANCE in TravelNode.cpp)
                 its own search makes the way to it, and that is what players see
```

- **A change of the plan or of a link hardly shows in the game** when the goal is far ahead: on the links along the
  roads a bot is on a road for 5% of its way with goals 150 yards ahead, 9% with 75 and 17% with 40 (calculated).
- **How a bot turns, and how near it is to a wall,** comes from the short search of the move. A search takes the
  shortest line, so `MoveShaper` moves each bend away from its wall and makes a curve of it. It never moves a bend into
  water or to enemies.
- **Different from cmangos on purpose:** there the goal is 150 yards ahead (`ReactDistance`). A bot thinks again after
  20 yards at the latest (`WaitForReach`), so the rest of that search was for nothing. With 40 yards the most bots
  arrived in the game, and the bots needed less time. The maintainer wants no setting for it.
- **Never let a bot walk its saved points one after the other.** It was fast and looked good in a test, and the owner
  said no: a bot must be able to correct its way at each step.
- **Each move is asked for twice,** by `DispatchMovement` and then by `PointMovementGenerator` of the core. The second
  time `BotPathGenerator::UseLastWay` gives the same result, when it is the same move within 50 ms.

## What a search costs

One core does all bots and players of a continent, one after the other, and nobody can interrupt a search. Measured
with the real Detour in a program of its own, so without the questions for the height of the ground:

| | Time |
|---|---|
| A move of up to 150 yards | 0.06 ms |
| A move of 6 to 60 yards, on the server | 0.012 ms on a continent, 0.016 ms in a dungeon |
| The plan of a journey, up to 40 searches | 0.6 ms |
| `FloodPocket`: is the goal in a closed pocket? | 1.6 ms the first time, because for a normal goal it walks over 16,384 polys. Then 0.03 ms: `WorldGround` remembers it |

**Tried on the same ways. Do not do it again without a new reason:**

| Idea | What came out |
|---|---|
| Fewer, but larger searches for the plan | More journeys arrive, but with 2,048 polys it takes 1.7 times as long, with 4,096 2.9 times, with 8,192 4.6 times |
| Walk straight on without a search when the line is free | Faster, but only because the bots walked past enemies. Without enemies and water on the line only 3 to 4% of the moves are left, and nothing is won |
| First ask whether the goal is in a pocket, then search | Nothing is won, and ways that end right beside a pocket are lost |
| The search of the travel nodes for live bots | 6 to 8 times as slow |

**What does help:** a goal 40 yards ahead, lower prices for all ground (`PRICES_OF_MOVE`, `PRICES_OF_PLAN`, see
[the traps](../traps.md#the-walking-map-and-detour)), `MoveShaper`, and a memory for `FloodPocket`. All numbers:
[which search is better](../../../src/bot/pathgenerator/README.md#which-search-is-better).

## Prove it

Compiling says nothing here. Look at it, and count it:

| | |
|---|---|
| One bot | `nc +debug move`, and `.playerbots travel show` for the nodes |
| All bots | `.playerbots rndbot stats`: journeys that take too long, journeys without a way, bots that stand still |
| The log | "no path to its destination", "the journey takes too long", with the last step of the bot. "It changes its mind" is no mistake: 1 of 10 does so when the time is over, as in cmangos |
| Missing nodes | `tools/missing_node_finder` reads the log |

Compare the same number of bots over the same time, before and after. Test on foot, on a mount, in water, on a ship, in
a city with floors, and in a cave.
