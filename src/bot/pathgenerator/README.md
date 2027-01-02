# Navigation: how bots find their way

| You want to know | Chapter |
|---|---|
| How it works, and why there are two generators | [Two generators](#two-generators-two-jobs) · [the folders](#the-folders) · [the rules](#the-rules) |
| How a bot takes its steps | [How a bot walks](#how-a-bot-walks) |
| How the ways between the travel nodes are made | [How the links are made](#how-the-links-are-made) |
| Whether it works | [How often bots use the travel nodes](#how-often-bots-use-the-travel-nodes) · [How many bots reach their destination](#how-many-bots-reach-their-destination) |
| Why it is built like this | [Which links are better](#which-links-are-better) · [Which search is better](#which-search-is-better) · [What a search costs](#what-a-search-costs) · [The large search for live bots](#the-large-search-for-live-bots) |
| How to test a change | [How we measure](#how-we-measure) |
| What is not solved | [Known limits](#known-limits) |

## Two generators, two jobs

| | BotPathGenerator (old) | TravelNodePathGenerator (new) |
|---|---|---|
| **Its job** | **Real-time pathing for bots:** the way of one bot from A to B, at the moment that it wants to go | The paths (links) between the travel nodes |
| **When it runs** | All the time, for thousands of bots, while people play | One time, after `.playerbots travel generatenode` and a restart, before anybody plays |
| **Its goal** | A balance of speed and quality | The best way, speed comes second |
| **What is good** | Fast, so that no player and no bot has to wait | As a human walks: on roads, in curves, away from enemies, no steep mountains |
| **How far it looks** | 1,024 pieces of the map for one search, 3,072 in a dungeon, 4,096 in a raid, 2,048 in a battleground, 8,192 for the last try | The whole continent, as far as it needs |
| **Who follows the way** | One bot, one time | All bots, again and again |

**They work together:**

```
a bot wants to go somewhere
   |
   +-- BotPathGenerator: can I walk there myself? -- yes --> it walks its own way
   |
   +-- no, or a flight, ship or portal is needed
          |
          +--> BotPathGenerator: to the first travel node
          +--> from node to node: the paths (links) that TravelNodePathGenerator made before
          +--> BotPathGenerator: from the last travel node to the goal
```

**Why not one for both?** It would be wrong for both. With the new one, live bots would be 6 to 8 times as slow, with a
risk of stutter. With the old one, all bots would walk the same bad ways for months: through camps of enemies, and with
sharp corners.

**Why not one generator with parameters?**

- **No change may harm the other one.** A change of the search for the travel nodes can never make the search of live
  bots slower or different.
- **No loss of speed.** Each "is this for a bot or for a travel node?" inside the search would cost time, for thousands
  of bots, all the time.
- **No mistakes.** With one wrong parameter, live bots would do the slow search, or the travel nodes would get the worse
  ways.
- **Easy to test.** Who changes one of them mostly has to test only that one.

Only what is really the same for both is shared, and that is very little: `NavMarks`.

**One thing to remember:** the links in dungeons, and a few on the continents, come from the BotPathGenerator. So after
a change there, the next `generatenode` can make other links in those places.

## The folders

`src/bot/pathgenerator/`: what both generators use.

| File | What it does |
|---|---|
| `NavMarks` | Marks ground on the walking map, such as "near enemies". A search then goes around it |

`src/bot/pathgenerator/bot/`: real-time pathing: how a bot moves itself, from where it stands.

| File | What it does |
|---|---|
| `BotPathGenerator` | **On the ground and in the water:** the way from A to B, on foot, on a mount or swimming. No steep ground, no lava, no slime, and never in a straight line through a wall. When one search does not arrive, the next one goes on from its end. It also finds the nearest place where a bot can stand, and the spot beside a thing that it wants to use |
| `MoveShaper` | **The shape of a walk:** moves each bend up to 4 yards away from its wall, and walks around it in a curve |
| `WorldGround` | Remembers which ground hangs together with the rest of the world, so that nobody has to search for that twice |
| `FlightPath` | **In the air, on its own flying mount:** above the ground, trees and houses, and around the places where nobody may fly. It also finds the place to land: for a goal in a cave, that is the entrance |
| `JumpArc` | **Jumping, falling and being knocked back:** where the bot comes down, how long that takes, and how deep it falls. No jump into a wall, into lava or too deep |

A flight with a flight master, a ship, a lift and a portal are not here: those are links between travel nodes.

`src/bot/pathgenerator/travelnode/`: the travel nodes, and the paths (links) between them.

| File | What it does |
|---|---|
| `TravelNode` | The nodes, the links and the routes over them: on foot, flight masters, ships, lifts, portals. It also saves and loads them |
| `TravelNodeWays` | Makes all ways on foot of one continent, with the files below |
| `RoadMap` | Where the roads are |
| `TravelNodeTerrain` | Marks roads, enemies and steep ground while the links are made, and takes the marks away again |
| `TravelNodePathGenerator` | Searches the best paths from a travel node to all nodes around it, with the two files below |
| `GroundNet` | The walking map of a whole continent as a net: each piece of ground, and where it touches the next one |
| `GroundSearch` | Searches over that net. It has no limit, so it always finds the cheapest way |
| `LinkNet` | Takes the links out that nobody needs |
| `WayShaper` | Gives a way the shape of a walk: in the middle of the road, in curves, away from walls |
| `EdgeDistance` | Keeps the other ways away from walls and cliffs: those in dungeons and raids, and the few that the BotPathGenerator finds on a continent |

## The rules

- **The order of importance:** bots arrive, then speed, then walking like a human.
- **A change for the travel nodes** may cost time, but never quality. The search for them has no limit: it runs one
  time, so it may look as far as it needs.
- **A change for live bots** must stay fast: each search takes time from all players and bots on that continent.
- **The two never become one.** When live bots get a feature of the new generator, it goes into the BotPathGenerator as
  a small separate part, and only after its speed is measured.
- **A bot never walks along saved points.** It searches each step itself, so it can always correct its way.
- **Dungeons, raids and battlegrounds** have no roads. There the BotPathGenerator also makes the links.

## How a bot walks

```
1  the plan     the whole way to the goal: its own search, or a route over the travel nodes
2  the step     a goal on that plan, 40 yards ahead
3  the search   its own way to that goal, from where it stands now
4  the shape    bends move away from the wall, and become a curve
5  the walk     after 20 yards at the latest it thinks again: back to 2
```

| | How | Why |
|---|---|---|
| **The next goal is 40 yards ahead** | `STEP_DISTANCE` in `TravelNode.cpp` | It thinks again after 20 yards, so most of a longer search is for nothing. And it stays near the way that it planned |
| **The search goes straight to the goal** | All prices are lower: times 0.7 for a move, 0.5 for the plan of a journey | A lower price pulls the search forward, so it looks at less ground |
| **Bends have room** | `MoveShaper` keeps it up to 4 yards away from a wall. In a narrow place it goes through the middle | A search takes the shortest line: it touches each corner, and turns sharp there |
| **Nothing is searched twice** | The core asks for the same move again, and gets the first result | Each search costs time |
| **It remembers which ground is connected** | `WorldGround` | To see that a goal is not in a closed pocket, a search walks over 16,384 pieces of the map |

What the limits are, and what they mean: [movement](../../../.agents/docs/systems/movement.md#how-far-one-search-gets).

## How the links are made

It works as the route planner of a car: each ground has a price, and the cheapest way wins.

| Ground | Price of a yard |
|---|---|
| Road | 1 |
| Road with enemies beside it | 1.5 |
| Open ground | 2 |
| Enemies, and the paths of patrols | 7 |
| Water | 12 |
| Steeper than 50 degrees | 40 |

```
mark the ground  ──>  search from each node  ──>  take out the links   ──>  give each way  ──>  save
roads, enemies,       to all nodes around it,     that only lie next        its shape
steep ground          without a limit             to others
```

- **Without a limit,** because it matters: with a limit of 65,535 pieces of the map, 1 of 5 searches in Kalimdor did not
  find the best way.
- **Does the best way climb a mountain?** Then it searches the best way around it.
- **One search finds the ways to all neighbours at once.** The BotPathGenerator is only asked where it can help: it can
  also swim from the open sea, and dive.

Each step in detail: [how a link is made](../../../.agents/docs/systems/travel-nodes.md#how-a-link-is-made).

**What it costs,** on a server with 24 threads and self-made walking maps, only during the start after `generatenode`:

| | |
|---|---|
| The whole start | 1.5 to 2 minutes |
| Of this: search all ways | 30 s |
| Of this: take out the links that nobody needs | 4 s |
| Of this: give the ways their shape | 1 s |
| Memory, at most | 9 GB. The top comes at the end, when the links are saved in the database |

## How often bots use the travel nodes

A bot first searches its own way. It only takes the travel nodes when its own search does not arrive, or for a flight, a
ship or a portal. So the longer the journey, the more often it uses them:

| Length of the journey | Share of all journeys | Uses travel nodes |
|---|---|---|
| 50 to 250 yards | 63% | 2.3% (+-0.4) |
| 250 to 500 yards | 15% | 7.0% (+-1.0) |
| 500 to 1,000 yards | 10% | 17.5% (+-1.7) |
| 1,000 to 2,000 yards | 5% | 34.4% (+-3.2) |
| More than 2,000 yards | 4% | 69.9% (+-3.3) |
| To another continent | 3% | 94.7% (+-4.6) |
| **All journeys** | 100% | 11.3% (+-0.6) |

**These are the long ones:** the 11% have 44% of all yards on foot, and 45% of the travel time. The length is the
straight line from the start to the goal. Measured in the same test as the next chapter.

## How many bots reach their destination

**96.2% of all journeys arrive, and 92.9% of those over the travel nodes.** The same table is on the first page of the
project: change both together.

| Length of the journey | Journeys | Use travel nodes | Arrive | Died on the way | Took too long | Found no way |
|---|---|---|---|---|---|---|
| 50 to 250 yards | 16,385 | 2% | 98.1% (+-0.3) | 84 | 152 | 19 |
| 250 to 500 yards | 3,979 | 7% | 94.8% (+-0.9) | 60 | 65 | 35 |
| 500 to 1,000 yards | 2,731 | 18% | 93.4% (+-1.1) | 75 | 30 | 41 |
| 1,000 to 2,000 yards | 1,260 | 34% | 90.7% (+-2.1) | 61 | 9 | 26 |
| More than 2,000 yards | 940 | 70% | 89.6% (+-2.2) | 43 | 0 | 43 |
| To another continent | 738 | 95% | 90.6% (+-3.1) | 34 | 3 | 25 |
| **All journeys** | 26,033 | 11% | **96.2% (+-0.4)** | 357 | 259 | 189 |
| **The bot finds its own way** | 23,104 | 0% | **96.7% (+-0.4)** | 220 | 231 | 179 |
| **Over travel nodes** | 2,929 | 100% | **92.9% (+-1.1)** | 137 | 28 | 10 |

**What counts, because it matters:**

- **A journey:** a bot chooses a new goal by itself, at least 50 yards away: a quest place, an inn, a camp, a flight
  master, a vendor. Flights, ships and portals are in it. Steps in a fight, bots of players, dungeons and battlegrounds
  are not.
- **Arrive:** the bot is alive, and within 25 yards of its goal. A bot that died on its way and never got there counts
  as not arrived.
- **Not counted: 4,679 journeys, 18 of 100.** There the bot did something else before it arrived, so nobody knows
  whether it would have arrived.
- **Six of ten journeys are short,** and they lift the number for all. So look at the long ones too.
- **The conditions:** 1,500 free bots for 46 minutes on a test server without players, with self-made walking maps. All
  bots were active. With only a part of them active it was not measured.
- **Time matters too:** a journey gets its time by the length of the real way, and not by the straight line. With less
  time about 88% of the journeys over nodes arrived.

## Which links are better

Links made by the BotPathGenerator against links made by the TravelNodePathGenerator.

**How good they are,** counted on the walking maps of the four continents, without dungeons:

| | BotPathGenerator (old) | TravelNodePathGenerator (new) |
|---|---|---|
| On a road | 2% | 30% |
| Close to enemies | 16% | 8% |
| Over the water | 7% | 2% |
| Corners over 90 degrees | 2,471 | 287 |
| Pairs of nodes with a link | 7,219 | 7,143 |
| Connections lost, of 374,040 pairs of places | | 0, and 542 new ones |
| Saved points, on the continents | 1.19 million | 1.33 million |
| Time to search them, in seconds of one processor core | 298 s | 397 s |

The new ways have 11% more points, so they need a little more memory. A point on a straight line is not saved, but two
points may not be more than 10 yards apart: above 11 yards a bot takes it for a gap.

**The time for each continent,** in seconds of one core. All cores work at the same time, so the real wait is much
shorter:

| | BotPathGenerator (old) | TravelNodePathGenerator (new) |
|---|---|---|
| Eastern Kingdoms | 74 s | 70 s |
| Kalimdor | 49 s | 124 s |
| Outland | 66 s | 64 s |
| Northrend | 109 s | 140 s |

**The routes over these links,** from 120 places on each continent to all others:

| | BotPathGenerator (old) | TravelNodePathGenerator (new) |
|---|---|---|
| On a road: Eastern Kingdoms | 6% | 45% |
| On a road: Kalimdor | 4% | 36% |
| On a road: Outland | 4% | 38% |
| On a road: Northrend | 2% | 16% |
| Close to enemies: Eastern Kingdoms | 19% | 8% |
| Close to enemies: Kalimdor | 16% | 7% |
| Close to enemies: Outland | 20% | 11% |
| Close to enemies: Northrend | 19% | 10% |
| Length | 100% | 101 to 106% |

**In the game.** The same bots walked the same journeys on two servers, all active, with a strict time limit and a goal
150 yards ahead. So this shows which links are better, and **not** how many bots arrive on a normal server:

| 17,055 equal journeys | BotPathGenerator (old) | TravelNodePathGenerator (new) | Difference |
|---|---|---|---|
| Bots that arrive | 74.2% | 75.7% | +1.5 points (+-0.9): a little better |
| Journeys that use no node, to compare | 80.2% | 80.1% | -0.2 points (+-1.9): the same |
| Time, journeys of 800 to 1,500 yards | 100% | 96.2% | 3.8% shorter (+-2.3) |
| Time, journeys of more than 1,500 yards | 100% | 92.5% | 7.5% shorter (+-4.1) |
| Time, all journeys | 100% | 99.0% | -1.0% (+-1.4): no difference shown |
| Yards on foot | 100% | 102.1% | 2.1% longer (+-1.2) |
| Deaths for 100 journeys | 21.8 | 21.1 | -0.7 (+-1.1): no difference shown |
| Thinking time of the bots | 100% | 102.5% and 104.9% | No difference shown: two readings, margin at least +-4 |

**With a goal 150 yards ahead the new links hardly show,** because a bot does not follow the saved way point by point.
With a nearer goal they do. Calculated on the walking maps, for 143 pairs of places more than 300 yards apart:

| How far ahead its goal is | Links | On a road | Close to enemies |
|---|---|---|---|
| 150 yards | BotPathGenerator (old) | 3.4% (+-1.2) | 24.0% (+-3.1) |
| 150 yards | TravelNodePathGenerator (new) | 5.0% (+-1.6) | 21.5% (+-2.7) |
| 75 yards | BotPathGenerator (old) | 3.4% (+-1.2) | 22.5% (+-2.9) |
| 75 yards | TravelNodePathGenerator (new) | **9.1% (+-2.9)** | **16.5% (+-2.5)** |
| 40 yards | TravelNodePathGenerator (new) | **17.4% (+-4.7)** | **13.0% (+-2.1)** |

## Which search is better

The BotPathGenerator, as [above](#how-a-bot-walks), against the **plain search**: a goal 150 yards ahead, higher prices,
corners without room, and nothing remembered. That one is not in the code any more. Do you want to compare again? Git
still has it: `git log --all -- "*oldbotgenerator*"`.

**In the game, all bots on the same journeys.** Three servers at the same time for 46 minutes, 1,500 bots on each, all
active, 10,500 equal journeys, with a strict time limit. Plain = with the links of the BotPathGenerator, the other two
with those of the TravelNodePathGenerator:

| | Plain search | Goal 60 yards ahead | **Goal 40 yards ahead** |
|---|---|---|---|
| Bots that arrive | 74.4% | +1.0 points (+-1.0) | +1.6 points (+-1.0) |
| The same, over travel nodes | 73.2% | +1.6 points (+-1.1) | +2.0 points (+-1.1) |
| The same, without travel nodes | 80% | -2.3 points (+-1.8) | +0.1 points (+-1.7) |
| Time, over nodes and more than 800 yards | 100% | 4.5% shorter (+-2.4) | 4.1% shorter (+-2.4) |
| Deaths | | No difference shown | No difference shown |
| Thinking time of the bots, one reading of 40 seconds | 100% | 86% | 82% |
| On a road | 2.8% (+-0.3) | 9.5% (+-0.7) | 11.2% (+-0.9) |
| Close to enemies | 28.2% (+-1.5) | 24.5% (+-1.4) | 25.5% (+-1.5) |
| Short stops, for 1,000 yards | 3.7 | 3.4 | 3.5 |
| Turns over 90 degrees, for 1,000 yards | 1.30 (+-0.06) | 1.28 (+-0.06) | 1.19 (+-0.05) |

- **That is why it is 40 yards.** Directly against 60 it is 0.75 points better (+-0.7), and nothing is worse.
- **Sharp turns are hardly fewer in the game.** There a bot also turns when it chooses another goal or begins a fight.
  And a look each second does not see how round a corner is.

**What brings what?** The same kind of test, with 9,850 equal journeys:

| | The search and the links together | Only the links, both with our search |
|---|---|---|
| Bots that arrive | 79.8% and 81.3%: +1.5 points (+-0.9) | 79.2% and 81.4%: +2.2 points (+-0.9) |
| The same, over travel nodes | +1.7 points (+-1.0) | +2.8 points (+-1.1) |
| Deaths for 100 journeys | -1.3 (+-1.5): no difference shown | -2.4 (+-1.6): fewer |
| Time, over nodes and more than 800 yards | 5.0% shorter (+-2.1) | 5.4% shorter (+-2.3) |
| On a road, where bots really walked | 2.9% and 10.9% | 2.9% and 10.9% |
| Close to enemies, where bots really walked | 28.8% and 26.9%: no difference shown | 31.2% and 26.9% |
| Short stops on a mount, each minute | 2.2 and 2.1 | 2.5 and 2.1 |
| One update of the server, the mean of 9 readings | 94 and 71 ms | 75 and 71 ms |

**So the two belong together.** The links bring the arrivals and the roads, the search brings the speed. Our search with
the links of the BotPathGenerator does not let more bots arrive (-0.6 points, +-0.8: no difference shown).

**In the game, free bots.** Each bot does what it wants, as in
[how many bots reach their destination](#how-many-bots-reach-their-destination):

| How many arrive | Plain search | Goal 60 yards ahead | **Goal 40 yards ahead** | 40 yards against plain |
|---|---|---|---|---|
| All journeys | 95.2% (+-0.8) | 95.9% (+-0.6) | **96.2% (+-0.4)** | +1.0 points (+-0.9) |
| Over travel nodes | 87.9% (+-1.4) | 91.2% (+-1.2) | **92.9% (+-1.1)** | +4.9 points (+-1.8) |
| Without travel nodes | 96.2% (+-0.9) | 96.4% (+-0.6) | 96.7% (+-0.4) | No difference shown |

- **Most of the +4.9 points comes from more time** for a way over nodes, and not from the links or the search. In a test
  with only that difference it was about 4 points.
- **The server is not faster or slower in free play.** The search only saves time when many bots travel at once.

**Short ways, calculated on the walking maps,** 6 to 60 yards long, without creatures and doors:

| | Continents, plain | Continents, ours | Dungeons and raids, plain | Dungeons and raids, ours |
|---|---|---|---|---|
| Ways | 16,000 | 16,000 | 66,400 | 66,400 |
| Arrives | 99.74% | 99.75% | 96.52% | 96.52% |
| A line goes through a wall | 0.04% | 0.02% | 1.62% | 1.56% |
| Leaves the ground | 1.71% | 1.41% | 2.18% | 1.97% |
| Turns over 90 degrees, for 100 ways | 3.91 | 0.28 | 3.48 | 0.04 |
| Places within 1 yard of a wall | 0.81% | 0.34% | 1.75% | 0.65% |
| Length | 33.7 yards | 34.1 yards | 28.7 yards | 29.0 yards |
| Time of one search, in millionths of a second | 29 | 12 | 22 | 16 |

It is faster on 72 of 87 maps, and slower on 7.

**A long journey over the travel nodes,** calculated for 1,200 links on the four continents:

| | Old links, plain, 150 yards | New links, plain, 150 yards | New links, ours, 150 yards | New links, ours, 60 yards | **New links, ours, 40 yards** |
|---|---|---|---|---|---|
| Bots that get stuck, of 1,200 | 20 | 10 | 14 | 5 | 15 |
| Time for 1,000 yards | 3.05 ms | 1.95 ms | 1.58 ms | 0.67 ms | 0.80 ms |
| On a road | 2% | 5% | 5% | 11% | 18% |
| Close to enemies | 20% | 17% | 17% | 11% | 10% |
| Nearer than 1 yard to a wall | 10% | 9% | 4% | 3% | 3% |
| Corners over 90 degrees, for 1,000 yards | 0.40 | 0.29 | 0.08 | 0.08 | 0.11 |

Most of the speed comes from the nearer goal, and the better bends from the shape. Here more bots got stuck with 40 yards
than with 60. In the game that did not happen.

**One move of 20 to 150 yards,** to a quest place or an enemy:

| | Open country, plain | Open country, ours | In a city, plain | In a city, ours |
|---|---|---|---|---|
| Moves | 1,778 | 1,778 | 1,265 | 1,265 |
| One search arrives | 73% | 78% | 78% | 79% |
| Time: no difference shown | 0.05 to 0.07 ms | 0.05 to 0.07 ms | 0.04 to 0.05 ms | 0.04 to 0.05 ms |
| Corners over 90 degrees, for 1,000 yards | 0.79 | 0.11 | 2.76 | 0.50 |
| Nearer than 1 yard to a wall | 11% | 6% | 27% | 11% |
| Close to enemies | 6.8% | 7.2% | | |
| Length | 100% | 102% | 100% | 102% |

A move is too short to walk around a camp of enemies. Only the links do that.

**The plan of a journey of 150 to 1,200 yards,** 1,003 of them:

| | Plain | Ours |
|---|---|---|
| Arrives by its own search, without nodes | 73% | 76% |
| Time | 0.67 ms | 0.59 ms |
| Corners over 90 degrees, for 1,000 yards | 1.1 | 0.5 |
| "Is the goal in a closed pocket?", once for each route over nodes | 1.6 to 1.8 ms | 0.02 to 0.04 ms |

**The last part of a journey,** from one of the 5 nearest nodes to 7,510 quest places on connected ground:

| | Eastern Kingdoms | Kalimdor | Outland | Northrend |
|---|---|---|---|---|
| Arrives, the same with both | 99.4% | 99.1% | 99.6% | 96.1% |

It takes 0.09 ms in place of 0.15 ms.

## What a search costs

One processor core does all bots and players of a continent, one after the other. They wait for each other, and nobody
can interrupt a search.

| | Time |
|---|---|
| A move of 6 to 60 yards | 0.012 ms on a continent, 0.016 ms in a dungeon |
| A move of up to 150 yards | 0.06 ms |
| The plan of a journey | 0.6 ms |
| A journey of 1,000 yards over the nodes, all its steps together | 0.8 ms |
| Is the goal in a closed pocket? | 1.6 ms the first time, then 0.03 ms |

These times are of the search alone, on one core. The questions for the height of the ground are not in them.

## The large search for live bots

**They do not use it.** This is only to know what it would cost: 2,000 trips in Teldrassil, Elwynn Forest, Durotar and
Dun Morogh, on one core. Each trip ran five times, and the fastest time counts. BotPathGenerator (old) is the plain
search here. The TravelNodePathGenerator had a limit of 65,535 pieces of the map. Without that limit it fits live bots
even less.

**Time for one trip**

| | BotPathGenerator (old) | TravelNodePathGenerator (new) | Difference |
|---|---|---|---|
| To quests and enemies (60 to 700 yards) | 0.43 ms | 2.58 ms | 6.0 times as slow |
| Between places (up to 1,600 yards) | 0.54 ms | 4.56 ms | 8.5 times as slow |
| To a goal that nobody can reach | 0.31 ms | 0.00 ms | It sees that at once |
| The longest of all | 3.2 ms | 26.6 ms | 8.3 times as slow |
| Trips of more than 10 ms | 0 of 2,000 | 103 of 2,000 | |

**What a bot would get for it**

| | BotPathGenerator (old) | TravelNodePathGenerator (new) |
|---|---|---|
| To quests: arrives by its own search | 77% | 85% |
| To quests: on a road | 3% | 27% |
| To quests: close to enemies | 7% | 9% |
| Between places: arrives by its own search | 75% | 94% |
| Between places: on a road | 5% | 47% |
| Between places: close to enemies | 4% | 5% |

**Why there would be a stutter:** calculated from these times, nobody has seen it

| Bots that start a trip in the same moment | BotPathGenerator (old) | TravelNodePathGenerator (new) |
|---|---|---|
| 10 bots | 4 ms | 26 ms |
| 30 bots | 13 ms | 77 ms |
| 30 bots, the worst of 100 times | 18 ms | 120 ms |

**Only parts of it?** The last three columns are the BotPathGenerator with a part of the TravelNodePathGenerator:

| | BotPathGenerator (old) | TravelNodePathGenerator (new) | old + prices | old + prices + light shaping | old + prices + full shaping |
|---|---|---|---|---|---|
| To quests and enemies | 0.43 ms | 2.58 ms | **0.38 ms** | 0.86 ms | 1.27 ms |
| Between places | 0.54 ms | 4.56 ms | **0.51 ms** | 1.49 ms | 2.36 ms |
| The longest of all | 3.2 ms | 26.6 ms | 3.5 ms | 5.1 ms | 9.0 ms |
| To quests: on a road | 3% | 27% | 8% | 18% | 20% |
| To quests: close to enemies | 7% | 9% | 10% | 10% | 10% |
| Thinking time of all bots (estimate) | 100% | about 123% | about 100% | about 105% | about 109% |

- **Prices:** a road is cheap, enemies and steep ground are expensive. That costs no time.
- **Shaping:** rounds the corners and goes to the middle of the road.
- **Our advice:** the prices can come, maybe light shaping for the next short piece, and never the large search. First
  solve that bots come closer to enemies with these prices.

## How we measure

- **Free bots say how many arrive.** Each bot does what it wants, on a server without players.
- **The same journeys on two or three servers say which one is better.** All at the same time, with the same bots. There
  the time limit is strict, so fewer arrive than on a normal server.
- **`+-` is the margin of 95%.** A difference that is smaller than its margin can be chance: "no difference shown".
- **Write down how many bots were active.** With each number, or nobody can compare it.
- **Roads, enemies, stops and turns** come from the place of each bot, each second.
- **Calculated** means: a program with the real classes and the real walking maps, without a server, creatures and doors.
  It is fast, and it finds mistakes. But it is no proof: only the game is.

What must be measured again after which change:
[the agent page](../../../.agents/docs/systems/travel-nodes.md#a-bot-does-not-get-there).

## Known limits

- **Dungeons and raids** were only calculated, and not walked in the game. One spot is worse than with the plain search:
  a ramp in the Mana-Tombs, where 13 of 800 ways go over its edge, and 3 with the plain search.
- **With only a part of the bots active** nobody measured how many arrive.
- **How far bots stay from walls** was only calculated.
- **Freewind Post** has a way on foot from the top down to the ground, in a wide curve around the mountain, never steeper
  than 41 degrees. Nobody has walked it in the game yet.
