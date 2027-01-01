# Debugging: while the server runs, and after a crash

Do not guess. Find out what the bot really did, then change the code. Look at the [known traps](traps.md) first. What
each command prints is in the wiki:
[measure and find mistakes](../../wiki/advanced-measure-and-debug.md) and
[debug commands](../../wiki/Playerbot-Commands.md#17-debug-what-does-this-bot-do-and-why).

## Where to begin

| You see | Use |
|---|---|
| One bot does something strange | `nc +debug move`, `inspect`, then its name in the log |
| Many bots do | `rndbot stats`, `rndbot zones`, then count the lines in the log |
| The server is slow | `pmon` |
| It crashed | [After a crash](#after-a-crash) |
| It stands still, nothing answers | [After a freeze](#after-a-freeze) |
| It works for you, but not for the bot | Look with `.gm off`: a game master sees every phase, and nobody attacks them |

In the console without the dot, in the game with it: `.playerbots rndbot stats`.

## One bot

1. **Let it tell you.** Whisper `nc +debug move` for its way, `+debug spell`, `+debug quest`, or `+debug` for
   everything.
2. **Look inside:** `playerbots inspect <bot> <word>` with `state`, `strategy`, `action`, `target`, `tpos`,
   `position`, `movement`, `hp`, `budget` or `values`. It also works in the console, without a player near the bot.
3. **Read its lines in `Playerbots.log`.** At level 6 (`server set loglevel 1 playerbots 6`, and `Appender.Playerbots`
   must be 6 too) each decision of a bot in the group of a player is there: `T:` is a trigger, `A:` an action with its
   result. `LogInGroupOnly = 0` writes that for all bots: only with a few of them.
4. **Follow it in the code,** from the trigger to the action ([ai-engine](ai-engine.md)). `FAILED` or `USELESS` is no
   error: `Execute` or `isUseful` returned false. Find out which line did.

| `T:` or `A:` | Where the reason is |
|---|---|
| No `T:` at all | The strategy is off, the interval did not pass, or `IsActive` is false. A paused bot skips what is below 100 |
| `T:`, but no `A:` | Something with a higher relevance took the turn |
| `A:... IMPOSSIBLE` | `isPossible`: mana, range, not learned |
| `A:... USELESS` | `isUseful`, or a multiplier made it 0: then the line before it says which one |
| `A:... FAILED` | `Execute` returned false |

## All bots

- **`rndbot stats`** counts what happens, for each 1,000 bots in an hour (`BotEventCounter`). Write it down before and
  after a change. **`rndbot zones`** shows where they are. **`rndbot queststats`** shows which quests go wrong.
- **The log answers "how often" and "where".** Lines begin with a tag, such as `[New RPG]`, `[Travel]`, `[Still]`.
  Count by place and by bot: 460 lines of 23 bots at one spot is one mistake, not 460.
- **Then ask the database** what is special about them: level, side, skills, finished quests. And what is at that spot:
  creatures, `phaseMask`, `spell_area`.

**A log line says what the code thought, not what was true.** Look up where it is written, and under which conditions.
An example: "not under the open sky" was also written for a paused bot, and for one whose flight master was missing.

## Your own log line

The quickest way to the cause: a line at each `return false` of the function, with all values that decide.

- Give it its own tag, such as `[MountProbe]`, so that you can count it. Take it out before you commit.
- Put the bots at the spot, on a **second server**: its own databases, its own ports, its own log folder. Never on the
  server where people play.
- Half of the bots are paused by default. Set `BotActiveAlone = 100` and `BotActiveAloneSmartScale = 0`, and test once more
  with the default ([timing](systems/timing.md)).

## What costs time

`playerbots pmon toggle` starts it, `pmon stack` shows what called what, `pmon map` shows each map apart, and
`pmon reset` begins at zero. In the code, a `PerfMonitorOperation` measures until the end of its block.

- **Read the column `avg of count`.** Expensive each time, or cheap but far too often? That needs another repair.
- A line holds everything that it calls: the time of a value is also in the action that asks for it. Do not add them up.
- **Compare only equal runs:** the same copy of the database, the same number of bots, the same settings, the same
  minutes after the start, nothing else on the computer. Otherwise the difference is not from your change.
- **Two sets of data, such as old and new links:** let the same bots walk the same journeys on two servers at the same
  time, and compare each journey with itself. Free bots choose other journeys each time: with about 1,500 of them on
  each side a difference of 2 in 100 can still be chance.
- **A test of its own is faster than a server.** Detour runs without one: a small program with the real walking maps and
  our own classes compares two searches on thousands of ways in seconds. The server then only has to confirm it.
- `Mean` in `server info` is what players feel. The fullest continent decides it, not the sum of all bots.

## After a crash

The place of the crash is often not the place of the mistake: memory was damaged before, somewhere else.

1. **Get the state of all threads:** `make build-debug && make start-debug`, with fewer bots, because it is slow. After
   the crash it is in `env/dist/crashes`. A server that you compiled by hand: start it in `gdb`, then `bt full` and
   `thread apply all bt`.
2. **Read the end of `Server.log`, `Errors.log` and the console too.** A failed `ASSERT` says its reason there.
3. **Find the first line of our module** in the thread that crashed. Then read what the other threads did at that
   moment.

| You see | It is |
|---|---|
| An address close to 0, such as `0x18` | A missing null check |
| An object full of nonsense, or a virtual call that jumps nowhere | A dangling pointer |
| Two threads in functions of the same object | Two threads on one object |
| A crash inside `malloc` or `free` | Memory damaged earlier. Go to step 5 |
| Hundreds of the same functions | Something calls itself without an end |

4. **Is it a race?** Set `MapUpdate.Threads = 1`. When the crash stays away for a long time, two maps are involved. It
   is a hint, not a proof.
5. **Let the compiler find it,** on a second server. It is 2 to 5 times slower.

| Flag | Finds |
|---|---|
| `-fsanitize=address` | Dangling pointers and double deletes: where it was used, where it was deleted, and where it was made |
| `-fsanitize=thread` | Two threads on one object, also when nothing crashed |

6. **Provoke it.** Such mistakes need a bad moment: log in and out, teleport away from your bots, invite and remove
   them, let the group be on two maps, press the same command twice.
7. **Prove the repair.** Show the crash without it, and the same steps without a crash with it. "It did not crash
   today" proves nothing.

The usual mistakes, and how to prevent them:
[five ways to crash](systems/core.md#five-ways-to-crash-and-how-to-prevent-them).

## After a freeze

The program still runs, but nothing moves. **Do not restart it first:** then the cause is gone.

1. Take the state of all threads:
   `sudo gdb -p $(pgrep -x worldserver) -batch -ex "thread apply all bt" > freeze.txt`
2. Two threads that wait in a lock, each for the other: a deadlock. One thread that is busy in the same loop, each time
   you look: a loop without an end. All wait for the database: a query that waits (`Query`) in the wrong place.
3. `MaxCoreStuckTime` in `worldserver.conf` ends a frozen server after that many seconds. It is off by default.
