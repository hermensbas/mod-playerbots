# .agents/docs

Start here. These documents are for everybody who changes the code, people and AI agents. Keep every doc compact and
agent-agnostic.

## Which document for which work

Read them **before** you begin.

| Your work | Read |
|---|---|
| Every change, also a small one | [workflow](workflow.md) |
| The start of a day of work: is there news in cmangos or mod-playerbots? | [workflow](workflow.md#news-in-the-two-projects-that-we-follow) |
| New or changed behaviour of bots | [design](design.md), [traps](traps.md), [cmangos](cmangos.md) |
| A bot does something wrong, a slow server, a crash, a freeze | [debugging](debugging.md) first |
| C++ | [core](systems/core.md), [the rules of the core](cpp-guidelines.md), [the code standard](code-standard.md), [our other rules](cpp-playerbots.md) |
| You look for something, or add a file | [architecture](architecture.md) |
| A strategy, action, trigger, value or multiplier, `AiFactory.cpp` | [ai-engine](ai-engine.md) |
| What bots do all day: quests, cities, gathering | [rpg](systems/rpg.md) |
| Anything that moves a bot | [movement](systems/movement.md) |
| Long journeys, ships, flights, "no path" | [travel-nodes](systems/travel-nodes.md) |
| Spells, classes, targets, healing | [combat](systems/combat.md) |
| Timers, active and paused bots, speed | [timing](systems/timing.md) |
| The add-on, the name of a chat command, or the text of an answer | [multibot](systems/multibot.md) |
| SQL, texts for the chat | [sql-guidelines](sql-guidelines.md) |
| A review, your own too | [code-review](code-review.md), [self-review-rules](self-review-rules.md) |
| A newer AzerothCore under our core | [workflow](workflow.md#a-newer-azerothcore-under-our-core): read every commit |
| A commit or a pull request | [pull-requests](pull-requests.md) |

**Only name what is on GitHub.** Notes on your own computer are of no use for others: link to a document here, a page of
the wiki, or a commit.

## Taxonomy

- Root — task-type docs (`cpp-guidelines.md`, `sql-guidelines.md`, `code-review.md`,
  `self-review-rules.md`, `pull-requests.md`), kebab-case. `cpp-guidelines.md` only points to the one of the
  core.
- `design.md` — the goal, the two references and which one leads for each part, what must be perfect and what is real
  and simple, `BotActiveAlone` as the only switch, KISS and one job for each part. The only place for these rules:
  other docs point to it.
- `architecture.md` — the map of the code: folders, building blocks, who does what, where new code goes.
- `workflow.md` — the steps of every change, and verify every assumption.
- `traps.md` — things that look right and are wrong. Before you write code, and before you search a mistake.
- `cmangos.md` — which part of the cmangos playerbots is which part of ours.
- `debugging.md` — how to find out what a bot did, what costs time, and why the server crashed. For everyone.
- `code-standard.md` — the rules for all C++ code, and what checks them. `wiki/Code-Standard.md` is its short version.
- `<lang>-<topic>.md` — language-scoped specializations: `cpp-playerbots.md` holds the module's
  C++ conventions on top of `cpp-guidelines.md`.
- `ai-engine.md` — the Strategy-Trigger-Action engine: architecture and wiring, routed from any
  strategy, action, trigger, value, or multiplier work.
- `systems/` — one doc for each subsystem, plain kebab-case names: `rpg.md` (what bots do all day), `movement.md` (how
  they get there), `travel-nodes.md` (long journeys), `combat.md` (fights, classes, specs), `core.md` (packets,
  threads, memory), `timing.md` (all timers), `multibot.md` (the add-on for the game client). Guild, dungeon finder and battlegrounds have none yet.

## Two readers, two places

| | `wiki/` and the README | `.agents/docs/` |
|---|---|---|
| For | People: players, owners of a server | Agents and developers who change the code |
| Says | What you see, what you can set, what to type | How the code does it, why, and the rules |
| Never | Names of functions, tables of the database | Steps for owners, lists of commands or settings |
| A small drawing | Mermaid, GitHub draws it | Text with arrows, so that everybody can read the raw file |

- **The README and the wiki are for normal people. They only say which commands there are, what they do, and how to set
  them.** The one page about code is `wiki/Code-Standard.md`. The README has no code standard.
- **Write how it works, not what changed:** no dates, no versions, no "before" and "now", nothing that is only true this
  week. That belongs in the commit message. A number has the conditions of its test, not the day.
- Each fact stands in one of them, and the other one links to it.
- Behaviour or a setting changed? Look at both, in the same change.
- **`conf/playerbots.conf.dist` is short.** A block has its title, then one line for each setting that says what it does, and then
  the settings together. Reasons, examples and numbers go in the page of the wiki that is named below the title of the chapter.
  A warning (`[DANGER]`, `[TOGETHER]`) stays in the file.

## Placing new guidance

- The most specific applicable doc wins.
- Generic C++ lesson that also holds for the core → propose it upstream in the core's
  `cpp-guidelines.md`; module-only C++ lesson → `cpp-playerbots.md`.
- Engine or wiring lesson → `ai-engine.md`.
- Subsystem-specific lesson → `systems/<subsystem>.md`; create it if missing.
- Extend an existing doc before creating a new one.
- A new doc REQUIRES a line in the table above, in the same change.
