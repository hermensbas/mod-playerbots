# Movement: how a bot gets there

This part must be perfect, and it may be complex ([design.md](../design.md)). A player sees every step.

## The parts

| Part | Where | Job |
|---|---|---|
| **Moves** | `MovementActions.cpp`: `MoveTo`, `Move`, `ReachCombatTo`, `Flee` | One walk on this map |
| Following | `MovementActions.cpp`: `Follow`, `FollowActions.cpp` | Stay with the player |
| **Journeys** | `MovementActionsTravel.cpp`: `JourneyTo` | The long way, over zones and continents, step by step |
| Search | `src/bot/behaviour/movement/path/BotPathGenerator` | A path on the walking maps |
| Travel nodes | `src/bot/behaviour/movement/travel/TravelNode` | The long way: links between fixed points, also ships, portals and flights |
| Flying | `MovementActionsTravel.cpp`: `FlyDirect`, `src/bot/behaviour/movement/path/FlightPath` | On an own flying mount |
| Flight master, ships, lifts | `UseTaxi`, `HandleSpecialMovement`, `LeaveTransport` | Transports |
| Mount up | `CheckMountStateAction.cpp` | On and off the mount |
| Stuck | `UnstuckAction.cpp`, the triggers "move stuck", "move long stuck", "movement loop stuck" | The last help |

**Two words, two things:** a **move** (`MoveTo`) is one walk on this map, a **journey** (`JourneyTo`) is the long way
to a goal and is made of many moves. We say journey, not trip.

## Rules

- **cmangos leads.** Compare the complete function before you change one, and say in a comment what is different and
  why.
- **The walking maps decide where a bot can walk.** No tricks around them. A missing way gets one travel node.
- **One search for both.** `BotPathGenerator` finds the way of a bot, and it makes the links between the travel nodes
  (`TravelNode::BuildPath`, `getPathFromPath`). Only the settings differ: `PathSearch.Bot` and `PathSearch.TravelNode`.
  A change of its rules needs new links. The drawing: [wiki](../../../wiki/playerbots-travelnode-system.md#how-a-way-from-a-to-b-is-found).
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
| How hard it looks | 1024, in the last try 8192 | `PathSearch.Bot.MaxNodes`, `PathSearch.Bot.LastTryMaxNodes` | The pieces (polys) of the navmesh that it may look at. Not a distance |
| How hard the travel nodes look | 1024 | `PathSearch.TravelNode.MaxNodes` | The same for the links between the nodes, only while they are made. 8192 makes links that go around camps, but they are longer and many share one trail |
| How long the way is | 592 yards | `PathSearch.Bot.MaxYards`, `PathSearch.TravelNode.MaxYards` | 148 points, one every 4 yards. The core has 74, so 296 yards |
| How many pieces are in the way | 74 | Goes along with `MaxYards`: half of the points | Many small pieces end a way before 592 yards |

In a dungeon the last two grow with the distance, up to 4 times (`ApplyPathScale`). `getPathFromPath` puts up to 40
searches in a row (`PathSearch.Bot.MaxSearches`, `PathSearch.TravelNode.MaxSearches`), so a journey can be much longer.

**The walking maps decide what a piece is.** The generator of the core cuts the ground into squares of 21 yards (80
cells of 0.27 yards), and no piece is larger than its square. An open field has large pieces; a city, stairs or a cave
has many small ones. So the same 1024 reach far on a field, and not so far in a city.

| In `mmaps-config.yaml` of the core | What it changes for the search |
|---|---|
| `verticesPerMapEdge`, `verticesPerTileEdge`, `maxSimplificationError` | How large and how exact the pieces are. More exact means more pieces, so 1024 of them reach less far |
| `walkableSlopeAngle`, `walkableClimb`, `walkableHeight`, `walkableRadius` | Where there is ground at all. No search finds a way over a hole: it looks at all its pieces, and costs the most |

The creatures of the world walk on the same maps. The links of the travel nodes are made on them too, with a
search of their own (`BotPathGenerator::SetTravelNodeGeneration`): after new maps they must be made again
(`generatenode`), and with another number it makes other links. The `Bot` settings change nothing for them.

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
