# Architecture: what is where, and who does what

More detail: [packets, threads and memory](systems/core.md), [timers](systems/timing.md), the [engine](ai-engine.md),
and [what we want to build](design.md).

## From the world to a spell

```
AzerothCore ── hooks (src/hook) ──> PlayerbotAI, one for each bot (src/heartbeat)
                                          │  one turn
                                          v
                                       Engine: which triggers are active, and which action goes first
             strategies choose the set ───┤
             values answer questions ─────┤
             multipliers change the order ┤
                                          v
                                       one Action ──> casts, walks, talks, buys: always through the core
managers (...Mgr) keep what all bots share: routes, items, guilds, texts
```

## The building blocks

| | Its job | Example | It never |
|---|---|---|---|
| **Strategy** | A set of behaviour that is on or off: which triggers lead to which actions, and how important they are | `BearDruidStrategy`, `NewRpgStrategy` | does something itself |
| **Trigger** | Says **when**: yes or no | "low health", "do quest status" | searches, or changes something |
| **Action** | Does **one thing** | "new rpg do quest", "eat" | decides about another action |
| **Value** | Answers **one question**, and remembers the answer for a short time | "nearest npcs", "item usage" | changes the world |
| **Multiplier** | Makes an action more or less important, or forbids it (0) | `NewRpgDoQuestMultiplier` | does something itself |
| **Context** | The list of names: connects "eat" to its class | `ActionContext.h`, `DruidAiObjectContext.cpp` | has logic |
| **Manager** | Keeps data that all bots share, mostly made once at the start | `TravelMgr`, `ItemSourceMgr` | thinks for one bot |

A name that is in no context compiles, and never runs. The checklist is in [ai-engine.md](ai-engine.md).

## Where to find what

Every file is in the folder of its owner: **which topic is responsible for it?** The foundation of a topic stands directly
in its folder, the details in the subfolders. New code uses only what is below it in this table (old code does not
always, and everybody uses `PlayerbotAI`):

| `src/` | |
|---|---|
| `hook/` | Here AzerothCore calls us. `hook/worldthread/` brings work to the world thread |
| `command/` | The `.playerbots` commands. Their texts are in `PlayerbotCommandHelp.h` |
| `bootstrap/` | A bot is made and logs in. `AiFactory`: its engines, and which strategies it starts with. `generator/`: talents, gear, supplies. `login/`: `PlayerbotMgr`, each login and logout, and the bots of one player |
| `heartbeat/` | What the server updates, again and again. `PlayerbotAI`: one bot, its turn, its state. `PlayerbotAIBase`: is it time for the next turn? `BotActivity`: which bots may think now. `population/`: the bots of the world and the level brackets |
| `bot/instance/` | What a dungeon, a raid or a battleground adds. Do not change the dungeons and raids without the word of the maintainer |
| `bot/class/<class>/` | The fights of one class, with a strategy for each spec |
| `bot/behaviour/` | What every bot can do, see below |
| `bot/pathgenerator/` | Finds the way ([README](../../src/bot/pathgenerator/README.md)). `bot/`: the fast search of a bot, and its way through the air. `travelnode/`: the travel nodes, and the slow and exact search that makes the ways between them. Directly in it: what both use |
| `bot/base/` | The machine that chooses, see below. It knows nothing about the game |
| `repository/` | The database of the module. New SQL belongs here; some managers still have their own |
| `PlayerbotAIConfig` | Reads all settings, at the start and on a reload |
| `common/` | Small helpers that more than one folder needs. `PerfMonitor` measures |

You add, move or remove a folder? Change the tree in [overview.md](../../overview.md) too. The README links to it.

**The machine: `src/bot/base/`**

| | |
|---|---|
| `engine/` | `Engine` runs triggers and actions, `ReactionEngine` the urgent ones beside the normal turn |
| `strategy/`, `trigger/`, `action/`, `value/` | The base classes of the building blocks above. `Multiplier` is in `action/` |
| `context/` | The lists of all names |
| `sense/` | What a bot sees: who is near, how far, its own health and mana |

**What every bot can do: `src/bot/behaviour/`**

| | |
|---|---|
| Directly in it | What belongs to no single topic: `GenericTriggers`, `NonCombatStrategy`, and what a bot does with the packets of the server |
| `movement/` | How a bot gets somewhere, never why. `path/`: what it does on its way, `travel/`: places and transports, `follow/`. See [movement](systems/movement.md) and [travel nodes](systems/travel-nodes.md) |
| `combat/` | Choosing an enemy and fighting it: `target/`, `attack/`, `spell/`, `survival/`, `pet/`, `pvp/`. See [combat](systems/combat.md) |
| `item/` | `inventory/` with what an item is worth, `equipment/`, `loot/`, and `trade/` with the auction house (`AhBot`) |
| `activity/` | What a bot does with its day: `rpg/`, `quest/`, `profession/`. See [rpg](systems/rpg.md) |
| `social/` | Other people: `order/` (the commands of a player, and who may give them), `chat/`, `group/`, `guild/` |
| `debug/` | Tools to look into a bot |

You know the name of a file? There is only one with that name: search for it.

**Names:** folders in lower case, one word or words together (`deathknight`), as in cmangos. Files have the name of
their class (`DKActions.cpp`).

**Around it**

| | |
|---|---|
| `conf/playerbots.conf.dist` | All settings with their explanation. `conf/worldserver.conf`: the few lines of the core that bots need |
| `data/sql/` | `playerbots/`: our own database. `characters/`, `world/`: changes to those of the core. See [sql](sql-guidelines.md) |
| `wiki/` | The manual, for players, owners of a server and advanced users |
| `add-ons/multibot/` | An add-on for the game client with buttons for the commands, see [multibot](systems/multibot.md) |
| `Makefile`, `Makefile.env` | Install, start and update a server |
| `tools/` | Maps and roads from a game client, missing travel nodes from a log, the pictures in `travelnodes/`, and the check of the add-on |
| `apps/codestyle/` | The check of the code style |

## Where does my code go?

| You want | Put it in |
|---|---|
| A better rotation, one spell | `src/bot/class/<class>/`, never in the folders that all classes share |
| Something that every class needs | The folder of its topic in `src/bot/behaviour/`, such as `combat/`, as an action, a trigger or a value |
| Another thing that bots do in the world | An activity or a stop with a weight in `src/bot/behaviour/activity/rpg/` |
| A better way to get somewhere | The search itself: `src/bot/pathgenerator/`. What a bot does with it: `src/bot/behaviour/movement/`. Never in the RPG or in a class |
| An answer that several parts need | A value. When it is the same for all bots: a manager |
| Work with groups, guilds, mail or the auction house | An action that runs in the world thread, see [core](systems/core.md) |
| A new setting | `conf/playerbots.conf.dist` and `PlayerbotAIConfig`, only when an owner of a server really wants to change it |

## One example, from start to end

A bot does a quest:

1. The RPG draws the activity `DoQuest` by its weight (`NewRpgBaseAction::RandomChangeStatus`).
2. The trigger "do quest status" is active now. `NewRpgStrategy` connects it to the action "new rpg do quest".
3. The action chooses a place of the quest and says where to go (`MoveFarTo`).
4. Movement finds the way: on foot, over travel nodes, with a ship, or flying (`JourneyTo`).
5. At the place "attack anything" sees a creature of the quest. Now the combat engine and the strategies of the class
   take over.
6. After the fight the quest goes on, until the bot hands it in and gets the next one of the chain.
