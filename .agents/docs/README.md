# .agents/docs

Task-scoped agent guidance, routed from AGENTS.md's "Mandatory reading per task". Keep every doc
compact and agent-agnostic.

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
- `<lang>-<topic>.md` — language-scoped specializations: `cpp-playerbots.md` holds the module's
  C++ conventions on top of `cpp-guidelines.md`.
- `ai-engine.md` — the Strategy-Trigger-Action engine: architecture and wiring, routed from any
  strategy, action, trigger, value, or multiplier work.
- `systems/` — one doc for each subsystem, plain kebab-case names: `rpg.md` (what bots do all day), `movement.md` (how
  they get there), `travel-nodes.md` (long journeys), `combat.md` (fights, classes, specs), `core.md` (packets,
  threads, memory), `timing.md` (all timers). Guild, dungeon finder and battlegrounds have none yet.

## Two readers, two places

| | `wiki/` and the README | `.agents/docs/` |
|---|---|---|
| For | People: players, owners of a server | Agents and developers who change the code |
| Says | What you see, what you can set, what to type | How the code does it, why, and the rules |
| Never | Names of functions, tables of the database | Steps for owners, lists of commands or settings |

- Each fact stands in one of them, and the other one links to it.
- Behaviour or a setting changed? Look at both, in the same change.

## Placing new guidance

- The most specific applicable doc wins.
- Generic C++ lesson that also holds for the core → propose it upstream in the core's
  `cpp-guidelines.md`; module-only C++ lesson → `cpp-playerbots.md`.
- Engine or wiring lesson → `ai-engine.md`.
- Subsystem-specific lesson → `systems/<subsystem>.md`; create it if missing.
- Extend an existing doc before creating a new one.
- A new doc REQUIRES adding its routing bullet to AGENTS.md's "Mandatory reading per task" in the
  same change.
