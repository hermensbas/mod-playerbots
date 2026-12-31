# The code standard

The rules for every change of the C++ code, with their reasons. The short version for people is
[Our code standard](../../wiki/Code-Standard.md): change a rule here? Then change it there too. Names, threads and cost
are in [cpp-playerbots.md](cpp-playerbots.md).

## The rules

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
- **The dungeons and raids** (`src/bot/instance/dungeon/`, `src/bot/instance/raid/`) are left alone: they are
  almost the same as in the original project, and so its repairs still fit.
- **Who really wrote this line?** The layout and the braces changed nearly every file at once. Git looks through that:
  `git config blame.ignoreRevsFile .git-blame-ignore-revs`.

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
