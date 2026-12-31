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

## News in the two projects that we follow

[cmangos playerbots](https://github.com/cmangos/playerbots) and
[mod-playerbots](https://github.com/mod-playerbots/mod-playerbots) get new commits nearly every day. **Agents: look once
at the start of a day of work, and tell the developer what is worth a look.** Do not port anything by yourself.

```
look at the new commits ──> read them ──> tell the developer ──> their choice ──> port ──> new "read up to"
```

| Project | Read up to |
|---|---|
| cmangos playerbots, `master` | [`7886f3e8`](https://github.com/cmangos/playerbots/commit/7886f3e8) (2026-12-29) |
| mod-playerbots, `master` | [`4937c20e`](https://github.com/mod-playerbots/mod-playerbots/commit/4937c20e) (2026-12-30) |

```
git fetch https://github.com/cmangos/playerbots master
git log --no-merges --format='%h %cs %s' 7886f3e8..FETCH_HEAD
git fetch https://github.com/mod-playerbots/mod-playerbots master
git log --no-merges --format='%h %cs %s' 4937c20e..FETCH_HEAD
```

- **Read the change, not only its title,** and look whether ours has the same mistake. The folders differ, the names of
  the files mostly do not.
- **Tell it short:** the commit with its link, what a player notices, whether ours has it too, and your advice: take it,
  or not and why. Nothing new? One sentence is enough.
- **Which project leads** for that part is in [design](design.md#two-references). Raids and dungeons: only after a clear
  yes. Open pull requests do not count, only what is merged.
- **Afterwards** put the last commit that you read in the table above, also when nothing was taken over.

## Taking over a repair of mod-playerbots

The names of the files are the same there, only the folders differ: search for the name of the file. Git follows the
folders with these two settings:

```
git -c merge.directoryRenames=true cherry-pick -Xfind-renames=30% <commit>
```

Look afterwards: the folder `src/Ai` may not be back. Then `make format`, and `make check`.

## A newer AzerothCore under our core

**Be very careful here: read every single commit, without exception.** [Our core](https://github.com/hermensbas/azerothcore-wotlk)
is AzerothCore with a few commits of our own on top. A commit that has nothing to do with bots can still break them, and
most of these mistakes compile without an error.

```
list of new commits ──> read each one ──> a verdict for each ──> repair the module ──> build ──> test cycle ──> push
                                                 │
                                                 └── a choice? ask the maintainer, and wait for the answer
```

| Look for | Example |
|---|---|
| Something that we call has a new name, place or type | The compiler finds it. Is a value counted in another unit now? That it does not find |
| A packet handler got an extra check | "The player must stand next to the NPC": bots call the handler from anywhere, and now nothing happens |
| Something is done later, or a function says "no" now | Our code goes on as if it worked |
| We keep a copy of something of the core | A structure, a list or a number in our code that must be the same as there |
| Speed: per player, per creature, per update | It is small for 10 players and large for 3,000 bots |
| Threads, visibility, how long an object lives | The memory checker and a long run |
| A new database update | It also has to work on a database that exists already |

1. Work in a separate copy of the core and the module, never in the one that runs.
2. Begin with [the changelog of AzerothCore](https://github.com/azerothcore/azerothcore-wotlk/blob/master/doc/changelog/master.md):
   it names changes that break modules, and how to follow them. It does not have all of them.
3. **Write one line for each commit:** does it touch us, and what do we do? "Only a creature script" is a verdict too.
4. Our own commits go on top again. Did AzerothCore repair the same thing? Then ours can go.
5. **The core has instructions for agents too** (its `AGENTS.md` and `.agents/docs/`), and ours build on them. Read what
   changed there. Where ours says something else on purpose, ours counts.
6. Repair what breaks in the module, not in the core. Raid and dungeon scripts: only what is needed to compile.
7. Test everything again afterwards, as if all code is new: classes, movement, groups, battlegrounds, speed, memory.
8. Do it often. A hundred commits are a day of work, five hundred are a risk.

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
