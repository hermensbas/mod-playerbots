# How we work: review, code, review, build, test

For every change, also a small one. Do not skip a step because it looks simple.

```
review what is there ──> plan, and a yes ──> code ──> review twice ──> build ──> test ──> report
         ^                                                                        │
         └────────────── another cause than you thought, or something broke ──────┘
```

| Step | What you do | Done when |
|---|---|---|
| **1. Review what is there** | Read our code from the trigger to the action, then the same in [cmangos](cmangos.md), then what the core does with it. Look at the [known traps](traps.md) | You can show the cause, not only name it |
| **2. Tell the plan** | In simple words: what a player notices, what you change, what you do not, how you test it. Then wait for a yes. It is also the yes to build and test | The maintainer agrees. Does the cause turn out to be another one? Then tell it again |
| **3. Code** | The smallest change that solves it, by the rules of [design](design.md) and the [code standard](cpp-playerbots.md#the-code-standard) | It compiles, and `make check` has no faults |
| **4. Review it twice** | First against cmangos and the core: is it complete and the same? Then for mistakes: other callers, a paused bot, a bot with a player, another map, an empty list, a real player | Both times you read the whole change again |
| **5. Build** | All of it, not only your files | No errors, no new warnings |
| **6. Test on the test server** | A **second** server with its own databases and ports. Never the one where people play | You counted that the new code runs, and that the rest still works |
| **7. Report** | What you saw, with numbers. Also what you did not test, and where you were wrong | |

## Taking over a repair of mod-playerbots

The names of the files are the same there, only the folders differ: search for the name of the file. Git follows the
folders with these two settings:

```
git -c merge.directoryRenames=true cherry-pick -Xfind-renames=30% <commit>
```

Look afterwards: the folder `src/Ai` may not be back. Then `make format`, and `make check`.

## Verify every assumption

**An assumption is not a fact, wherever it comes from:** cmangos, our core, our own code, the game data, a comment, a
document, this one too, your memory, or plain logic. "It must be so" is the moment to look.

| You assume | Verify it |
|---|---|
| "cmangos does it like this" | Open the function, and the ones that it calls. Do not trust its name |
| "The core allows this" | Read the check in the core. It often has a condition that nobody expects |
| "Our code does this" | Follow it to the last function. Is it registered? Does its setting allow it? |
| "Nobody uses this" | Search again without case, and for another name. No hits is a reason to doubt the search first |
| "The NPC, the item, the quest is there" | Ask the database, and look in the game with `.gm off` |
| "This is the cause" | Take it away: does the mistake go too? Put it back: does it come back? |
| "This makes it faster" | Two equal runs, before and after ([debugging](debugging.md#what-costs-time)) |
| "This never happens" | Count it in a run |

**Can you not verify it?** Then say so: "I assume", and what would prove it. A guess that looks like a fact costs more
time than an open question.
