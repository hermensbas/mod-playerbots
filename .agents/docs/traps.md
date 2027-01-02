# Known traps

Things that look right and are wrong. Each one cost somebody hours. Read this before you write code or search a
mistake. Found a new one? One line, with what is true.

## The bot

| You think | True is |
|---|---|
| A bot is where the ground is | By rounding it often stands a few hundredths below it. Never compare `z < ground` without a margin |
| The master is near | It can be on another map, in another thread, or the bot itself: a SelfBot is its own master. Ask `IsSafe` and compare with `bot` |
| The core knows the state of a bot as that of a player | A client tells the core when it swims, falls or lands. A bot has no client: `BotMovementFlags` does it. See [a client, and a bot](systems/core.md#a-client-and-a-bot) |
| Every bot does this now | With the default settings half of them are paused ([timing](systems/timing.md#active-or-paused)) |
| `IsFreeAlt` finds the character of a player | Not while its player is online. Before a bot uses money, a bank or things, ask `IsRandomBot(bot)`, and `!HasGameClientMaster()` when a player could get them. An altbot once could empty the bank of its player |
| `GetPlayer(event)` is the one who asks | It is the one that the player has selected: another player, or the bot itself. Who asks is `event.getOwner()` |
| The members of a group are all there | `GetFirstMember` only knows those who are online. A random bot waits in the group of a player who logged out: ask `PlayerbotAI::HasPlayer(group)` |
| No `GetPet()`, so the hunter has no pet | It can be dismissed, or dead (`PetStable::GetUnslottedHunterPet`). A new pet deletes that one, with its name and its talents |
| Things only leave the bags by selling | An NPC that collects something takes it too, without a quest in the log (`IsHandOverQuest`). An altbot gave away the cloth of its player. Ask `WantsToHandOver` |
| `PlayerbotFactory` only works on bots of the server | `maintenance` and `autogear` use it for the character of a player too. `Randomize(false)` destroys everything. `InitAmmo()` leaves the old arrows and bullets of a player alone. Before it destroys or resets something, ask `IsInRandomAccountList` with the account |
| `SetSkill` with 0 only changes a number | The core also takes all spells of that skill. With riding goes Cold Weather Flying |
| The bot does an order when it can | An order comes once. An action that returns false because the bot walks has lost it: stop first, then act |
| `SetDuration` in an action only makes the bot wait | An order runs in the reaction engine. A long duration there holds back all other orders, and the bot does not fight back. For a long wait ask `IsReaction()` and use `SetNextCheckDelay` (`UseItemAction::WaitForMeal`) |
| A bot has `grind`, so it attacks | An altbot and a bot in the group of a player do not have it. For a quest or its own work `FightsForItsWorkTrigger` does it |
| A new field in `NewRpgInfo` ends with the activity | Only when `NewRpgInfo::Reset` clears it |
| A paused bot does not come here | It does when the relevance is 100 or more. `ACTION_PASSTHROUGH` is 100. Ask `AllowActivity` in the trigger |
| A clock goes on while the bot is paused | `NewRpgInfo::AddPause` moves it by the length of the pause. Right for a journey. Wrong for a visit: 15 minutes in a city became two hours, and the cities filled up. So a new clock: should it run on? |
| `CastSpell` returned true, so the spell was cast | The core refuses some only after the start, for example a buff on somebody more than 10 levels below it. The bot tried it again without an end, and did nothing else. Ask before (`ai::buff::IsTooLowFor`) |
| Something that is not saved begins at zero, and that is fine | After a start of the server it is zero for all 3,000 bots at once: half of all trips to a city began in the first 5 minutes. Give each bot another first time |
| A bot takes each quest that it can take | Also some that it cannot do, such as "Triage" (6624). It drops them after some minutes, and takes the next one |
| A bot does this step also when it is paused | Only with a relevance of 100 or more. One step of a row at 99, and a paused bot never gets past it: "revive from corpse" had 99, so 9 of 10 bots only came back at the spirit healer |

## The engine

| You think | True is |
|---|---|
| `2` and `2000` as an interval are different | Both are 2 seconds: below 100 it counts seconds. `1` = each time, not one second |
| The action returned true, so it worked | True only ends the turn. True without doing something blocks the bot |
| My small action gets its turn | An RPG action takes nearly every turn. Use `ACTION_BESIDE_RPG` |
| My rule is right, so all is well | Two right rules can undo each other for ever: "free aura" gave a paladin another aura, and the rule for its favourite one took it back. Watch the bot for a minute, and let one rule ask the other |
| Two orders at the same moment are two orders | A trigger keeps one text, and the queue one action of each name. The second order with the same name must wait ([ai-engine](ai-engine.md#an-order-of-a-player)) |
| `GetDuration() < 700` means that the aura ends soon | An aura without an end has -1 |
| A field of the core is one part of a sum | `PLAYER_EXPERTISE` already has the rating in it, and we added it again. Read who fills the field |
| The settings are read once | `rndbot reload` reads them again while the server runs. Empty a list before you fill it, and load large tables only once |
| It compiles, so it runs | A name that is in no context never runs, and nothing says so ([ai-engine](ai-engine.md#wiring-checklist)) |
| `++` inside a log line counts | Only while the log shows that line: `LOG_INFO` and the others do not look at their values otherwise. Count on a line of its own |
| A bot may not follow in this fight, so take the strategy `follow` away | Nobody gives it back after a wipe. Block the action with a multiplier for as long as the fight goes on, as `UlduarHoldMultiplier` does |

## The world

| You think | True is |
|---|---|
| The NPC of the data is there | A quest, an event or a phase can hide it. Ask `TravelMgr::IsThere`, and look with `.gm off` |
| An area trigger is where its point is | The point is the middle of a ball or a box. At the raid entrance of Ulduar it hangs 75 yards in the air. The bot must stand inside (`IsPointInAreaTriggerZone`) |
| There is ground under water | The walking map only has the surface |
| From a point on the walking map a bot can go on | It can be a loose piece: a room without a door, the top of a rock (`HasWayOut` in `TravelNode.cpp`) |
| Map 530 is Outland | The start zones of the blood elves and draenei are on it too. A bot of level 5 there is normal |
| Both sides have the same quest | Often there are two with one name. `AllowableRaces`: 1101 = Alliance, 690 = Horde, 0 = both |
| A path was found, so it arrives | It can be a part of the way (`PATHFIND_INCOMPLETE`). Compare its end with the goal |
| The table is as I remember it, or as in `data/sql/base` | Updates change it: `creature.id1`, `id2` and `id3` became one `creature.id`. Ask the database: `DESCRIBE` |
| A recipe has the effect `SPELL_EFFECT_CREATE_ITEM` | 73 gem cuts and 10 cards have `SPELL_EFFECT_CREATE_ITEM_2`. Ask `ItemSourceMgr::MakesItem` |
| A trainer spell is only a spell | One of them can take a free place for a profession of a player. A player chooses that (`PlayerbotFactory::HasGivenProfessions`) |

## The walking map and Detour

| You think | True is |
|---|---|
| A search finds the way, or says that there is none | It gives up after `MaxNodes` polys, and returns a part of the way to the place nearest to the goal. That is often a dead end. Look for `DT_PARTIAL_RESULT` and `DT_OUT_OF_NODES` |
| `MaxNodes` can be as high as you want | 65,535 is the most that Detour takes. In Kalimdor 1 of 5 ways between travel nodes needs more: `GroundNet` has no limit |
| A higher `MaxNodes` only costs memory | The time goes up faster than the number of polys ([numbers](systems/movement.md#what-a-search-costs)) |
| The prices of the ground only choose the way | They also decide the speed. Detour counts the rest of the way with a price of 1 for a yard. When normal ground costs 2, it looks in all directions. All prices times 0.5 pull it to the goal: 43% fewer polys, and ways that are 1% dearer |
| A high price keeps a bot off a mountain | It climbs when the way around is dearer still. Forbid what nobody can walk |
| The line to the goal is free, so the way is good | `raycast` only knows walls. It goes through water, and past enemies: look at the area of each poly on the line |
| Twice as many points make a nicer way | A point on a straight line brings nothing. It costs memory, and a question for the height of the ground |
| The points of a way may be as far apart as I want | Above 11.2 yards (`TravelPath::MAX_HOP_SQ`) it counts as a gap: a bot ends its step there, and the loader cuts the ends off. Nothing looks wrong, the bots only search more often |
| Of two links the shorter one is better | A straight way on a road lost against one through the grass. Compare the price, not the yards (`LinkNet`) |
| A texture with "road" in its name is a road | In Northrend `bonewastesroad` is normal ground. Look at it on a picture |
| Who shares the map may share the search | `BotPathGenerator` has one search object for each map. Two threads in it break it: give each thread its own one, as `TravelNodeWays::SearchAll` does |

## Searching and measuring

| You think | True is |
|---|---|
| The log line says why | It says what the code thought. Look up all conditions in front of it |
| It fails there, so the mistake is there | A fallback may have tried something else first, and hides the first mistake. Look for the first one |
| No hits, so it does not exist | Search without case, and by another name: `[New RPG]`, `[New rpg]` and `[NEW RPG]` are all in the log |
| Nothing in the code uses this action, so it can go | Look for the name in every way: inside `TwoTriggers`, in a variable (`std::string method = "reset"`), with something behind it (`"reach party member to buff::"`), and in cmangos. A list of 270 unused names had 19 that were in use. A player also reaches each action with `do <action>`, and each trigger and action in an own list (`cs`) |
| The number is lower, so my change helped | Only between two equal runs ([what costs time](debugging.md#what-costs-time)) |
| My ways became longer, so they are worse | The new search may arrive on harder journeys too. Compare only the journeys that arrive with both: 5% longer became 0.2% |
| The time of this run is the time of my code | Something else ran too. Start the old and the new one at the same moment, with the same number of threads |
| All numbers are good, so the way is good | A table only shows its columns. A picture showed a bot that swam to stay away from a wall: there was no column for water |
| The old result is still in that file | My own test wrote over it, because its name was the same as one of the input. Give each run a name of its own |
| The test passes, so my rule works | Test without the rule too, for example with `co -avoid aoe`. Only the difference proves it |
| The table `character_aura` has the auras of a bot | It misses many, such as stances and the auras of a paladin. Select the bot and use `.list auras` |
| My check found few mistakes, so it is nearly right | It only finds the kind that it looks for. A check of the height found 9 wrong travel nodes, a check of every kind 186 |
| `Mean` is half, so each update takes half | It is the mean of all rounds, and only each third one updates the creatures. Look at the 95% too: `Mean` went from 30 to 7 ms, the 95% from 66 to 22 |
| The processor has little to do, so the server is fast | It runs as often as it can: about 3 cores with each setting. Only `Mean` and the percentiles say something |
| Ten minutes are enough | For the speed, yes. Not for something that fills up or grows slowly: cities, memory, the time at 100% active bots. Look at the first and the last minute |
| The number of the test is the number that I wanted | The first run had 2,000 bots and not 3,000, from an old settings file. Check number, settings and program in the first minute, not at the end |
| One strange number is a mistake | Look who made it. One stuck bot made 34 of 70 failed journeys |
| The setting in the file counts | A variable of the system wins (`AC_PLAYERBOTS_...`), and the file with `.dist` does nothing |
