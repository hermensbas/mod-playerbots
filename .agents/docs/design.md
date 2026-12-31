# Design: what we build, and how good it must be

**The goal:** a world that feels as if real players are in it. Bots are buddies for quests, dungeons, raids, and
battlegrounds. The bots of the world behave like players.

**Bots do things for real, like cmangos.** Every action, trigger, and value runs for thousands of bots, so it must also
be cheap.

This is the only place for these rules. Other documents point here.

**The question for every feature:** does cmangos do it? Then we do it too, in the same way. The exceptions are the
parts where [mod-playerbots leads](#two-references).

## Two references

**cmangos** is the first one: the core of the bots. **mod-playerbots**, the original project, is the second one: bots
that work out of the box, and how they connect to AzerothCore. The complete lists are in the
[README](../../README.md#where-our-bots-come-from).

| Part | Follow | Ours is in |
|---|---|---|
| The brain: engine, active and paused bots, the manager of the random bots | cmangos | `src/bot/base/`, `src/heartbeat/`, `src/bootstrap/` |
| Movement and basic behaviour, long journeys | cmangos | `src/bot/behaviour/movement/` |
| Fights: classes, class skills, targets, healing, pets, PvP | cmangos | `src/bot/class/`, `src/bot/behaviour/combat/` |
| Questing, from choosing a quest to its reward | cmangos | `src/bot/behaviour/activity/rpg/`, `src/bot/behaviour/activity/quest/` |
| Errands: what a bot needs before anything else | cmangos | `NewRpgStatusUpdateAction::GoOnErrand` |
| Items and money: bags, bank, loot, mail, auction house, vendors | cmangos | `src/bot/behaviour/item/` |
| Crafting, gathering, fishing | cmangos | `src/bot/behaviour/activity/profession/`, `src/bot/behaviour/activity/rpg/` |
| Groups, guilds, chat, cheats | cmangos | `src/bot/behaviour/social/` |
| How often a bot chooses each activity, when it has no errand | mod-playerbots | `RpgStatusProbWeight`, `NewRpgBaseAction::RandomChangeStatus` |
| Balance over the levels | mod-playerbots | `RandomBotLevelMgr` |
| Scripted raids and dungeons | mod-playerbots | `src/bot/instance/` |
| Talents and glyphs | mod-playerbots | `PlayerbotFactory`, `src/bot/behaviour/combat/spell/`, the premade specs in `conf/playerbots.conf.dist` |
| Class skill optimization for Wrath: which spells, in which order, for each spec | mod-playerbots | `src/bot/class/` |
| The connection to the core: hooks, sessions, packets, mmaps, database | mod-playerbots, AzerothCore | `src/hook/`, `src/repository/`, [core](systems/core.md) |

- **cmangos is optimized for Classic, mod-playerbots for Wrath.** Our bots play Wrath: take the behaviour from cmangos,
  and the spells, talents, ranks and numbers of Wrath. Does a rule only make sense in Classic? Do not port it. Is
  there little for Wrath in cmangos, such as for the Death Knight? Then mod-playerbots leads.
- **Both play a part?** cmangos says what a bot does, AzerothCore decides how we write it. Take the rule from cmangos,
  then read what our core does with it: the same function can behave differently there.
- **cmangos has raid scripts too.** Do not port them: ours stay.
- **Out of the box:** a new behaviour works right after the install. It needs no command and no setting first.

## Two kinds of behaviour

- **Core:** movement, pathing, traveling, class skills, fights and groups
- **RelyOn:** level brackets: balancing bots in zones, rpg weight system: determines what to do at what moment
- **Real:** bank, vault, mail, auction house, vendors, crafting, fishing and quests of the world bots. They do it for
  real, like cmangos.
- **Reference:** cmangos first, then mod-playerbots: see [two references](#two-references).

Until 2026-12-30 the life in the world was only a show here. That is over: do not add anything that a bot only pretends.

| | The core: must be perfect | The life in the world: real, and simple |
|---|---|---|
| What | **Movement:** paths, travel nodes, transports, flying, swimming, following. **Fights:** class skills, the use of a spec, PvP. **Playing together:** groups, dungeons, raids, battlegrounds. **Performance** | Bank, guild vault, mailbox, auction house, vendors, crafting, fishing, supplies, quests |
| Why | A player sees every step and every spell | It gives the bots a reason to be somewhere, and the world its goods |
| Complex code | Accepted. Take the time that it needs, and do not simplify it to save lines | As much as cmangos has, not more |
| Special cases | Good, when the game has them | Only those of cmangos |
| Documents | [movement](systems/movement.md), [combat](systems/combat.md) | [rpg](systems/rpg.md) |

Everything that touches a real player is real too: groups and their quests, trades, their auctions, their own bots,
their guild.

**Quests are a compass.** How a bot does them follows cmangos. They say to which zone a bot of the world goes, and what
it does there: fight, collect, talk. It does not have to finish each one. A quest that does not work: drop it and take
another one. Do not add logic to finish the last few.

## The life in the world

1. Read cmangos from the trigger to the action, and port the whole rule: its chances, limits and order too.
2. Use the packet that a client would send, or the same calls as its handler in the core. Then the core, its hooks and
   other modules do what belongs to it.
3. What bots share with players (auctions, a guild bank, guilds) belongs to the world thread: `RunInWorldThread`.
4. The weights decide what a bot does and how often ([rpg](systems/rpg.md)). Only an errand comes before them.
5. **A player must not get the gold of the bots.** Ask that for every new trade: can a player sell something for more than
   it is worth, or let a bot pay?
6. The things and the gold of the bots and characters of a player are for the player: no errands for them.

| What | Where |
|---|---|
| The errands: sell, repair, learn, mail, bank, things for a quest | `NewRpgStatusUpdateAction::GoOnErrand` |
| What is an item good for: now, later (bank), auction house, vendor | `ItemUsageValue` |
| Sell and buy at the auction house | `AuctionSellAction`, `AuctionBuyAction` |
| The offers that the server makes in the names of the bots | `AhBot`. It makes fewer when the bots sell more |
| Bank, guild bank, trainer | `BankAction::Visit`, `GuildOrderMgr::VisitBank`, `TrainerAction::LearnFrom` |
| How much a bot can spend, and on what | `BudgetValues` |
| A stop without a reason | `ChooseStopOnTheWay` |

What cmangos gives as a cheat is a cheat here too, with its own setting (`Playerbots.Cheat.*`): food, potions, ammo,
reagents, and flights.

## One switch: `BotActiveAlone`

**Only this decides whether a bot does something.** An active bot does everything, a paused one only goes on along its
way. It holds for the whole RPG too: quests, cities, stops on the way, crafting.

- Never build a second rule into an action or a trigger, such as "only when a player is near". Then nobody can say any
  more why a bot does something or not, and the setting does not do what it says.
- **The load must follow from the number of active bots.** With a second rule it depends on where the players stand:
  two measurements cannot be compared, and nobody can say how many bots a server can have.
- "Near a player" is already a part of `AllowActivity`, with its own settings (`BotActiveAloneForce`).
- An action with a relevance of 100 or more also runs for a paused bot. Ask `AllowActivity` in its trigger.
- The weights say **what** an active bot does. They never say **whether** it does something.
- Too expensive for thousands of bots? Make it cheaper or simpler. Do not hide it behind a condition.
- `HasPlayerNearby` is only for what a player must not see (a teleport, a refresh, a new level), and for talk that
  nobody hears.

How it is calculated: [timing](systems/timing.md).

## Keep it simple (KISS)

- Of two solutions that do the same, the simpler one is the right one.
- Count the steps that can fail before you start: sold out, full bags, no money, no way. Each one needs an answer.
- When a rule needs a pause, an exception, and a second pause, the idea is too complicated.
- Take out what your change makes needless, in the same change.

## One job for each part (separation of concerns)

- A trigger says when. An action does one thing. A value answers one question. A multiplier only changes relevance. A
  manager keeps shared data. `PlayerbotAIConfig` reads the settings.
- One rule stands in one function. Two places that need it call that function.
- Movement decides how a bot gets there, the RPG decides where it goes, and the class decides how it fights. Do not mix
  them.
