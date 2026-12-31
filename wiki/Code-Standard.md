# Our code standard

For everybody who changes the code. **You only play, or you have a server? Then you do not need this page:** go to the
[commands](Playerbot-Commands.md) or the [settings](Playerbot-Configuration.md).

Good bots need good code: simple, readable and safe. And real players come first.

## The rules

| | Rule | Who checks it |
|---|---|---|
| 1 | One layout for all files. `make format` makes it | `make check` |
| 2 | Braces always, also around a single line | `make check` |
| 3 | One short, plain sentence above every class and every function, after `///`: what is it for? Only once: in the header, or in the `.cpp` when the function is only there | `make check` |
| 4 | A function has 100 lines at most. An old one that is longer may not grow | `make check` |
| 5 | No `NULL`, no `#define` for a number, no cast like `(Player*)` | `make check` |
| 6 | No warnings of the compiler | `make check-warnings` |
| 7 | Every pointer has a clear owner. A bot remembers a player or a creature by its GUID, never by its pointer | review |
| 8 | A comment with `//` in the code only for what the code does not say: why. No switched-off code | review |
| 9 | Real players notice nothing: not slower, not different | review and test |

**An example.** The sentence says what the name does not say:

```cpp
/// Searches a way on foot. Empty when there is none.
bool FindWay(WorldPosition const& goal, float maxDistance);
```

## From your change to a pull request

```mermaid
flowchart LR
    change([Your change]) --> format["make format"] --> check["make check"] --> build[Build]
    build --> test["Test in the game"] --> request([Pull request])
```

1. **Once:** install `clang-format`, it makes the layout.

   | | |
   |---|---|
   | Ubuntu | `sudo apt install -y pipx && pipx install clang-format==23.1.1` |
   | Windows | `python -m pip install clang-format==23.1.1` |

2. **Once:** `git config core.hooksPath .githooks`. Now the check runs by itself before each push, and a fault stops it.
3. Make your own copy (fork) of the project on GitHub, and a branch in it. One subject per pull request, and the
   simplest change that does it.
4. `make format`, then `make check`. No `make`? `python apps/codestyle/check.py`.
5. Test it in the game, and write in the pull request how you did that.

**The dungeons and raids** are left alone. They stay almost the same as in the original project, so its repairs still
fit.

## More

| | |
|---|---|
| [All rules with their reasons](../.agents/docs/code-standard.md) | Also what to do with old code |
| [Names, threads and speed](../.agents/docs/cpp-playerbots.md) | What else to know before you write C++ here |
| [The map of the code](../.agents/docs/architecture.md) | What is where, and where your change belongs |
| [What a good bot is](../.agents/docs/design.md) | Why we make something, or leave it out |
