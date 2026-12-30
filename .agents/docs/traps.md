# Known traps

Things that look right and are wrong. Each one cost somebody hours. Read this before you write code or search a
mistake. Found a new one? One line, with what is true.

## The bot

| You think | True is |
|---|---|
| A bot is where the ground is | By rounding it often stands a few hundredths below it. Never compare `z < ground` without a margin |
| The master is near | It can be on another map, in another thread, or the bot itself. Ask `IsSafe` and compare with `bot` |
| The core knows the state of a bot as that of a player | A client tells the core when it swims, falls or lands. A bot has no client: `BotMovementFlags` does it. See [a client, and a bot](systems/core.md#a-client-and-a-bot) |
| Every bot does this now | With the default settings 9 of 10 are paused ([timing](systems/timing.md#active-or-paused)) |
| `IsFreeAlt` finds the character of a player | Not while its player is online. Before a bot uses money, a bank or things, ask `IsRandomBot(bot)`, and `!HasGameClientMaster()` when a player could get them. An altbot once could empty the bank of its player |
| `GetPlayer(event)` is the one who asks | It is the one that the player has selected: another player, or the bot itself. Who asks is `event.getOwner()` |
| The bot does an order when it can | An order comes once. An action that returns false because the bot walks has lost it: stop first, then act |
| A bot has `grind`, so it attacks | An altbot and a bot in the group of a player do not have it. For a quest or its own work `FightsForItsWorkTrigger` does it |
| A new field in `NewRpgInfo` ends with the activity | Only when `NewRpgInfo::Reset` clears it |
| A paused bot does not come here | It does when the relevance is 100 or more. `ACTION_PASSTHROUGH` is 100. Ask `AllowActivity` in the trigger |

## The engine

| You think | True is |
|---|---|
| `2` and `2000` as an interval are different | Both are 2 seconds: below 100 it counts seconds. `1` = each time, not one second |
| The action returned true, so it worked | True only ends the turn. True without doing something blocks the bot |
| My small action gets its turn | An RPG action takes nearly every turn. Use `ACTION_BESIDE_RPG` |
| My rule is right, so all is well | Two right rules can undo each other for ever: "free aura" gave a paladin another aura, and the rule for its favourite one took it back. Watch the bot for a minute, and let one rule ask the other |
| It compiles, so it runs | A name that is in no context never runs, and nothing says so ([ai-engine](ai-engine.md#wiring-checklist)) |

## The world

| You think | True is |
|---|---|
| The NPC of the data is there | A quest, an event or a phase can hide it. Ask `TravelMgr::IsThere`, and look with `.gm off` |
| Map 530 is Outland | The start zones of the blood elves and draenei are on it too. A bot of level 5 there is normal |
| Both sides have the same quest | Often there are two with one name. `AllowableRaces`: 1101 = Alliance, 690 = Horde, 0 = both |
| A path was found, so it arrives | It can be a part of the way (`PATHFIND_INCOMPLETE`). Compare its end with the goal |
| The table is as I remember it, or as in `data/sql/base` | Updates change it. `creature.id1`, `id2` and `id3` became one `creature.id` in June 2026. Ask the database: `DESCRIBE` |

## Searching and measuring

| You think | True is |
|---|---|
| The log line says why | It says what the code thought. Look up all conditions in front of it |
| It fails there, so the mistake is there | A fallback may have tried something else first, and hides the first mistake. Look for the first one |
| No hits, so it does not exist | Search without case, and by another name: `[New RPG]`, `[New rpg]` and `[NEW RPG]` are all in the log |
| The number is lower, so my change helped | Only between two equal runs ([what costs time](debugging.md#what-costs-time)) |
| The test passes, so my rule works | Test without the rule too, for example with `co -avoid aoe`. Only the difference proves it |
| The table `character_aura` has the auras of a bot | It misses many, such as stances and the auras of a paladin. Select the bot and use `.list auras` |
| One strange number is a mistake | Look who made it. One stuck bot made 34 of 70 failed journeys |
| The setting in the file counts | A variable of the system wins (`AC_PLAYERBOTS_...`), and the file with `.dist` does nothing |
