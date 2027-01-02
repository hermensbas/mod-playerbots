# Navigation: how bots find their way

Two path generators, because there are two different jobs:

| | BotPathGenerator (old) | TravelNodePathGenerator (new) |
|---|---|---|
| **Its job** | **Real-time pathing for bots:** the way of one bot from A to B, at the moment that it wants to go | The paths (links) between the travel nodes |
| **When it runs** | All the time, for thousands of bots, while people play | One time, after `.playerbots travel generatenode` and a restart, before anybody plays |
| **Its goal** | A balance of speed and quality | The best way, speed comes second |
| **What is good** | Fast, so that no player and no bot has to wait | As a human walks: on roads, in curves, away from enemies, no steep mountains |
| **How far it looks** | 1,024 pieces of the map for one search, 8,192 for the last try | The whole continent, as far as it needs |
| **Who follows the way** | One bot, one time | All bots, again and again |

So one generator for both would be wrong for both. With the new one, live bots would be 6 to 8 times as slow, with a
risk of stutter. With the old one, all bots would walk the same bad ways for months: through camps of enemies, and with
sharp corners.

**Why not one generator with parameters?**

- **No change may harm the other one.** With two generators, a change of the search for the travel nodes can never make
  the search of live bots slower or different.
- **No loss of speed.** Each "is this for a bot or for a travel node?" inside the search would cost time, for thousands
  of bots, all the time.
- **No mistakes.** With one wrong parameter, live bots would do the slow search, or the travel nodes would get the worse
  ways. Now that cannot happen.
- **Easy to test.** Who changes one of them mostly has to test only that one.

So only what is really the same for both is shared, and that is very little: `NavMarks`.

**One thing to remember:** the links in dungeons, and a few on the continents, come from the BotPathGenerator. So after
a change there, the next `generatenode` can make other links in those places.

**How they work together:**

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

**The folders:**

`src/bot/navigation/`: what both generators use.

| File | What it does |
|---|---|
| `NavMarks` | Marks ground on the walking map, such as "near enemies". A search then goes around it |

`src/bot/navigation/bot/`: real-time pathing: how a bot moves itself, from where it stands.

| File | What it does |
|---|---|
| `BotPathGenerator` | **On the ground and in the water:** the way from A to B, on foot, on a mount or swimming. No steep ground, no lava, no slime, and never in a straight line through a wall. When one search does not arrive, the next one goes on from its end. It also finds the nearest place where a bot can stand, and the spot beside a thing that it wants to use |
| `MoveShaper` | **The shape of a walk:** moves each bend up to 4 yards away from its wall, and walks around it in a curve |
| `WorldGround` | Remembers which ground hangs together with the rest of the world, so that nobody has to search for that twice |
| `FlightPath` | **In the air, on its own flying mount:** above the ground, trees and houses, and around the places where nobody may fly. It also finds the place to land: for a goal in a cave, that is the entrance |
| `JumpArc` | **Jumping, falling and being knocked back:** where the bot comes down, how long that takes, and how deep it falls. No jump into a wall, into lava or too deep |

A flight with a flight master, a ship, a lift and a portal are not here: those are links between travel nodes.

`src/bot/navigation/travelnode/`: the travel nodes, and the paths (links) between them.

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

**The rules:**

- **A change for the travel nodes** may cost time, but never quality.
- **The search for the travel nodes has no limit.** It runs one time, so it may look as far as it needs. Only the search
  of live bots has limits, because there time counts.
- **A change for live bots** must stay fast: each search takes time from all players and bots on that continent.
- **The two never become one.** When live bots get a feature of the new generator, it goes into the BotPathGenerator as
  a small separate part, and only after its speed is measured.
- **Dungeons, raids and battlegrounds** have no roads. There the BotPathGenerator also makes the links, as before.

All numbers below were measured on 2027-01-01. In chapters 2 to 6 "BotPathGenerator (old)" is the search of the bots
before the changes of [chapter 7](#7-the-old-and-the-new-botpathgenerator).

## 1. How often bots use the travel nodes

A bot first searches its own way. It only takes the travel nodes when its own search does not arrive, or for a flight, a
ship or a portal. So the longer the journey, the more often it uses them. Measured with **all bots active**:

| Length of the journey | Share of all journeys | Uses travel nodes |
|---|---|---|
| 50 to 250 yards | 63% | 2.3% (+-0.4) |
| 250 to 500 yards | 15% | 7.0% (+-1.0) |
| 500 to 1,000 yards | 10% | 17.5% (+-1.7) |
| 1,000 to 2,000 yards | 5% | 34.4% (+-3.2) |
| More than 2,000 yards | 4% | 69.9% (+-3.3) |
| To another continent | 3% | 94.7% (+-4.6) |

- **All journeys together:** 11.3% (+-0.6) use travel nodes. But these are the long ones: they have 44% of all yards on
  foot and 45% of the travel time. With the old links it is nearly the same.
- **Length:** the straight line from the start to the goal. Journeys of less than 50 yards are not counted.
- **Measured** on 2027-01-01 in the same test as [chapter 6](#6-how-many-bots-reach-their-destination): 26,033 journeys
  of 1,500 free bots in 46 minutes, with the new links. All bots were active, with self-made walking maps.

## 2. A bot on its way, with links made by each generator

The bot itself always searches with the BotPathGenerator. So its own search costs the same as before.

| | Links by BotPathGenerator (old) | Links by TravelNodePathGenerator (new) |
|---|---|---|
| The bot searches its own way | 0.43 ms | 0.43 ms |
| Points of all saved ways on foot, on the continents | 1.19 million | 1.33 million |
| Length of a journey over the links | 100% | 101 to 106% |

The new ways have 11% more points, so they need a little more memory. A point on a straight line is not saved, but two
points may not be more than 10 yards apart: above 11 yards a bot takes it for a gap.

## 3. The links between the travel nodes

**How good they are,** counted on the ready-made walking maps, for the four continents and without dungeons:

| | BotPathGenerator (old) | TravelNodePathGenerator (new) |
|---|---|---|
| On a road | 2% | 30% |
| Close to enemies | 16% | 8% |
| Over the water | 7% | 2% |
| Corners over 90 degrees | 2,471 | 287 |
| Pairs of nodes with a link | 7,219 | 7,143 |
| Connections kept | 100% | 100% |

**How long the search takes,** in seconds of one processor core. Only after `.playerbots travel generatenode` and a
restart.

| | BotPathGenerator (old) | TravelNodePathGenerator (new) |
|---|---|---|
| Eastern Kingdoms | 74 s | 70 s |
| Kalimdor | 49 s | 124 s |
| Outland | 66 s | 64 s |
| Northrend | 109 s | 140 s |
| **All together** | **298 s** | **397 s** |

The numbers of the new one are a little too high: two test servers ran on the same computer. They are of a version of
the same day that did not know patrols yet. It uses all cores at the same time, so the real wait is much shorter.

**On a test server,** with self-made walking maps and 24 threads:

| | BotPathGenerator (old) | TravelNodePathGenerator (new) |
|---|---|---|
| The whole start with `generatenode` | not measured | 1 minute 22 seconds |
| Of this: search all ways | not measured | 30 s |
| Of this: take out the links that nobody needs | not measured | 4 s |
| Of this: give the ways their shape | 0 s (it has none) | 1 s |
| Memory, at most, only during this start | not measured | 8.5 GB |
| Nodes | 4,530 | 4,538 |
| Links | 20,292 | 20,104 |
| Saved points, with dungeons | 1.37 million | 1.54 million |
| Connections lost, of 374,040 pairs of places | | 0, and 542 new ones |

The last version also knows patrols and checks its own ways. It took 1 minute 45 seconds while another program was
compiled, and 8.9 GB.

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

**What changed since the first version** of the same morning:

- **Better ways.** The first version looked at 65,535 pieces of the map at most, and in Kalimdor 1 of 5 searches needed
  more. Now there is no limit. And when the best way climbs a mountain, it searches the best way around it.
- **Less waste.** One search finds the ways to all neighbours at once, and the old search is only asked where it can
  help. The whole start went from 3 minutes 43 seconds to 1 minute 22 seconds.
- **More memory during that start:** 8.5 GB in place of 7.4 GB. The top comes at the end, when the links are saved in
  the database, and not in the search.

## 4. What if live bots used the TravelNodePathGenerator?

They do not. This is only to know what it would cost, measured with the first version of the new generator: 2,000 trips
in Teldrassil, Elwynn Forest, Durotar and Dun Morogh, on one core. Each trip ran five times, and the fastest time
counts. The newest version looks at even more ground, so it fits live bots even less.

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

When its own search does not arrive, a bot uses the travel nodes. The numbers for roads and enemies of the
TravelNodePathGenerator come from a test program, which did not refuse steep ground yet.

**Why there would be a stutter**

| Bots that start a trip in the same moment | BotPathGenerator (old) | TravelNodePathGenerator (new) |
|---|---|---|
| 10 bots | 4 ms | 26 ms |
| 30 bots | 13 ms | 77 ms |
| 30 bots, the worst of 100 times | 18 ms | 120 ms |

1. One processor core does all bots and players of a continent, one after the other. They wait for each other.
2. A search cannot be interrupted.
3. Some searches are very large: the TravelNodePathGenerator looks at up to 65,535 pieces of the map at once, the
   BotPathGenerator at 1,024.

Nobody has seen this stutter: it is calculated from the measured times.

**The thinking time of all bots together** (estimate, from a test server with 500 players and 3,000 bots)

| | BotPathGenerator (old) | TravelNodePathGenerator (new) |
|---|---|---|
| Thinking time | 100% | about 123% |

## 5. Parts of the TravelNodePathGenerator, for live bots later

The last three columns are the BotPathGenerator with a part of the TravelNodePathGenerator.

| | BotPathGenerator (old) | TravelNodePathGenerator (new) | old + prices | old + prices + light shaping | old + prices + full shaping |
|---|---|---|---|---|---|
| To quests and enemies | 0.43 ms | 2.58 ms | **0.38 ms** | 0.86 ms | 1.27 ms |
| Between places | 0.54 ms | 4.56 ms | **0.51 ms** | 1.49 ms | 2.36 ms |
| The longest of all | 3.2 ms | 26.6 ms | 3.5 ms | 5.1 ms | 9.0 ms |
| To quests: on a road | 3% | 27% | 8% | 18% | 20% |
| To quests: close to enemies | 7% | 9% | 10% | 10% | 10% |
| Thinking time (estimate) | 100% | about 123% | about 100% | about 105% | about 109% |

- **Prices:** a road is cheap, enemies and steep ground are expensive. That costs no time.
- **Shaping:** rounds the corners and goes to the middle of the road.

**Advice for later:** take the prices, maybe light shaping for the next short piece, and never the large search. First
solve that bots come closer to enemies with these prices.

## 6. How many bots reach their destination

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
- **Measured** on 2027-01-01: 1,500 free bots for 46 minutes on a test server without players, with self-made walking
  maps. All bots were active. With 50%, the default, it was not tested. Since then our core
  [does less for bots](../../../wiki/performance_analyzed.md#paused-bots-cost-nearly-nothing).
  The arrivals were not measured again after that.
- **More time helped too.** With the same links, but without more time for a way over nodes, about 88% of the journeys
  over nodes arrived.

**The final version against the one before.** The same test as in the next part, but with the time limit by the length
of the real way. Three test servers at the same time for 47 minutes, the same 1,500 bots on each, all active, about
9,850 equal journeys:

| | The version before, and now | The same new search, with the old and with the new links |
|---|---|---|
| Bots that arrive | 79.8% and 81.3%: +1.5 points (+-0.9) | 79.2% and 81.4%: +2.2 points (+-0.9) |
| The same, over travel nodes | +1.7 points (+-1.0) | +2.8 points (+-1.1) |
| Deaths for 100 journeys | -1.3 (+-1.5): no difference shown | -2.4 (+-1.6): fewer |
| Time, over nodes and more than 800 yards | 5.0% shorter (+-2.1) | 5.4% shorter (+-2.3) |
| On a road, where bots really walked | 2.9% and 10.9% | 2.9% and 10.9% |
| Close to enemies, where bots really walked | 28.8% and 26.9%: no difference shown | 31.2% and 26.9% |
| Short stops on a mount, each minute | 2.2 and 2.1 | 2.5 and 2.1 |
| One update of the server, the mean of 9 readings | 94 and 71 ms | 75 and 71 ms |

**So the two belong together.** The new links bring the arrivals and the roads, and the new search brings the speed. The
new search with the old links does not let more bots arrive (-0.6 points, +-0.8: no difference shown). The server was
only faster in this test, where all bots travel all the time. In free play one update took 46 to 48 ms with each
version. These times are from before our core
[did less for bots](../../../wiki/performance_analyzed.md#paused-bots-cost-nearly-nothing).

**Old links against new links,** with the version before. Two other tests, each on two test servers at the same time:
one with the old and one with the new links. **The conditions, because they matter:**

- **All bots were active,** 1,500 on each server, without players, flights or rides with a flight master. With
  50%, the default, it was not tested.
- The same bot walked the same journey on both servers, with a strict time limit, and was sent again when it gave up. So
  the numbers show which links are better, and **not** how many bots arrive on a normal server.
- **`+-` is the margin of 95%.** A difference that is smaller than its margin can be chance: "no difference shown".

| 17,055 equal journeys | Links by BotPathGenerator (old) | Links by TravelNodePathGenerator (new) | Difference |
|---|---|---|---|
| Bots that arrive | 74.2% | 75.7% | +1.5 points (+-0.9): a little better |
| Journeys that use no node, to compare | 80.2% | 80.1% | -0.2 points (+-1.9): the same |
| Time, journeys of 800 to 1,500 yards | 100% | 96.2% | 3.8% shorter (+-2.3) |
| Time, journeys of more than 1,500 yards | 100% | 92.5% | 7.5% shorter (+-4.1) |
| Time, all journeys | 100% | 99.0% | -1.0% (+-1.4): no difference shown |
| Yards on foot | 100% | 102.1% | 2.1% longer (+-1.2) |
| Deaths for 100 journeys | 21.8 | 21.1 | -0.7 (+-1.1): no difference shown |
| Thinking time of the bots | 100% | 102.5% and 104.9% | No difference shown: two readings, margin at least +-4 |

**What a bot really walks.** It does not follow the saved way point by point. It takes a goal on it and searches its own
way to that goal, and again after 20 yards. Calculated on the walking maps for 143 pairs of places more than 300 yards
apart, and not measured in the game:

| How far ahead its goal is | Links | On a road | Close to enemies |
|---|---|---|---|
| 150 yards | BotPathGenerator (old) | 3.4% (+-1.2) | 24.0% (+-3.1) |
| 150 yards | TravelNodePathGenerator (new) | 5.0% (+-1.6) | 21.5% (+-2.7) |
| 75 yards | BotPathGenerator (old) | 3.4% (+-1.2) | 22.5% (+-2.9) |
| 75 yards | TravelNodePathGenerator (new) | **9.1% (+-2.9)** | **16.5% (+-2.5)** |
| 40 yards | TravelNodePathGenerator (new) | **17.4% (+-4.7)** | **13.0% (+-2.1)** |

So with a goal 150 yards ahead the new links hardly show in the game. With a nearer one they do. That is why it is 40
yards now: see the next chapter.

## 7. The old and the new BotPathGenerator

The search of the live bots has changed too. The order of importance was: bots arrive, then speed, then walking like a
human. The old one is gone. Do you want to compare again? It is in the version `v1.28.0`, in the folder
`oldbotgenerator`. What is new:

- **A bot takes its next goal 40 yards ahead,** and not 150. It thinks again after 20 yards at the latest, so most of
  the long search was for nothing. And it stays nearer to the way that it planned. It still searches each step itself,
  so it can always correct its way.
- **The search goes more straight to the goal.** All prices are lower (times 0.7 for a move, 0.5 for the plan of a
  journey), and that pulls it forward.
- **Bends have room.** A search takes the shortest line, so a bot touched each corner and turned sharp there. Now it
  stays up to 4 yards away from a wall, and walks around it in a curve. In a narrow place it goes through the middle.
- **Nothing is searched twice.** A move was tested first, and then the core searched the same way again. Now it takes
  the first result.
- **It remembers which ground is connected.** To see that a goal is not in a closed pocket, each route over nodes walked
  over 16,384 pieces of the map.

**In the game,** on 2027-01-01: three test servers at the same time for 46 minutes, one as on GitHub before, and two
with the new links and the new search. The same 1,500 bots, all active, self-made walking maps, 10,500 equal journeys
each. As in the second test of chapter 6, the time limit is strict, so this shows which one is better, and not how
many bots arrive on a normal server. `+-` is the margin of 95%.

| | Before | New, goal 60 yards ahead | New, goal 40 yards ahead |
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
- **Roads, enemies, stops and turns** come from 2,672 tracks: where the bot was, each second.
- **Sharp turns are not fewer in the game,** or hardly. The test program below counts only the corners of a way. In
  the game a bot also turns when it chooses another goal or begins a fight. And a look each second does not see how
  round a corner is.
- **How far bots stay from walls** was not measured in the game.

**Free bots, on three servers at the same time,** in the same test as the table of chapter 6. Each bot does what it
wants:

| How many arrive | Before | New, goal 60 yards ahead | New, goal 40 yards ahead | 40 yards against before |
|---|---|---|---|---|
| All journeys | 95.2% (+-0.8) | 95.9% (+-0.6) | **96.2% (+-0.4)** | +1.0 points (+-0.9) |
| Over travel nodes | 87.9% (+-1.4) | 91.2% (+-1.2) | **92.9% (+-1.1)** | +4.9 points (+-1.8) |
| Without travel nodes | 96.2% (+-0.9) | 96.4% (+-0.6) | 96.7% (+-0.4) | No difference shown |

- **Most of the +4.9 points comes from more time** for a way over nodes, and not from the links or the search. In an
  earlier test with only that difference it was about 4 points.
- **The server is not faster or slower in free play:** 46 to 48 ms for one update with each of the three. The new search
  only saves time when many bots travel at once, as in the test before. Since then our core
  [does less for bots](../../../wiki/performance_analyzed.md#paused-bots-cost-nearly-nothing),
  so an update takes less time now.

**Short ways, calculated on the walking maps,** 6 to 60 yards long, without creatures and doors. Old and new found the
same ways, on self-made maps:

| | Continents, old | Continents, new | Dungeons and raids, old | Dungeons and raids, new |
|---|---|---|---|---|
| Ways | 16,000 | 16,000 | 66,400 | 66,400 |
| Arrives | 99.74% | 99.75% | 96.52% | 96.52% |
| A line goes through a wall | 0.04% | 0.02% | 1.62% | 1.56% |
| Leaves the ground | 1.71% | 1.41% | 2.18% | 1.97% |
| Turns over 90 degrees, for 100 ways | 3.91 | 0.28 | 3.48 | 0.04 |
| Places within 1 yard of a wall | 0.81% | 0.34% | 1.75% | 0.65% |
| Length | 33.7 yards | 34.1 yards | 28.7 yards | 29.0 yards |

So the sharp corners are gone in the ways that the search gives, and the turns that are left in the game come from
somewhere else. From where is not known yet.

**The time of one search,** for the same ways of 6 to 60 yards: on the continents 29 and now 12 millionths of a second,
in dungeons and raids 22 and now 16. It is faster on 72 of 87 maps, and slower on 7.

**The next numbers come from a test program** with the real classes and the ready-made walking maps, on one core,
without the questions for the height of the ground.

**A long journey over the travel nodes,** 1,200 links on the four continents, the mean of the four:

| | Old links, old search, 150 yards | New links, old search, 150 yards | New links, new search, 150 yards | New links, new search, 60 yards | **New links, new search, 40 yards** |
|---|---|---|---|---|---|
| Bots that get stuck, of 1,200 | 20 | 10 | 14 | 5 | 15 |
| Time for 1,000 yards | 3.05 ms | 1.95 ms | 1.58 ms | 0.67 ms | 0.80 ms |
| On a road | 2% | 5% | 5% | 11% | 18% |
| Close to enemies | 20% | 17% | 17% | 11% | 10% |
| Nearer than 1 yard to a wall | 10% | 9% | 4% | 3% | 3% |
| Corners over 90 degrees, for 1,000 yards | 0.40 | 0.29 | 0.08 | 0.08 | 0.11 |

So most of the speed comes from the nearer goal, and the better bends from the new search. In this program more bots got
stuck with 40 yards than with 60. In the game that did not happen.

**One move of 20 to 150 yards,** to a quest place or an enemy:

| | Old, open country | New, open country | Old, in a city | New, in a city |
|---|---|---|---|---|
| Moves | 1,778 | 1,778 | 1,265 | 1,265 |
| One search arrives | 73% | 78% | 78% | 79% |
| Time | 0.05 to 0.07 ms | 0.05 to 0.07 ms | 0.04 to 0.05 ms | 0.04 to 0.05 ms |
| Corners over 90 degrees, for 1,000 yards | 0.79 | 0.11 | 2.76 | 0.50 |
| Nearer than 1 yard to a wall | 11% | 6% | 27% | 11% |
| Close to enemies | 6.8% | 7.2% | | |
| Length | 100% | 102% | 100% | 102% |

- **Time:** no difference shown in this program. The same search takes sometimes more and sometimes less time here, and
  that is more than the difference between old and new.
- **Enemies:** not better. A move is too short to walk around a camp.

**The plan of a journey of 150 to 1,200 yards,** 1,003 of them:

| | Old | New |
|---|---|---|
| Arrives by its own search, without nodes | 73% | 76% |
| Time | 0.67 ms | 0.59 ms |
| Corners over 90 degrees, for 1,000 yards | 1.1 | 0.5 |
| "Is the goal in a closed pocket?", once for each route over nodes | 1.6 to 1.8 ms | 0.02 to 0.04 ms |

**The last part of a journey,** from one of the 5 nearest nodes to 7,510 quest places on connected ground: the same
number arrives (99.4% in the Eastern Kingdoms, 99.1% in Kalimdor, 99.6% in Outland, 96.1% in Northrend), in 0.09 ms in
place of 0.15 ms.

## 8. Still open

- **Dungeons and raids** were only calculated with the new BotPathGenerator, and not walked in the game. One spot is
  worse there: a ramp in the Mana-Tombs, where 13 of 800 ways go over its edge, and 3 before.
- **With only a part of the bots active** it was not tested. The default is 50%.
- **The crater of the Searing Gorge** has a travel node of its own. By calculation 8 of its 116 quest places had no
  near node that reaches them, and with the new node 1. In the game no more bots arrived there (67% and 66% at 25
  goals): no gain shown, and no harm.
- **Freewind Post:** the new links have a way on foot from the top down to the ground, in a wide curve around the
  mountain, never steeper than 41 degrees. The old links only had the lift. Somebody should walk it once in the game.
