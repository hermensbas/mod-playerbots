# Where the time of the server goes

> **Advanced.** Only want a faster server? Then read [a fast server with bots](install-mod-playerbots-performance-and-config.md). This page is for everybody who wants to know what costs time, and for developers who want to make it faster.

**On this page:** [What costs time](#what-costs-time) · [Active and paused bots](#active-and-paused-bots) · [What a bot does in its turn](#what-a-bot-does-in-its-turn) · [What could be faster](#what-could-be-faster) · [Better not](#better-not) · [How to measure](#how-to-measure)

All numbers are measured with 3,000 bots on a fast computer (Ryzen 9 7945HX, 24 threads). On yours they are different, so look at how they compare.

## What costs time

| Part of the work of all maps | No player | 500 players |
|---|---|---|
| Creatures near bots and players | **46%** | 29% |
| Bots and players without the thinking: auras, who sees whom, movement | about 40% | about 30% |
| Thinking of the bots | 14% | **41%** |

This holds while the creatures around all bots are awake, so with all bots active. Around paused bots they rest, and the first line gets much smaller.

- **With a few players, the thinking is a small part.** Each active bot keeps the creatures around it awake, and that costs the most.
- **With hundreds of players, the thinking is the largest part.** The bots in the group of a player think ten times in a second, other bots about once.

**Why does a server get slow so suddenly?** One continent uses one thread. When the work of one second needs nearly a whole second, the updates get longer and longer, as in a traffic jam. So a little less work can bring a lot, and a little more can be too much.

## Active and paused bots

A paused bot costs nearly nothing, and that is what makes thousands of bots possible. [How many are active](install-mod-playerbots-performance-and-config.md#4-how-many-bots-think), you decide.

| | An active bot | A paused bot |
|---|---|---|
| **Thinks** | About once in a second, more often in a fight | Every 3 seconds, only about its way |
| **The bot itself gets an update** | In each round of the server, 20 to 50 times in a second | 4 times in a second, its pet too |
| **Creatures and objects around it** | Awake | At rest, when no player and no active bot is near |
| **Creatures attack it** | Yes | No. Else each attack would wake it up |

And for all bots: the server writes no picture of the world for them. Only a game client needs one.

**Where no player is near, creatures get fewer updates too:** those that stand around one every 0.5 to 1 second, those that wander every 0.25 to 0.5 second, and patrols 4 in a second.

**Real players notice nothing.** Near a player everything gets each update, also what that player cannot see. The same in a fight, and in dungeons, raids and battlegrounds.

What it brings, without players:

| Active bots | 10% | 30% | 100% |
|---|---|---|---|
| **Mean**, the average time of one update | 6 to 7 ms | 16 ms | 62 to 63 ms |
| 95 of 100 updates are faster than | 22 ms | 35 ms | 100 ms |
| Creatures and objects that are awake | 31,000 | 44,000 | 67,000 |
| Finished quests in 10 minutes | about 400 | about 825 | about 1,400 |

Most of this is in the core. So the core and the module have to belong together.

## What a bot does in its turn

Shares of the thinking, without players. Some parts overlap, so they do not add up to 100.

| Part | Share |
|---|---|
| Asking all questions: "low health?", "an enemy near?", "loot near?" | 38% |
| Doing what was chosen | 34% |
| Looking for units nearby | 8% |
| Long journeys, with the search for the way | 8% |
| The search for its own way | 6% |
| Looking through its bags, and what an item is worth | 6% |

The most expensive single thing is **doing a quest**, with the walk to it: 12 to 14%. Searching a way is cheap: 0.012 ms for 6 to 60 yards on a continent, and 0.016 ms in a dungeon. [All numbers of the search](../src/bot/pathgenerator/README.md).

## What could be faster

Sorted by what it brings on a server with a few players. All of it is an estimate: measure first, before you build it.

| | What | What it brings | Work | Risk |
|---|---|---|---|---|
| **1** | **Ask fewer questions.** In each turn a bot asks hundreds of them, such as "can I fish here?" | 5 to 10% of the thinking | Medium | Medium. Nothing may react later in a fight, so only questions without a hurry |
| **2** | **Remember what is in the bags.** What an item is good for and what it may cost is worked out again and again. "Should I sell this at the auction house?" takes up to 2 ms | 3 to 5% of the thinking | Medium | Low to medium. A bot must notice at once when it gets or loses an item |
| **3** | **Look around once.** Enemies, enemy players, NPCs and targets each search the same ground | 2 to 4% of the thinking | Medium | Medium. Each choice of a target uses these lists |
| **4** | **Ask less often for quest givers nearby.** A bot does it on its whole way | 1 to 2% of the thinking | Small | Low. A bot could walk past one |

**How much is that of the whole server?** With a few players, 10% of the thinking is about 1% of the server. With 500 players it is about 4%.

Only with very many players:

| | What | What it brings | Work | Risk |
|---|---|---|---|---|
| **5** | Chat: each line goes past all bots | Half of the time of the world thread, but that one is only busy for a quarter | Small | Low |
| **6** | Saving many new characters at the same time. With many raids the writer of the database is at 100%, and logins wait | A shorter login | Medium | Medium: no character may get lost |
| **7** | Empty dungeons stay for 30 minutes, about 8 MB each | Memory: about 6 GB with 732 of them | None: `Instance.UnloadDelay` in `worldserver.conf` | Low. Somebody who comes back later finds the dungeon new |

## Better not

| What | Why |
|---|---|
| Make the path search of the bots faster still | It is less than 1% of a server with a few players |
| More threads | One continent uses one thread. More of them only help with many dungeons and battlegrounds |
| Give bots the large search that makes the [travel nodes](playerbots-travelnode-system.md) | It is 6 to 8 times as slow, so the server could stutter |
| Let the bots of players think less often | They would answer later |

## How to measure

- **The monitor of the module** shows what each action and question costs: [what costs time](advanced-measure-and-debug.md#what-costs-time).
- **Samples of the running server** show which function works at this moment. For example with `perf`, for 40 seconds.

Measure before and after, with the same bots and the same settings. Look at the 95% too, and not only at the average. What brings nothing does not go in.
