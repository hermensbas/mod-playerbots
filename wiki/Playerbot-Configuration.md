# Settings of the bots

All settings are in one file, with an explanation above each one:

| System | File |
|---|---|
| Linux | `env/dist/etc/modules/playerbots.conf` |
| Windows | `configs\modules\playerbots.conf` |

Change the file **without** `.dist`. The one with `.dist` holds the defaults, and an update overwrites it.

After a change: type `.playerbots rndbot reload` in the game. Some settings need a restart. When you are not sure, restart.

## The five parts

| Part | Chapters | What is in it |
|---|---|---|
| **SERVER** | 1 to 21 | Number of bots, speed, what they do, chat, your own bots, equipment |
| **LEVEL BRACKETS** | 22, 23 | Balance: how many bots of each level, and the levels of each zone |
| **AUCTION HOUSE** | 24 to 27 | [What bots sell and buy](playerbots-ah-config.md) |
| **BOT SPECS AND TALENTS** | 28, 29 | Which builds bots have, and how often |
| **ENGINE** | 30 to 37 | How a bot thinks, moves and fights. **Only for developers.** One wrong number, and bots stand still |

A text goes between `""`, a number does not: `Playerbots.RandomBotAccount.Prefix = "rndbot"`, `Playerbots.MinRandomBots = 500`.

Two marks in the text:

- `[TOGETHER]`: these settings belong together. Look at the others too.
- `[DANGER]`: it can delete bots, stop the server or make it slow.

## Three kinds of bots

| Kind | What it is |
|---|---|
| **Random bots** | The server makes them. They fill the world, and you can invite them |
| **Addclass bots** | Made for the command `addclass`: a bot of a class, ready to play with you |
| **Altbots** | The characters of a real account, logged in as a bot |

## I want ...

All names below begin with `Playerbots.`

| I want | Settings | Chapter |
|---|---|---|
| More or fewer bots | `MinRandomBots`, `MaxRandomBots` | 4 |
| No random bots, only my own | `RandomBotAutologin = 0` | 1 |
| Bots only while I play | `DisabledWithoutRealPlayer = 1` | 1 |
| More of one class or race | `ClassRaceProb.<class>.<race>`, see the lines above it. Needs new characters | 4 |
| My other characters live on while I am away | `AlwaysOnlineAlts = 1`, and their names or accounts below it. **The bot really plays them** | 13 |
| Random bots wear tabards of cities | `RandomGear.TabardChance = 0.1` = one of ten | 18 |
| Bots of my level | `LevelBrackets.Dynamic.UseDynamicDistribution = 1` and `...RealPlayerWeight = 10` | 22 |
| The level of the bots follows mine | `Init.SyncLevelWithPlayers = 1` and `LevelBrackets.Enabled = 0` | 5 and 22 |
| Only the old world, up to level 60 | `RandomBotMaxLevel = 60` | 5 |
| Bots level slower or faster | `RandomBotXPRate` | 5 |
| Bots that talk with a language model | `LLM.Enabled = 1`, and a program such as KoboldCPP | 16 |
| Silent bots | `RandomBotTalk`, `RandomBotEmote`, `EnableBroadcasts`, `EnableGreet`, `GuildRepliesRate = 0` | 15 |
| Battlegrounds without waiting | `RandomBotAutoJoin.BG = 1`, and choose the levels | 11 |
| Your own bots go for the flags and bases, and do not stay with you | `BattlegroundBotsFollowMaster = 0` | 11 |
| No PvP builds | The builds with `pvp` in `RandomClassSpecProb` = 0 | 28 |
| Bots in better equipment | `RandomGear.QualityLimit = 4` | 18 |
| Random bots get better equipment with each new level, for free. Without it they wear what they find, buy and get for quests | `AutoUpgradeEquip = 1` | 18 |
| My bots get better equipment | `AutoGear.QualityLimit`, then whisper `autogear` | 13 |
| My altbots grow to my level | `SyncAltLevelToMaster = 1` | 13 |
| Healers and ranged bots do not step away from Fire Nova and such spells | `AvoidRingSpells = 0` | 35 |
| Everybody can invite every bot | `GroupInvitationPermission = 2` | 13 |
| My bots come to me when they join | `SummonWhenGroup = 1` | 13 |
| Bots stay next to me | `UseWanderAsDefaultFollowStrategy = 0`, or whisper `follow` | 13 |
| Another formation for all bots | `DefaultFormation = "near"` | 34 |
| More gathering, fishing, exploring, cities or flights | `RpgStatusProbWeight.DoGather`, `.GoFish`, `.GoExplore`, `.GoCity`, `.GoTravelFlight` | 7 |
| Bots use the bank of my guild too | `GuildBank = 2` | 12 |
| Random bots that go out in groups | `RandomBotGroupNearby = 1`, but read [this](#groups-of-random-bots) first | 12 |
| Bots take the shortest way | `RouteProbWeight.Short = 100`, and `.Middle`, `.Long`, `.Flight` = 0 | 7, 8 |
| Bots keep away from something that shoots them down | `NoFlyZone.Creatures = "23076:80,<id>:<yards>"` | 8 |
| Bots do not jump | `Jump.NoCombatChance = 0`, `Jump.MeleeInCombatChance = 0` | 9 |
| See what is free for bots: food, potions, arrows, flights, air under water. With `Cheat.Gold = 1` also vendors, repairs and trainers | `Cheat.Food`, `.Item`, `.Taxi`, `.Breath`, `.Gold`, `.Raid` | 14 |
| Random bots learn their spells, riding and mounts for free, without a trainer | `AutoLearnTrainerSpells = 1` | 20 |
| More life far away from me | `BotActiveAlone`, see [how many bots think](install-mod-playerbots-performance-and-config.md#4-how-many-bots-think) | 3 |
| A faster server | [This page](install-mod-playerbots-performance-and-config.md) | 3 |

## How weights work

What a random bot does (chapter 7), and which way it takes on a long journey (chapter 8), is a draw. When it is done, it draws again. Only [active](install-mod-playerbots-performance-and-config.md#4-how-many-bots-think) bots do these things. A weight is the number of lots:

```mermaid
flowchart LR
    done(["Done with something"]) --> errand{"An errand?"}
    errand -- yes --> does["does it"] --> done
    errand -- no --> draw["draws by the weights"] --> while["does that for a while"] --> done
```

| `RpgStatusProbWeight` | Lots | About | So |
|---|---|---|---|
| `DoQuest` | 100 | 48% | Most of the time a bot works on a quest |
| `GoGrind` | 21 | 8% | It travels to another place with creatures of its level, and kills them there |
| `GoCity` | 19 | 8% | It hangs around in a city for 10 to 15 minutes, at most once an hour: errands, a look here and there, a pause. Some bots run from place to place, others stand at the bank for up to 20 minutes |
| `DoGather` | 18 | 7% | A bot with a gathering skill goes for herbs, ore or skins |
| `GoInnOrVillage` | 24 | 6% | It goes to an inn or a flight master, and visits the NPCs there. This brings life to towns such as Goldshire |
| `DoGrindNear` | 39 | 5% | It kills the creatures of its level where it is, for 4 to 8 minutes |
| `GoOutdoorPvp` | 48 | 4% | It fights for a place in the world, for 30 to 60 minutes. Only when it is in a zone that has one, so over the whole world it is less |
| `GoFish` | 9 | 4% | Sometimes it fishes |
| `GoTravelFlight` | 8 | 3% | Now and then a flight |
| `GoExplore` | 8 | 3% | New areas: from level 7, up to `ExploreMaxDistance` yards away |
| `DoWanderNpc` | 9 | 3% | It walks from NPC to NPC in a town |
| `DoRest` | 2 | 1% | It sits down for half a minute |

- **Lots and percent are not the same.** Not everything is possible at each moment: without a creature nearby there is no `DoGrindNear`, without a profession no `DoGather`. So those need more lots for the same share.
- **Errands come first.** Before each draw a bot looks whether it needs something: full bags, broken gear, new spells, mail, the bank, or an item for a quest. Then it does that. The weights decide when there is no errand.
- **How long:** `RpgStatusMinMinutes` and `RpgStatusMaxMinutes`. `DoQuest` has 25 and 40: the bot draws a time between them, and until then goes on with the next quest. It stops earlier when there is nothing left to do. The way to a place does not count.
- **In a city:** `GoCity.RandomNpc`, `.Mail`, `.Bank`, `.Ah`, `.Idle` and `.Craft` are the lots for what it does there. 0 = never. `GoCity.Stormwind` and so on: how much it likes each city. The same for an inn or a village: `GoInnOrVillage.RandomNpc`, `.Mail`, `.Idle`, `.Craft`.
- **On its way:** `RpgChance.WhenPassBy.Vendor`, `.Mailbox` and `.Trainer` are the chance in percent that a bot stops there for a moment when it passes by. 0 = never.
- **No break twice in a row:** after fishing a bot does something else first, when it can. `DoGrindNear` and `GoGrind` count as the same. Only quests follow each other.
- **More fishing?** Set `GoFish = 25`. You do not have to lower the others: the sum does not have to be 100.
- **Which way:** `RouteProbWeight` has four ways: `Short`, `Middle` (through a town), `Long` (through a town farther away) and `Flight`. So not all bots walk the same trail.

## Groups of random bots

With `Playerbots.RandomBotGroupNearby = 1` random bots invite other bots around them and in their guild. The group quests and fights together, and groups of more than 3 bots also go to rares and world bosses. A group ends when nothing happens for 15 minutes, and a bot leaves after 5 deaths. Of 100 bots 20 always stay alone.

It is **off by default**, because a bot in such a group is not free for players:

- It cannot take a normal invitation. Whisper `join` to it: then it leaves its group and comes into yours.
- It does not use the dungeon finder, so you can wait longer for a dungeon.

If you switch it on, take more bots (`MinRandomBots` and `MaxRandomBots`, chapter 4).

`Playerbots.RandomBotRaidNearby = 1` lets 5 of 100 bots form a raid of 10 or 25 instead of a small group. It only counts when `RandomBotGroupNearby` is on.

## Start over with new bots

1. Set `Playerbots.DeleteRandomBotAccounts = 1` and start the server. It deletes all random bots and stops.
2. Set it back to `0`, and start again. The server makes new bots.

> Accounts with the name `rndbot` and a number, such as `rndbot12`, belong to the bots, and are deleted too. Never use such a name for a player.

## Old settings

- `AiPlayerbot.` at the beginning of a name is now `Playerbots.`
- Many names have a dot now: `AutoGearQualityLimit` is `AutoGear.QualityLimit`.
- The old names do nothing any more. The best way is to begin with a new copy of `playerbots.conf.dist`, and put your own numbers in it.

## Settings without a file

Each setting can also come from the system, for example for Docker. Take the name in capitals, with `_` between the words, and `AC_` in front:

```
Playerbots.MinRandomBots = 500    becomes    AC_PLAYERBOTS_MIN_RANDOM_BOTS=500
```

It wins from the file.
