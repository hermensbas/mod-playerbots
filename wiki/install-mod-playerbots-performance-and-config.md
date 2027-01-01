# 4. A fast server with bots

Do this when the server runs, and only when you need it. The defaults are made for 3000 bots. We assume a processor with 8 cores (16 threads), and 32 GB of memory: our `worldserver.conf` is based on that.

**Do these pages in this order:**

| Step | Page |
|---|---|
| 1. Server and maps | [install-guide-core-map-generation](install-guide-core-map-generation.md) |
| 2. Database | [installation-database-and-config](installation-database-and-config.md) |
| 3. Playerbots and settings | [install-mod-playerbots-and-config-settings](install-mod-playerbots-and-config-settings.md) |
| **4. Speed** | You are here |
| 5. Auction house | [playerbots-ah-config](playerbots-ah-config.md) |

## Is my server fast enough?

Type `.server info` in the game, and look at **Mean**:

| Mean | It means |
|---|---|
| Below 100 ms | Good |
| 100 to 150 ms | Full. The server already lets fewer bots think |
| Above 150 ms for a long time | Too many bots |

Look at it 15 minutes after the start. While the bots log in, the number is always high.

## What helps, best first

### 1. Fewer bots

Lower `Playerbots.MinRandomBots` and `Playerbots.MaxRandomBots`. Nothing else helps as much.

### 2. MySQL

Did you do [step 3 of the database page](installation-database-and-config.md#step-3-make-mysql-fast-enough-for-bots)? Without it players wait for the disk.

### 3. Threads

`MapUpdate.Threads` in `worldserver.conf` is how many maps the server works on at the same time: **3** for 4 cores, **5** for 6 cores, and **8** for 8 cores or more. Count the real cores, not the threads of the processor.

One continent always uses one thread. So more threads help with many dungeons and battlegrounds, and not with one busy continent. There only a **faster** processor helps.

How the threads work, how you see whether you need more, and all other settings of the core for speed: [The settings of the core for speed](core-performance-config.md).

### 4. How many bots think

**One rule decides what a bot does: it is active, or it is paused.**

| | What it does |
|---|---|
| **Active** | Everything: quests, fights, cities, stops at vendors, crafting, fishing |
| **Paused** | It only goes on along its way. All the rest waits for its turn |

- **Bots near you never pause:** within 150 yards, in your group, and in a battleground.
- **These are active too, until the server gets slow:** all bots in your zone and in your guild, and each bot in a dungeon or a fight.
- **All others take turns.** `BotActiveAlone = 50` means: 50 of 100 are active, each for 2 to 4 minutes, then the next ones.
- **No other setting changes this.** The weights say what an active bot does, and never whether it does something.

So do you want more life far away from you? Raise `BotActiveAlone`. Is the server slow? Lower it.

**Two helpers watch over this number.** They do different things:

| | The Normalizer | SmartScale |
|---|---|---|
| **What for** | The number that you chose is true | The server stays fast |
| **What it looks at** | How many bots are active | How long the server needs for an update (`Mean`) |
| **When it works** | Always | Only while the server is slow, from a `Mean` of 80 ms on |
| **How fast** | Slowly, in small steps | Within half a minute |
| **Setting** | None, it is always on | `BotActiveAloneSmartScale` |

- **Why the Normalizer?** Without it, one turn leads to more: a chain of triggers. A bot that has its turn starts a fight or a flight, and stays active until that is over. Meanwhile the next ones get their turn. And a paused bot woke up each time a creature attacked it. So with `BotActiveAlone = 10`, 27 of 100 bots were active. Creatures leave a paused bot alone now, and the Normalizer does the rest. It counts all active bots, and gives fewer turns until 10 is really 10. In the same way 50 stays around 50, and does not become 70 because of that chain. After a start it needs up to ten minutes for that.
- **Why SmartScale?** A server can get slow for a while: a raid, many players in one place, a backup. Then fewer bots are active, those far away from players first. When the server is fast again, they come back by themselves.

```
 BotActiveAlone = 50
        |
        v
 Normalizer: 50 stays 50        ->  too many active? fewer turns
        |
        v
 SmartScale: is the server slow? ->  yes: even fewer, for a while
        |
        v
 Bots near you: always active
```

| Setting | Default | What it does |
|---|---|---|
| `BotActiveAlone` | 50 | Percent of the bots that is active, while no player needs them |
| `BotActiveAloneForce.WhenInZone` | 1 | All bots in the zone of a player are active |
| `BotActiveAloneForce.WhenInRadius` | 150 | All bots within 150 yards of a player are active |
| `BotActiveAloneSmartScale` | 1 | Fewer bots are active when the server gets slow |
| `...StartAtMean`, `...FullAtMean` | 80, 160 | At a Mean of 80 ms it starts to scale down. At 160 ms it is scaled down as far as possible: only the bots that a player needs are active |

**What does it cost?** Measured with 3,000 bots and no player, on a fast computer (Ryzen 9 7945HX). Yours can be slower, so look at the difference between the lines:

| `BotActiveAlone` | Mean | Finished quests in 10 minutes |
|---|---|---|
| 10 | 6 to 7 ms | about 400 |
| 30 | 16 ms | about 825 |
| 100 | 62 to 63 ms | about 1,400 |

Choose what fits you:

| I want | Settings |
|---|---|
| The normal way | Leave the defaults |
| A lighter server: a slower computer, or many real players | `BotActiveAlone = 10` |
| A world that lives everywhere, on a strong computer | `BotActiveAlone = 100`, SmartScale stays on |
| As light as possible | `BotActiveAlone = 1` and `WhenInZone = 0` |
| No bots while nobody plays | `DisabledWithoutRealPlayer = 1` |

### 5. The start

`RandomBotMaxLoginsPerSecond = 10`. With 3000 bots the start takes 5 minutes. A higher number is faster, but the server stands still in that time.

## What does **not** help

- **`ReactDelay` lower than 100** (chapter 30). Bots do not get better, and half the time is twice the work. The times are already dynamic: a bot in a dungeon thinks every 100 ms, in a fight every 250 ms, on its own every second, and a paused one every 3 seconds.
- **Anything in the part ENGINE.** It decides how bots behave. It is not for speed.
- **More threads than cores.**

## Memory

With 3000 bots the worldserver uses about 10 GB, and MySQL about 6 GB with our settings.

| Too little memory? | |
|---|---|
| `PreloadAllNonInstancedMapGrids = 0` | The world loads piece by piece |
| Fewer bots | |
| `innodb_buffer_pool_size = 2G` | MySQL uses less |

Do you want to know exactly what costs time? [Our own analysis](performance_analyzed.md), and [measure it yourself](advanced-measure-and-debug.md#what-costs-time).

**Next:** [5. The auction house](playerbots-ah-config.md)
