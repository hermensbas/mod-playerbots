# Timers: when does a bot think, and which settings decide it

There is not one timer. There are layers, and each one only runs when the layer above it gives it a turn. So a short
time in an inner layer does nothing when an outer one is slow.

| Layer | How often | Decided by |
|---|---|---|
| 1. Update of the world | As fast as it can, at least 10 ms apart. With 3,000 bots about 100 ms: `Mean` in `.server info` | The load. `MapUpdateInterval` in `worldserver.conf` |
| 2. A turn of a bot | 0.1 to 3 seconds | `ReactDelay`, and whether it is active or paused |
| 3. A trigger | Each turn, or after its own interval, or by chance | The code, `RepeatDelay` |
| 4. A value | Calculated again after its own interval | The code |
| 5. An action | One in each turn, and it can make the next turn come later | The code, and the waits of chapter 33 |
| 6. An activity | 2 to 60 minutes | `RpgStatusMinMinutes`, `RpgStatusMaxMinutes` |
| 7. The manager of the bots | Each bot every 1 to 25 minutes | Chapters 10 and 31 |

Chapter numbers are those of `conf/playerbots.conf.dist`.

## A turn of a bot

`PlayerbotAI::UpdateAI` runs in every update of the map, and counts down `nextAICheckDelay`. Only at 0 the bot thinks.
Then the delay starts again (`GetReactDelay`). The first line that fits counts:

| The bot | Setting | Default |
|---|---|---|
| Has a player as master | `ReactDelay` | 100 ms |
| In a dungeon, raid, battleground, arena | `ReactDelay.WhenBotInInstance` | 100 ms |
| In a fight | `ReactDelay.WhenBotInCombat` | 250 ms |
| Active | `ReactDelay.WhenBotActive` | 1,000 ms |
| Paused | `ReactDelay.WhenBotInactive` | 3,000 ms |

- Each bot gets 0 to 200 ms more, always the same for that bot. So they do not all think in the same update.
- An action can ask for a longer wait (`SetNextCheckDelay`), such as the time of a cast. A walk ends the wait early:
  the bot thinks again just before it arrives.
- **100 ms means "in each update of the world"** when the server needs 100 ms for one. A smaller number changes nothing
  then.

## Active or paused

The rule itself is in [design.md](../design.md): nothing else decides whether a bot does something. Here is how it is
calculated.

`BotActivity` decides it, and keeps the answer for about 5 seconds. A paused bot goes on along its way with a short
teleport where nobody sees it (`EnableMinimalMove`), and only looks at triggers with a relevance of 100 or more.

1. **Is a player involved?** Near a player, in the group of one, in a dungeon, in a fight, in a queue: active. The
   `BotActiveAloneForce` settings add the same zone, the guild and more.
2. **Nobody there?** Then the bots take turns: `BotActiveAlone` percent of them, each for 120 to 240 seconds
   (`BotActiveAlone.DurationSeconds`).
3. **Is the server slow?** SmartScale looks at `Mean`. Below `StartAtMean` (80 ms) nothing happens. Above it fewer
   bots are active, those that nobody needs first. At `FullAtMean` (160 ms) only the bots that a player needs are
   left. It is for a server that gets slow for a while.
4. **Is the number true?** `BotActiveAloneNormalizer` counts all active bots once in a second and gives fewer turns when
   there are more than `BotActiveAlone`. Bots in a fight, a flight or a queue have no turn, but they count. Slow, in
   up to ten minutes, and it waits while SmartScale works.

**A pause stops the clocks of a bot:** a journey or a quest place gets its time back (`NewRpgInfo::AddPause`). Only a
visit to a city goes on, else the cities fill up.

**In a pause the surroundings rest too,** and the core does less for the bot:
[what the map does for a bot](core.md#what-the-map-does-for-a-bot).

**What that means in numbers,** with 3,000 bots:

| | Active, a turn each 1.1 s | Paused, a turn each 3.1 s | Full turns in a second |
|---|---|---|---|
| Default, `BotActiveAlone = 50` | 1,500 | 1,500 | about 1,360 |
| `BotActiveAlone = 10` | 300 | 2,700 | about 270 |
| `BotActiveAlone = 100`, SmartScale off | 3,000 | 0 | about 2,700 |

A full turn takes about 0.4 ms (measured on 2026-12-29 with 2,000 active bots). The maps share the work over their
threads, but one continent is one job ([core](core.md)). So the fullest continent decides how long an update takes.

## Triggers and values

**The number in the code is seconds below 100, and milliseconds from 100 on.** `2` = 2 seconds, `2000` = 2 seconds,
`100` = 0.1 second. `1` = each time. This holds for triggers and for values.

A value that is asked three times in one turn is calculated once, when it has an interval. Match the interval to how
often the answer can change, not to how often somebody asks.

**Triggers by chance** draw once in `RepeatDelay` (3 seconds), so for an active bot:

| Trigger | Chance | On average |
|---|---|---|
| "very often" | 1 of 3 | 9 seconds |
| "often" | 1 of 5 | 15 seconds |
| "random" | 1 of 20 | 1 minute |
| "seldom" | 1 of 300 | 15 minutes |

- "timer" fires each second, also when the bot has nothing to do for it. So it is an expensive one. The search for herbs
  and ore has its own: every 2 seconds, and with a player each second ("gather timer").
- `RandomChangeMultiplier = 2` makes all chances twice as high.
- A paused bot does not draw at all. With the default settings such an action happens about half as often as the table
  says.
- Firing is not enough: an RPG action takes nearly every turn, so the action needs `ACTION_BESIDE_RPG` ([rpg](rpg.md)).

## Waits inside an action

Chapter 33 of the settings. They are about behaviour, not about speed:

| Setting | Default | |
|---|---|---|
| `ExpireActionTime` | 5,000 ms | A plan that did not begin by then is dropped |
| `GlobalCooldown` | 500 ms | After an item |
| `LootDelay` | 1,000 ms | Before the next loot |
| `MaxWaitForMove` | 5,000 ms | The longest wait for the end of a walk |
| `RepeatDelay` | 3,000 ms | The same message again, and all triggers by chance |

## The slow clocks

| What | How often | Setting |
|---|---|---|
| The manager looks around | 5 seconds, faster while bots still log in | `RandomBotUpdateInterval`, `RandomBotsPerInterval` |
| Each bot has its turn there | 1 to 25 minutes. A dead or new bot 1 to 5 | `MinRandomBotReviveTime`, `MaxRandomBotReviveTime` (times 5) |
| A dead bot is brought back, when it did not do that itself | 1 to 5 minutes | The same two |
| Teleport and refresh, **only when it has nothing to do** | 30 to 40 minutes at the earliest | `MinRandomBotTeleportInterval`, `MaxRandomBotTeleportInterval` |
| The level brackets count | 5 minutes, and every 15 seconds they change up to 10 bots | `LevelBrackets.CheckFrequency`, `CheckFlaggedFrequency`, `FlaggedProcessLimit` |
| The auction house | 15 minutes | `AH.UpdateInterval` |

These run in the world thread. A teleport is due when two clocks agree: the time is over, **and** the bot has its turn
at the manager **and** has nothing to do. So with 3,000 bots there are far fewer than one in 40 minutes for each bot.

## Which one is it?

What the owner of a server can do is in [the wiki](../../../wiki/install-mod-playerbots-performance-and-config.md). In
the code:

| You see | Look at |
|---|---|
| Bots stand still in front of you | Not a timer. They are active near you, so look at the action (`nc +debug move`) |
| Something by chance happens too often or too seldom | The trigger ("often", "random", "seldom"), not `RepeatDelay`: that one changes all of them |
| Your own bots react late | `Mean`. Above 100 ms, `ReactDelay` cannot help |

## Rules for code

- No timer of your own when a trigger by chance or the interval of a value does it.
- When you need one: keep the last time as `uint32` from `getMSTime()`, and compare with `GetMSTimeDiffToNow`. It is
  safe when the counter starts again after 49 days. For an end that you keep: `MsBefore(now, end)` (`Helpers.h`). Never
  `now < end`, and never `last + time > now`.
- Do not count turns: a turn is 0.1 or 3 seconds.
- Test with `BotActiveAlone = 100` and SmartScale off, or most bots pause while you measure. Then again with the
  default settings.
