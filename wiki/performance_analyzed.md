# Performance, analyzed: where the time goes, and what we could still solve

> **Advanced.** Only want a faster server? Then read [a fast server with bots](install-mod-playerbots-performance-and-config.md). This page is for everybody who wants to know what costs time, and for developers who want to make it faster.

Measured on 2027-01-01, on a computer with 24 threads (Ryzen 9 7945HX), with the default settings of that day: 10% active bots.

- **Measured** = seen in a test.
- **Estimate** = calculated or judged from a measurement. Measure it first, before you build it.

**On this page:** [Where the time goes](#where-the-time-goes) · [What bots do with their time](#what-bots-do-with-their-time) · [Solved already](#solved-already) · [What we could solve](#what-we-could-solve) · [Better not](#better-not) · [How it was measured](#how-it-was-measured)

## Where the time goes

| Part of the work of all maps | 3,000 bots, no player | 3,000 bots and 500 players |
|---|---|---|
| Creatures near bots and players | **46%** | 29% |
| Bots and players without the thinking: auras, who sees whom, movement | about 40% | about 30% |
| Thinking of the bots | **14%** | 41% |
| One update of the server, on average | 59 ms | 165 to 188 ms |

- **With a few players, the bots' thinking is a small part.** Each bot kept the creatures around it awake, and that cost the most. This table is from before that was repaired: see [paused bots cost nearly nothing](#paused-bots-cost-nearly-nothing).
- **With hundreds of players, the thinking is the largest part.** The bots in the group of a player think ten times in a second, other bots about once.

**Why does a server get slow so suddenly?** One continent uses one thread. When the work of one second needs nearly a whole second, the updates get longer and longer, as in a traffic jam. So a little less work can bring a lot, and a little more can be too much.

## What bots do with their time

Of the thinking only, with 3,000 bots and no player. Some parts overlap, so they do not add up to 100. Measured before the new search for the ways, see [solved already](#solved-already).

| Part | Share |
|---|---|
| Asking all questions: "low health?", "an enemy near?", "loot near?" | 38% |
| Doing what was chosen | 34% |
| Looking for units nearby | 8% |
| Long journeys, with the search for the way | 8% |
| The search for its own way | 6% |
| Looking through its bags, and what an item is worth | 6% |

The most expensive single thing is **doing a quest**, with the walk to it: 12 to 14%. Searching a way is not expensive. Searching a way **that does not exist** was, and the most expensive part of it is [solved now](#solved-already).

## Solved already

Together they made an update with 500 players and 3,000 bots about 40% faster: from 290 to about 170 ms (measured).

| What | It took | Now |
|---|---|---|
| Each decision of a player's bot went into the log | 15% of the thinking | 1% |
| Each bot looked at all players, also after it found one nearby | 6% | 2% |
| A ghost searched for a safe place beside its body ten times in a second | 5% | Once in 3 seconds |

**After this analysis** the bots got a new search for their ways:

| What | It took | Now |
|---|---|---|
| One search of 6 to 60 yards on a continent | 0.029 ms | 0.012 ms |
| The same in a dungeon or raid | 0.022 ms | 0.016 ms |
| "Is my goal on a closed piece of ground?", once for each long journey. The bot remembers the answer now | 1.6 to 1.8 ms | 0.02 to 0.04 ms |
| Each step of a walk | Searched twice | Searched once |
| The next goal on a long journey | 150 yards ahead | 40 yards ahead, so each search is shorter |

- **Many bots travel at the same time:** the thinking took 82% of what it took before (one reading of 40 seconds, 1,500 bots, all active).
- **Bots do what they want:** no difference, 46 to 48 ms for an update before and after. The search is a small part of all the work.

[All numbers of the new search](../src/bot/navigation/README.md#7-the-old-and-the-new-botpathgenerator).

Do you want the decisions in the log again, to find a mistake? [The log of the bots](advanced-measure-and-debug.md#the-log-of-the-bots).

### Paused bots cost nearly nothing

Half of the bots pause with the default settings, and 9 of 10 with `BotActiveAlone = 10`. They thought less, but all the rest went on: the creatures around them, a full update in each round of the server, and messages for a game client that they do not have. That is gone now.

3,000 bots, no player, each measured for 10 minutes on 2027-01-01:

| Active bots | 10% | 30% | 40% | 80% | 100% |
|---|---|---|---|---|---|
| **Mean before** | 30 ms | not measured | 46 ms | 68 ms | 80 ms |
| **Mean now** | **6 to 7 ms** | **16 ms** | not measured | not measured | **62 to 63 ms** |
| 95% of the updates, before | 66 ms | | 98 ms | 118 ms | 132 ms |
| 95% of the updates, now | 22 ms | 35 ms | | | 98 to 101 ms |
| Creatures and objects awake, before | 64,000 | | 66,000 | 71,000 | not counted |
| Creatures and objects awake, now | 31,000 | 44,000 | | | 65,000 to 69,000 |
| Finished quests in 10 minutes, before | 307 | | 810 | 1,295 | 1,395 |
| Finished quests in 10 minutes, now | 377 to 430 | 825 | | | 1,377 to 1,457 |

| What changed | In cmangos |
|---|---|
| Creatures that only paused bots see stand still | Yes, even for all bots |
| Creatures do not attack a paused bot. Each attack woke it up | No |
| The server no longer writes down for a bot what it sees. Nobody read it | Yes |
| A paused bot gets its update 4 times in a second, and not in each round (20 to 50 times) | 10 times, for everybody |
| Creatures that stand around get one every 0.5 to 1 second, those that wander a little every 0.25 to 0.5 | Yes, also next to players |
| Patrols, and the pets of paused bots, 4 times in a second | No |
| `BotActiveAlone = 10` is a real 10% now, and not 27% ([how](install-mod-playerbots-performance-and-config.md#4-how-many-bots-think)) | No |

- **Real players notice nothing.** Near a player with a game client everything gets each update, also what that player cannot see. The same in a fight, and in dungeons, raids and battlegrounds.
- **It needs our version of AzerothCore.** Most of it is in the core, so the core and this module have to be of the same version.
- **The gain is largest with few active bots.** At 100% nobody pauses, and a fifth is left.

**Not solved yet:** with 100% active bots an update gets slowly longer, from about 58 to 67 ms in ten minutes. At 10% and 30% that does not happen. The cause is not known.

## What we could solve

Sorted by what it brings on a server with a few players.

| | What | What it brings | Work | Risk |
|---|---|---|---|---|
| **1** | **Ask fewer questions.** In each turn a bot asks hundreds of them, such as "can I fish here?" | Estimate: 5 to 10% of the thinking | Medium | Medium. Nothing may react later in a fight, so only questions without a hurry |
| **2** | **Remember what is in the bags.** What an item is good for and what it may cost is worked out again and again. "Should I sell this at the auction house?" takes up to 2 ms | Estimate: 3 to 5% of the thinking | Medium | Low to medium. A bot must notice at once when it gets or loses an item |
| **3** | **Look around once.** Enemies, enemy players, NPCs and targets each search the same ground | Estimate: 2 to 4% of the thinking | Medium | Medium. Each choice of a target uses these lists |
| **4** | **Ask less often for quest givers nearby.** A bot does it on its whole way | Estimate: 1 to 2% of the thinking | Small | Low. A bot could walk past one |

**First find out:** at 10% active bots there is a short peak of about 45 ms, a bit more than once in a second. What makes it is not known.

**How much is that of the whole server?** With a few players, 10% of the thinking is about 1% of the server. With 500 players it is about 4%.

### Only with very many players

| | What | What it brings | Work | Risk |
|---|---|---|---|---|
| **5** | Bots of players think ten times in a second, also when everybody stands still | Not measured, probably much | Small | **High:** they would answer later. Better not |
| **6** | Chat: each line goes past all bots | Half of the time of the world thread, but that one is only busy for a quarter | Small | Low |
| **7** | Saving many new characters at the same time. In a test with many raids the writer of the database was at 100%, and logins waited | A shorter login | Medium | Medium: no character may get lost |
| **8** | Empty dungeons stay for 30 minutes, about 8 MB each | Memory: about 6 GB with 732 of them | None: `Instance.UnloadDelay` in `worldserver.conf` | Low. Somebody who comes back later finds the dungeon new |

## Better not

| What | Why |
|---|---|
| Make the path search of the bots faster still | It was 6% of the thinking before the new search, so below 1% of a server with a few players. Now it is probably even less |
| More threads | One continent uses one thread. More of them only help with many dungeons and battlegrounds |
| Give bots the large search that makes the [travel nodes](playerbots-travelnode-system.md) | 6 to 8 times as slow with its first version, and the newest one looks at even more ground. The server could stutter (the times are measured in a test program, the stutter is calculated) |

## How it was measured

- **Samples of the running server** for 40 seconds: which function works at this moment, up to 250 times in a second. Once with 3,000 bots and no player, and once with 500 test players who quest, fight and travel.
- **The monitor of the module** with 1,500 bots, for the single actions and questions. You can use it too: [what costs time](advanced-measure-and-debug.md#what-costs-time).

One run each, so take the numbers as a good impression. About 1,120 to 1,180 of the 3,000 bots were active in the runs with 500 players.

Do you want to solve one of these? Measure before and after, with the same bots and the same settings. What brings nothing does not go in.
