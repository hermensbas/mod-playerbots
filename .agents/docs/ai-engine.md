# AI engine

The Strategy-Trigger-Action engine under `src/core/bot/brain/engine/`, used by everything that a bot does.
Read this before touching a strategy, action, trigger, value, multiplier, or `AiFactory.cpp`.

## How a bot ticks

- `Player::Update` calls the `OnPlayerAfterUpdate` hook, which drives `PlayerbotAI::UpdateAI` on
  the map thread. Bots on different maps run in parallel.
- Each bot owns three engines: `BOT_STATE_COMBAT`, `BOT_STATE_NON_COMBAT`, `BOT_STATE_DEAD`.
  State transitions happen only in `PlayerbotAI::DoNextAction()`.
- Several strategies are active at once. Each contributes triggers, actions, and multipliers into
  one relevance-ordered action queue; the highest-relevance possible and useful action runs.
- Values (`CalculatedValue`) cache with a `checkInterval`; triggers read cached values. Match the
  interval to how often the answer can change, not to how often it is read.

## Relevance bands

Declared in `src/core/bot/brain/engine/Strategy.h`:

| Band | Value | Use |
|---|---|---|
| `ACTION_BG` | 1 | battleground movement and objectives |
| `ACTION_DEFAULT` | 5 | default actions; must stay in this band |
| `ACTION_NORMAL` | 10 | rotation |
| `ACTION_HIGH` | 20 | rotation priorities |
| `ACTION_MOVE` | 30 | movement |
| `ACTION_INTERRUPT` | 40 | interrupts |
| `ACTION_DISPEL` | 50 | dispels |
| `ACTION_RAID` | 60 | boss mechanics |
| `ACTION_EMERGENCY` | 90 | survival |
| `ACTION_LIGHT_HEAL` / `MEDIUM` / `CRITICAL` | 10 / 20 / 30 | heals |
| pull sequence | 105–107 | reserved (`pull action`, `pull start`, `pull end`) |

Pick a named band plus a small offset (emergency offsets run up to 99). Never a bare float chosen
by racing existing actions, and nothing at or above the pull sequence.

## Multipliers and strategy groups

- Multipliers scale action relevance. Each strategy registers its multipliers in
  `InitMultipliers()`. When the engine takes an action out of the queue, it multiplies its relevance
  by every registered multiplier's `GetValue(action)`; the base class returns 1.0f. A result of 0
  drops the action for that tick. With a lower relevance than the next one it goes back into the
  queue, and the better one comes first. Encounter multipliers match action types with `dynamic_cast` and
  return 0 for the actions a mechanic rules out.
- Sibling strategy groups (`NamedObjectContext<Strategy>(shared, true)`, e.g. follow / stay /
  guard / flee) are mutually exclusive. A strategy outside the group must not queue the group's
  actions.
- Shared code must not branch on strategy names. `botAI->HasStrategy("x")` belongs in the
  strategy's own files or in command handlers, not in base actions, shared values, or engine
  helpers.
- One action, one job. An `Execute()` that cascades through unrelated fallbacks re-implements the
  relevance queue; split it into separate actions.
- Boss AI objects are tied to the boss phase. A trigger, action or multiplier written for one
  phase checks that the phase is active, either through a shared helper or by bounding it on both sides in `IsActive()`. Objects that
  are not tied to a phase may overlap across phases: queueing conflicting
  actions.
- `getDefaultActions()` is pushed every tick at its own relevance, below anything a trigger
  queued. A combat strategy's list includes a lowest-relevance action that is almost always
  castable (`melee` for melee specs, `shoot` for casters). Without one, a tick in which no
  trigger fires and every rotation spell is on cooldown executes nothing, and a bot that has
  not yet started auto-attack or wanding contributes nothing until a trigger fires.

## Wiring checklist

Unregistered names compile but never run. Before finishing any strategy, action, or trigger
change, confirm:

- New action names are registered in `src/core/bot/brain/registry/ActionContext.h` (`creators["name"]`) or the
  class's `src/core/class/<class>/<Class>AiObjectContext.cpp`.
- New trigger names are registered in `TriggerContext.h` in the same folder or the class context; new
  strategy names in `StrategyContext.h` or the class context. `getName()` is unique.
- `AI_VALUE(type, "name")` has exactly the type of the value class, `uint8` is not `uint32`. With
  another type or an unknown name `GetValue` gives `nullptr`, and the server crashes. It compiles.
- Chat-driven features are registered in `src/core/bot/brain/registry/ChatActionContext.h` and
  `ChatTriggerContext.h` and handled in `ChatCommandHandlerStrategy.cpp`.
- Every `NextAction("...")`, `TriggerNode("...")`, and `engine->addStrategy("...")` matches a
  registered creator exactly. Default strategy sets live in `src/core/bot/brain/AiFactory.cpp`;
  instance strategies are added and removed in balance by `ApplyInstanceStrategies()`.
- A strategy that overrides `InitTriggers()` chains the parent's, or intentionally replaces it and
  says so.
- Removed features leave no orphaned `creators[]` entries behind, and a new primitive is not added
  next to an existing one (registered but unused) that already covers the same ground.
- A change that needs core edits belongs in a companion PR to
  `hermensbas/azerothcore-wotlk` and the module PR says so.

Check without a build: grep the creator tables for each new name, and grep `NextAction("`,
`TriggerNode("`, and `addStrategy("` for each consumer.

## An order of a player

1. `PlayerbotAI::HandleCommand` cuts a line with several commands, runs the filters such as `@tank`, checks who asks,
   and puts the text in a list.
2. `HandleCommands` takes it out in the update of the bot. Mostly the reaction engine is first, on a flight the main
   engine.
3. The longest name that is a trigger wins: "pull back", and not "pull" (`ExternalEventHelper::FindOrder`).

- **One order of each name at a time.** `co +aoe` and `co -boost` in one macro: the second one waits in the list until
  the first one is out of the trigger and out of the queue, for 6 seconds at most. Orders with another name go on, so
  "flee" never waits.
- **A change of strategies builds the engine again** (`Engine::Init`) and empties its queue. That also ends what the bot
  still did for the last order, so do not keep the queue.

## What a player told a bot

`PlayerbotRepository` stores the **complete** list of strategies, not only the changes, and the values such as `range`.

- `ResetStrategies()` gives the default ones. `ResetStrategies(true)` puts the stored list on top. Take the second one
  when the bot is still the same: another leader, a duel, the end of a battleground.
- **In a battleground a bot has other strategies.** `Save` leaves the stored list alone there, or the bot stands still
  in the world after it.
- **A new build** needs its own strategies: `ChangeTalentsAction::ResetForNewBuild` deletes the stored list first.
- A random bot uses its stored list only while it has a player.
