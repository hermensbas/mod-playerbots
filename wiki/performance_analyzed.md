# Performance, analyzed: where the time goes, and what we could still solve

> **Advanced.** Only want a faster server? Then read [a fast server with bots](install-mod-playerbots-performance-and-config.md). This page is for everybody who wants to know what costs time, and for developers who want to make it faster.

Measured on 2027-01-01, on a computer with 24 threads (Ryzen 9 7945HX), with our default settings.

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

- **With a few players, the bots' thinking is a small part.** Each bot keeps the creatures around it awake, and that costs the most. So fewer bots help more than any setting.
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

## What we could solve

Sorted by what it brings on a server with a few players.

| | What | What it brings | Work | Risk |
|---|---|---|---|---|
| **1** | **Creatures rest when only paused bots are near.** Now a paused bot keeps them awake, just as a player does | Estimate: 15 to 25% of the whole server | Medium: two small places in AzerothCore itself, not in this module | Medium. Players notice nothing, because they always wake everything around them. But creatures no longer attack a paused bot that walks by |
| **2** | **Ask fewer questions.** In each turn a bot asks hundreds of them, such as "can I fish here?" | Estimate: 5 to 10% of the thinking | Medium | Medium. Nothing may react later in a fight, so only questions without a hurry |
| **3** | **Remember what is in the bags.** What an item is good for and what it may cost is worked out again and again. "Should I sell this at the auction house?" takes up to 2 ms | Estimate: 3 to 5% of the thinking | Medium | Low to medium. A bot must notice at once when it gets or loses an item |
| **4** | **Look around once.** Enemies, enemy players, NPCs and targets each search the same ground | Estimate: 2 to 4% of the thinking | Medium | Medium. Each choice of a target uses these lists |
| **5** | **Ask less often for quest givers nearby.** A bot does it on its whole way | Estimate: 1 to 2% of the thinking | Small | Low. A bot could walk past one |

**How much is that of the whole server?** With a few players, 10% of the thinking is about 1% of the server. With 500 players it is about 4%.

### Only with very many players

| | What | What it brings | Work | Risk |
|---|---|---|---|---|
| **6** | Bots of players think ten times in a second, also when everybody stands still | Not measured, probably much | Small | **High:** they would answer later. Better not |
| **7** | Chat: each line goes past all bots | Half of the time of the world thread, but that one is only busy for a quarter | Small | Low |
| **8** | Saving many new characters at the same time. In a test with many raids the writer of the database was at 100%, and logins waited | A shorter login | Medium | Medium: no character may get lost |
| **9** | Empty dungeons stay for 30 minutes, about 8 MB each | Memory: about 6 GB with 732 of them | None: `Instance.UnloadDelay` in `worldserver.conf` | Low. Somebody who comes back later finds the dungeon new |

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
