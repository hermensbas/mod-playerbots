# Architecture: what is where, and who does what

More detail: [packets, threads and memory](systems/core.md), [timers](systems/timing.md), the [engine](ai-engine.md),
and [what we want to build](design.md).

## From the world to a spell

```
AzerothCore ── hooks (src/Script) ──> PlayerbotAI, one for each bot (src/Bot)
                                          │  one turn
                                          v
                                       Engine: which triggers are active, and which action goes first
             strategies choose the set ───┤
             values answer questions ─────┤
             multipliers change the order ┤
                                          v
                                       one Action ──> casts, walks, talks, buys: always through the core
managers (src/Mgr) keep what all bots share: routes, items, guilds, texts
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

**The bot itself: `src/Bot/`**

| | |
|---|---|
| `PlayerbotAI` | One bot: its turn, its state, casting, chat with its player |
| `PlayerbotMgr` | The bots of one player |
| `RandomPlayerbotMgr` | The bots of the world: log in, revive, refresh, teleport |
| `RandomBotLevelMgr` | The level brackets |
| `BotActivity` | Which bots may think now, far from players |
| `Engine/` | The machine that runs triggers and actions |
| `Factory/` | `AiFactory`: which strategies a bot starts with. `PlayerbotFactory`: talents, gear, supplies |
| `Cmd/`, `Debug/` | Chat commands of the bots, and tools to look inside |

**What it does: `src/Ai/`**

| | |
|---|---|
| `Base/` | For every class: `Actions/`, `Trigger/`, `Value/`, `Strategy/`, and the contexts with all names |
| `Class/<Class>/` | The fights of one class, with a strategy for each spec |
| `World/Rpg/` | What bots of the world do all day: quests, cities, gathering. See [rpg](systems/rpg.md) |
| `Dungeon/`, `Raid/` | One folder for each dungeon and raid. Do not change them without the word of the maintainer |

**What all bots share: `src/Mgr/`**

| | |
|---|---|
| `Move/`, `Travel/` | Paths, flying, travel nodes, places of quests and cities. See [movement](systems/movement.md) and [travel nodes](systems/travel-nodes.md) |
| `Item/` | What an item is worth for a bot, and where it comes from |
| `GatherNode/` | Where herbs and ore are |
| `Guild/` | Guilds of bots, and the orders of a leader |
| `AuctionHouse/` | `AhBot` fills the auction house in the names of the bots |
| `Talent/`, `Text/`, `Security/`, `AiChat/` | Talent builds, translated texts, who may command a bot, chat with a language model |

**Around it**

| | |
|---|---|
| `src/Script/` | The hooks of AzerothCore. `WorldThr/` brings work to the world thread |
| `src/Command/` | The `.playerbots` commands, one file for each part. The texts of the menu are in `PlayerbotCommandHelp.h` |
| `src/PlayerbotAIConfig` | Reads all settings, once |
| `src/Db/`, `src/Util/` | The database of the module, and small helpers without a memory |
| `conf/playerbots.conf.dist` | All settings with their explanation. `conf/worldserver.conf`: the few lines of the core that bots need |
| `data/sql/` | `playerbots/`: our own database. `characters/`, `world/`: changes to those of the core. See [sql](sql-guidelines.md) |
| `wiki/` | The manual, for players, owners of a server and advanced users |
| `Makefile`, `Makefile.env` | Install, start and update a server |
| `tools/` | Maps from a game client, missing travel nodes from a log, the pictures in `travelnodes/` |
| `apps/codestyle/`, `.github/workflows/` | The checks: code style, and the builds on Linux, macOS and Windows |

## Where does my code go?

| You want | Put it in |
|---|---|
| A better rotation, one spell | `src/Ai/Class/<Class>/`. Never in `Base/` |
| Something that every class needs | `src/Ai/Base/`, as an action, a trigger or a value |
| Another thing that bots do in the world | An activity or a stop with a weight in `src/Ai/World/Rpg/` |
| A better way to get somewhere | `src/Mgr/Move/`, `src/Mgr/Travel/` or `MovementActions*`. Never in the RPG or in a class |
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
