# Measure and find mistakes

> **Advanced.** To make a server faster, begin with [Speed](install-mod-playerbots-performance-and-config.md). For an error, begin with [Something does not work](Troubleshooting.md).

## What do all bots do?

Type this in the console of the server:

| Command | What you see |
|---|---|
| `playerbots rndbot stats` | How many bots there are and what they do. The travel nodes and their links. Quests, deaths and journeys per hour. Bots with a problem, such as no weapon, full bags or new spells that they did not learn yet |
| `playerbots rndbot zones` | How many bots there are in each zone, the busiest first |
| `server info` | **Mean** is how long one update of the world takes. Below 100 ms is good |

Did you change something? Write down `rndbot stats` before and after, with the same number of bots, and at least 15 minutes after the start.

## What costs time?

| Command | What it does |
|---|---|
| `playerbots pmon toggle` | Starts to measure. Type it again to stop |
| `playerbots pmon total` | The time of each thing that bots do, added up since the start |
| `playerbots pmon stack` | The same, and what called it. Very long |
| `playerbots pmon map` | The same for each map apart |
| `playerbots pmon tick` | The same for one update of the server, on average |
| `playerbots pmon reset` | Starts at zero |

They go together too, such as `pmon tick map`. The kinds of lines:

| Kind | What it is |
|---|---|
| `Trigger` | Is there a reason to do something? |
| `Check` | Is an action useful, and is it possible? |
| `Action` | The bot does it. `count` is how often |
| `Value` | Something that a bot looks up, such as the nearest enemies |
| `Mult` | A rule that makes an action more or less important |
| `RndBot` | What the server does for all bots together. All maps wait for this |
| `Total` | The complete turns of the bots |

A line holds the time of everything that it calls. The last two lines say what one real turn of a bot costs, and how much time the busiest map needs. Do not use the average of `Total` for that: it also counts the moments when a bot only waits. The same numbers are in `pmon_total.json` or `pmon_tick.json`, in the folder of `LogsDir`.

For numbers that you can compare: set `BotActiveAlone = 100` and `BotActiveAloneSmartScale = 0`, wait until all bots are logged in, and measure for 5 minutes. Set them back after it.

## What does this bot do, and why?

Whisper `nc +debug move` to a bot, and it tells you each step on its way. For everything else that a bot can tell you: [Debug](Playerbot-Commands.md#17-debug-what-does-this-bot-do-and-why).

## The log of the bots

`Playerbots.log`, in the folder of `LogsDir`. Search for a name, or for one of these words:

| Word | About |
|---|---|
| `[New RPG]` | What a bot chooses to do, and its quests |
| `[Travel]`, `[Path]` | Journeys, and the search for a way |
| `[Still]`, `[Unstuck]` | Bots that stand still for minutes, and how they got free |
| `[Death]`, `[Flee]` | Who killed it, and when it ran |
| `[Guild]`, `[Craft]`, `[Fish]` | Guild, professions, fishing |

Do you want every decision of the bots in your group too? Type this in the console, and a `5` instead of the `6` when you are ready:

```
server set loglevel 1 playerbots 6
```

Then `T:` is a reason, and `A:` an action.

| Behind `A:` | It means |
|---|---|
| `OK` | It did it |
| `FAILED` | It did nothing this time. **No error:** often there was nothing to do |
| `USELESS` | It did not need it |
| `IMPOSSIBLE` | It could not: no mana, too far, not learned |
| `PREREQ` | It does something else first |

A real error begins with `Error in`. Then it says which action, of which bot, and why.

You need this in `worldserver.conf` (`make config` does it):

```ini
Appender.Playerbots=2,6,1,Playerbots.log,w
Logger.playerbots=5,Console Playerbots
```

Is there a `5` in the first line? Then the decisions do not get into the file, also with the command above.

Use level 6 only for a short time. In a test with 200 players it cost about a quarter of the speed, and 60 MB of disk space a minute.

## The server crashes

A report is only useful when it says where it happened. With `make`:

```bash
make stop && make build-debug && make start-debug
```

This server is slow, so use fewer bots. After the next crash, the state of all threads is in `env/dist/crashes`. By hand, without a new compile: see [a crash](Troubleshooting.md#slow-or-a-crash).

Do you want to find it in the code yourself? [How to find such a mistake](../.agents/docs/debugging.md#after-a-crash), for developers.
