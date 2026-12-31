# C++ in mod-playerbots

Module specialization of `cpp-guidelines.md`, which applies in full, with one exception: braces, see rule 3. Read both
for any C++ change. How good and how simple the code must be is in [design.md](design.md): movement and fights perfect,
the rest simple.

## The code standard

| # | Rule | Who checks it |
|---|---|---|
| 1 | clang-format decides the layout | `make check` |
| 2 | A function on one line only inside a class | `make check` |
| 3 | **Braces always, also around a single line.** The core does not want them there. We do: without braces it is too easy to make a mistake | `make check` |
| 4 | One plain sentence above every class, after `///`, so that Doxygen can read it: what is it for | `make check` |
| 5 | One short sentence above every function too, only once: in the header, or in the `.cpp` when it is only there. See [Comments](#comments) | `make check` |
| 6 | No switched-off code | review |
| 7 | A function has 100 lines at most. Rows of a table do not count. An old one that is longer may not grow | `make check` |
| 8 | Every pointer has a clear owner. Never keep the pointer of a player or a creature after the tick, keep the GUID | review |
| 9 | No `NULL`, no `#define` for a number, no cast like `(Player*)` | `make check` |
| 10 | No warnings of the compiler | `make check-warnings` |

- **`make check` starts `apps/codestyle/check.py`.** Without `make`: `python apps/codestyle/check.py`. The layout:
  `make format`, or `check.py --format`.
- **It needs `clang-format` 23.1.1,** another version gives another layout. Install it once:

  | | |
  |---|---|
  | Ubuntu | `sudo apt install -y pipx && pipx install clang-format==23.1.1` |
  | Windows | `python -m pip install clang-format==23.1.1` |

- **Build after `make format`.** It can put a brace in the middle of a line that begins with a macro, such as
  `AI_VALUE(PositionMap&, "position")[name].Set(...)`.
- **A push with a fault is refused.** Switch that on once: `git config core.hooksPath .githooks`.
- **Old code that breaks rule 7 or 9 is in `apps/codestyle/old_code.csv`.** That list may only become shorter. You
  repaired something in it? `check.py --shorten` takes it out.
- **The dungeons and raids** (`src/core/instance/dungeon/`, `src/core/instance/raid/`) are left alone: they are almost the same as in
  the original project, and so its repairs still fit.
- **Who really wrote this line?** The layout and the braces changed nearly every file at once. Git looks through that:
  `git config blame.ignoreRevsFile .git-blame-ignore-revs`.

## Naming and layout

- Methods and public/protected members `UpperCamelCase`; private members `_lowerCamelCase`;
  locals and parameters `lowerCamelCase`. No Hungarian notation, no abbreviated names.
- Float literals always suffixed: `1.0f`. One pointer per declaration: `Player* player`.
  `static` first in a declaration.
- No magic numbers: `constexpr` or `enum` / `enum class`, never `#define`. Standard prefixes
  `SPELL_`, `NPC_`, `ITEM_`, `GO_`, `QUEST_`, `SAY_`, `EVENT_`, `DATA_`, `ACHIEV_`.
- Never redefine `me`; the core reserves it for the scripted object pointer.
- New source files carry the mod-playerbots GPLv2 header (copy it from any file in `src/`). Ported
  files keep their upstream notice and add an in-file "Ported/adapted from <project>" note.

## Comments

**Above a function: what does it do, in one short sentence after `///`.** Doxygen reads it, and so does the next
developer who has never seen the code.

```cpp
/// Searches a way on foot. Empty when there is none.
/// @return false when the bot is not on the ground
bool FindWay(WorldPosition const& goal, float maxDistance);
```

- **Say what the name does not say:** can it be null, the unit, the thread, when it is yes. Not "Gets the way".
- **A parameter only when its name is not enough:** "`maxDistance`: 0 = any distance."
- **Only once.** In the `.cpp` a comment with `//` tells how it works, or why it is so.
- **Not in the dungeons and raids.** They stay as they are.

Code comments and `conf/playerbots.conf.dist` comments follow ASD-STE100 Simplified Technical
English, on top of the `cpp-guidelines.md` rules on when to comment:

- Common words with their one plain meaning; game, engine, and C++ terms are permitted.
- Sentences of 20 words maximum for an instruction, 25 for a description.
- Active voice, simple tenses. Instructions start with the verb.
- No `-ing` forms except in technical names; keep the articles ("the", "a").

## Module APIs

- Logging category is `playerbots`: `LOG_INFO("playerbots", "msg {}", arg)` and siblings.
- Config: every option is declared in `conf/playerbots.conf.dist` with a default and a comment,
  read once at load into `sPlayerbotAIConfig`, and read from there. Never call `sConfigMgr` in bot
  code.
- Bot chat goes through `GetBotTextOrDefault` with an English fallback; the translations ship as
  a SQL update (see `sql-guidelines.md`).
- Overload signatures are checked before copying a nearby call: `PlayerbotAI::CanCastSpell` has
  string, spell-id, GameObject, and coordinate forms, and they do not behave alike.

## Map-thread safety

How the threads work, who owns what, and how to find a mistake is in [systems/core.md](systems/core.md).

Bot AI runs on map threads, in parallel per map. A crash there takes the whole map down.

- No synchronous database queries in actions, triggers, values, strategies, or `PlayerbotAI`:
  no `*Database.Query` / `PQuery`; they block every bot on that map. Factory and login paths on
  the world thread are the exception.
- Anything not thread-safe (group invites, guild operations, login finalisation) goes through
  `RunActionInWorldThread` or `RunInWorldThread` and runs on the world thread.
- The core's long-lived reference rule is per tick here: never hold a raw `Player*` / `Unit*` /
  `Creature*` across ticks; store the `ObjectGuid` and resolve it at use time.
- Every lookup by GUID, target, pet, or map is null-checked before use, with an early exit.
- An override that replaces a base `Execute()` / `IsActive()` either calls the base or keeps its
  guards and side effects.
- Shared state touched from more than one map thread is protected or made thread-local.

## Cost discipline

Every action, trigger, and value runs per bot, per tick, across thousands of bots.

- Triggers are O(1): no scans of the quest log, inventory, nearby units, or group members inside a
  trigger without a cached value behind it.
- Actions gate expensive work behind `isUseful()` / `isPossible()`; `Execute()` never runs a full
  search just to return `false`.
- Loop nesting follows the question being asked; iterating the wrong dimension outermost is the
  usual cause of O(n³) scans. Three levels deep is a restructure signal.
