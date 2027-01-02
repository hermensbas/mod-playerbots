# The RPG: what a bot of the world does all day

Code: `src/bot/behaviour/activity/rpg/`. Read [design.md](../design.md) first.

**Two references:** what a bot needs (the errands) and how it does its quests follow cmangos. How often it chooses each
activity follows the weights of mod-playerbots. One errand is our own: a journey to a city only to buy a thing for a
quest. A cmangos bot buys it when it is at an auctioneer for something else.

## The draw

```
an activity ends ──> somebody leads the bot? ── yes ──> no goals of its own
       ^                        │ no
       │                        v
       │      guild meeting or work ──> errand ──> quests of `doquest` ──> the draw
       │                                                                      │
       └────────────────────────── a new activity <───────────────────────────┘
```

A bot does one activity at a time (`NewRpgStatus`, its data is in `NewRpgInfo`). When it ends, the bot draws a new one
(`NewRpgBaseAction::RandomChangeStatus`):

- `Playerbots.RpgStatusProbWeight.<Activity>` is the number of lots. 0 = never.
- `CheckRpgStatusAvailable` takes out what the bot cannot do now.
- `RpgStatusMinMinutes` and `RpgStatusMaxMinutes` say how long it lasts. The way to the place does not count.
- `RpgStatusProbWeight.GoCity.<Stop>` and `GoInnOrVillage.<Stop>` are the lots for the stops in a city and in a village.
- **Lots are not percent.** `DoGrindNear` has 39 lots and about 5%, because it needs a creature nearby at that moment.
  Count what bots really draw (`draws activity` in the log, level 5) before you change a number. The default, in
  percent: quests 48, going to grind 8, cities 8, gathering 7, inns 6, grinding nearby 5, outdoor PvP up to 4, fishing
  4, flights, exploring and NPCs 3 each, a rest 1.
- **A visit to a city goes on while the bot is paused** (`NewRpgInfo::AddPause`), and it comes at most once an hour
  (`IsTimeForCity`). The first one after a login comes at a random moment within that hour.
- `CITY_PACES` in `NewRpgGoCity.cpp` makes the bots in a town differ: each visit has its own time per stop, from some
  seconds to 20 minutes.

**This and the errands below are the only places that decide what a bot does, and how often.** New behaviour becomes an
activity or a stop with a weight, not a trigger that sends a bot away.

| Activity | What a player sees |
|---|---|
| `DoQuest` | Goes to the places of its quests, and hands them in |
| `DoGrindNear`, `GoGrind` | Fights creatures of its level: where it is, or after a journey. At its place a bot with `GoGrind` has the status `RPG_DO_GRIND_NEAR`, and its `activity` is `RPG_GO_GRIND`. Both end after a minute without a creature that fits |
| `GoCity`, `GoInnOrVillage` | Hangs around: bank, mailbox, auctioneer, inn |
| `DoWanderNpc` | Visits the NPCs near it |
| `DoGather`, `GoFish` | Gathers, fishes |
| `GoExplore`, `GoTravelFlight` | Discovers an area, flies somewhere |

Before the draw, in this order (`NewRpgStatusUpdateAction::Execute`):

1. A bot that somebody leads has no goals of its own (`NewRpgHelpers::IsLed`). A random bot in the group of a player
   does its own quests, gathers and grinds within `wandermax` of the player (`WorkNearPlayer`, `staysNearPlayer`).
2. A guild meeting, and then the work for the guild (`PutGuildFirst`). Both break off what the bot does.
3. The errands below.
4. The quests that a player named with `doquest` (`onlyQuests`). The bot also fetches them. When nothing of the list is
   possible, it tells the player and forgets the list.

## Quests

- The places come from the data: creatures, objects, vendors, areas (`GetQuestPlaces`). An object that needs a skill
  that the bot lacks is no place. A place of a game event counts only while the event runs (`IsThereNow`).
- The easiest quest goes first, together with the distance (`PreferEasyQuests`).
- What the bot has no way to, it buys at the auction house, when somebody sells it (`GetQuestItemsToBuy`).
- A quest of which nothing came is left alone for a minute, then longer. A full log drops first the quests without a
  place or a taker that we know, then the oldest. The bots of a player drop just the oldest. The log of the server says
  why a bot drops one: look for "drops quest".
- Finished quests open the next one of the chain. So a bot that finishes its quests matters more than a fast one.

**Visits.** A bot in a town visits NPCs, and players and bots near it, each of them only once. First those where it has
something to do (`ChooseUseful`): it sells, repairs, learns, takes its mail or goes to an auctioneer. After that by
chance. One random bot out of four has the strategy `start duel`. It first goes to somebody that it can challenge, as in
cmangos (`StartDuelAction::FindOpponents`), and then to the others. Every 30 seconds it also looks around between its quests,
and leaves its work for one visit, at most every 5 to 15 minutes (`NewRpgStatusUpdateAction::GoForDuel`).

## Errands

Before each draw the bot asks whether it needs something (`NewRpgStatusUpdateAction::GoOnErrand`, from cmangos). In this
order: sell at the auction house, a vendor, the trainer of its class, riding, a mount, mail, the bank, something for a
quest, the trainer of a profession.

- It needs a reason and the money: "should sell", "train cost", "has all money for" (`BudgetValues`, `MaintenanceValues`).
- The same errand only again after 10 minutes (`IsTimeFor`).
- With a quest to do only within 1,000 yards (`RANGE_WITH_QUEST`). Full bags, broken gear, class spells and riding cannot
  wait.
- At the place `DoBusinessWith` does the work, or the stop in the city (`NewRpgGoCity.cpp`).
- **Not for the bots and characters of a player.** They only sell grey things and repair. They give nothing to an NPC
  that collects something (`WantsToHandOver`), unless their player opens its window, as in cmangos. A character of
  `AlwaysOnlineAlts` also buys nothing.
- **Nothing from nothing.** With the cheat "item" a random bot also crafts without materials, to look busy. What it does
  not use itself is gone at once (`itemForShow`, `SpellToCraftValue::IsForItself`), or it would be money from nothing.
- After a change look at `rndbot stats`: quests per hour, and "With new spells at the trainer".

## Stops on the way

On its way to something else a bot stops at a vendor, a mailbox or a trainer (`NewRpgBaseAction::ChooseStopOnTheWay`),
with the chance of `Playerbots.RpgChance.WhenPassBy.<Kind>`. It draws once for each one that it passes. A new kind of
stop is one line in `getChance` and one setting.

## Rules

- **Only `BotActiveAlone` decides whether a bot does something** ([design](../design.md)). No part of the RPG asks for
  itself whether a player is near.
- An RPG action takes nearly every turn (relevance up to 4.5). Something small beside it needs `ACTION_BESIDE_RPG`.
- The RPG says where to go, never how: `MoveFarTo` and `MoveWorldObjectTo` do that ([movement](movement.md)).
- A bot that is stuck in an activity ends it, and draws again. No second plan inside the activity.

## A new activity

1. `NewRpgStatus` in `PlayerbotAIConfig.h`, its data and `ChangeTo...` in `NewRpgInfo`.
2. A case in `CheckRpgStatusAvailable` and in `RandomChangeStatus`.
3. The action, the trigger and the line in `NewRpgStrategy` ([ai-engine](../ai-engine.md), the wiring checklist).
4. The weight and the minutes in `conf/playerbots.conf.dist`, and a line in the table of the README.
