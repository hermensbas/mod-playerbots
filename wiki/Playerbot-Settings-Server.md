# The settings in detail: server

The details of the chapters 1 to 21 of `playerbots.conf`. What each setting does stands in the file itself. Here are the reasons, the examples and the numbers. Chapters that need no more words are not here.

**Looking for a setting?** Begin with ["I want ..."](Playerbot-Configuration.md#i-want-). The other parts: [levels and builds](Playerbot-Settings-Levels-and-Builds.md) · [auction house](playerbots-ah-config.md) · [engine](Playerbot-Settings-Engine.md)

**Performance:** [3](#3-active-bots-and-smartscale) · **Number and levels:** [4](#4-number-of-bots-and-their-accounts) [5](#5-levels) · **What bots do:** [7](#7-activities) [8](#8-routes-on-a-long-journey) [9](#9-jumping) [10](#10-timers) [11](#11-battlegrounds-arenas-and-pvp) [12](#12-groups-dungeon-finder-and-guilds) · **Playing with bots:** [13](#13-your-own-bots) [14](#14-cheats) · **Chat:** [15](#15-talk-emotes-and-greetings) [16](#16-ai-chat) · **Equipment and quests:** [18](#18-equipment-mounts-and-pets) [19](#19-loot-professions-and-trade) [20](#20-quests-spells-and-talents) [21](#21-world-buffs-and-raids)

## 3. Active bots and SmartScale

How it works, with a drawing and the measured times: [how many bots think](install-mod-playerbots-performance-and-config.md#4-how-many-bots-think).

- **The percentage is true.** Bots that fight, fly or wait in a queue are part of `BotActiveAlone`. With many of them the others get fewer turns, so 10 stays around 10. Bots near a player and those of `BotActiveAloneForce` come on top.
- **Each turn has another length,** between `DurationSeconds.Min` and `.Max`, so that bots do not all start at the same moment. A fight makes a turn longer. The bots of a group are active together.
- **Always active, without a setting:** a bot in a fight, in the group of a player, in a dungeon, raid or battleground, or in a queue. When that ends, the bot can pause at once.
- **`EnableMinimalMove`:** a paused bot gets active for 30 seconds for a flight, a ship or a portal. Without a way it gets active for 5 seconds now and then, to choose something to do.

| `Mean` in `.server info` | SmartScale with 80 and 160 |
|---|---|
| Below 80 ms | Nothing happens |
| 80 to 160 ms | The slower the server, the fewer bots are active. Bots far away from players pause first |
| 160 ms and more | Only the bots that a player needs: in its group, near it, or in a battleground |

## 4. Number of bots and their accounts

**How many bots of each class and race** (`ClassRaceProb`). The numbers only count against each other within a side. Without any of these lines there are about as many bots of each class.

| Line | For |
|---|---|
| `Playerbots.ClassRaceProb.<class>.<race>` | One class of one race. Goes first |
| `Playerbots.ClassRaceProb.<class>` | All races of that class |
| `Playerbots.ClassRaceProb.0.<race>` | All classes of that race |

| | |
|---|---|
| **Classes** | 1 warrior, 2 paladin, 3 hunter, 4 rogue, 5 priest, 6 death knight, 7 shaman, 8 mage, 9 warlock, 11 druid |
| **Races** | 1 human, 2 orc, 3 dwarf, 4 night elf, 5 undead, 6 tauren, 7 gnome, 8 troll, 10 blood elf, 11 draenei |

```ini
# many human paladins, few gnomes and no troll priests
Playerbots.ClassRaceProb.2.1 = 300
Playerbots.ClassRaceProb.0.7 = 30
Playerbots.ClassRaceProb.5.8 = 0
```

The bots that exist do not change. For other numbers there must be more characters than bots: set `RandomBotAccount.Count` higher than the number of accounts that you have. New characters follow the numbers.

**The accounts:**

- **Never change `RandomBotAccount.Prefix` while there are bots.** All bots are made again, and the old ones still log in, but get no level, items or teleports any more.
- **`RandomBotRandomPassword = 0`** is a risk: who knows the name of an account can log in with it, and take the gold and the items of the bots.

## 5. Levels

- **New bots** get their first level some minutes after their first login. With [level brackets](Playerbot-Settings-Levels-and-Builds.md#22-how-many-bots-for-each-level) they get a level that the table misses, and the two chances of `Init` do not count.
- **`Init.SyncLevelWithPlayers`:** the bots go at most 3 levels above the highest real player who is online, up and down. A free random bot that is more than 3 levels away gets a new level, new equipment and another place. A bot in a group or a guild with a real player stays as it is.

## 7. Activities

How the draw works, with the share of each activity in percent: [how weights work](Playerbot-Configuration.md#how-weights-work).

**Where the time goes.** A bot spends most of its time on what has a high weight and a long time. With the defaults, without the ways:

| Quests | In a city | Gathering | Towns and villages | Grinding | Fishing | The rest |
|---|---|---|---|---|---|---|
| 73% | 8% | 6% | 5% | 5% | 2% | 1% |

| Activity | Good to know |
|---|---|
| `DoQuest` | The easiest quest that is not far away goes first. Quests can follow each other. Everything else never comes twice in a row when there is a choice, and grinding nearby and far away count as the same |
| `DoGrindNear`, `GoGrind` | After a minute without a creature the bot does something else. With 1 above and 3 below, a bot of level 20 goes for the levels 17 to 21 |
| `GoCity` | Each bot has its own pace: some walk around nearly all the time, many stay a minute or a few at each place, and a few stand at one place for up to 20 minutes. The visit ends after the place where the bot is. A near city comes up more often than one far away. A bot that has nothing to craft takes the next thing |
| `GoInnOrVillage` | Brings life to places such as Goldshire. Most inns have a mailbox near them |
| `WhenPassBy` | The bot turns to the NPC and talks, and buys nothing. It draws once for each NPC or mailbox. In a village it passes many vendors, so with 15 it stops there about once |
| `GoExplore` | Up to five areas on one journey, and the bot gets the experience for them. An order (`rpg status go explore`) has no limit |
| `GoOutdoorPvp` | Only in a zone with such a place (Hellfire Peninsula, Eastern Plaguelands ...), and only where players can attack each other |
| `AutoTeleportForLevel` | A bot that gets another level from the level brackets always teleports |

**To test one activity with one bot,** whisper `rpg only doQuest`. It has no end until `rpg only off`.

## 8. Routes on a long journey

- A bot without a town or a flight on its way takes the shortest way. With `Short = 100` and the others 0 all bots do.
- **No-fly zones** work as those of the game. Use them only for something that always stands at one place. Take 15 yards more than the creature reaches. How to find the id and the yards: [how far a creature reaches](advanced-queries.md#how-far-a-creature-reaches).
- The default, 23076, is the Legion Flak Cannon of Forge Camp: Wrath in the Blade's Edge Mountains. It reaches 65 yards.

## 9. Jumping

- A bot on its way always jumps forward and goes on. Only a bot that stands still jumps in place or backward.
- A jump down costs health, as for a player.

## 10. Timers

The manager looks at a bot every 1 to 25 minutes, so everything here can take longer than the numbers say. After a login a bot waits `MinRandomBotReviveTime` to `MaxRandomBotReviveTime` for its first level and a teleport, so that they do not come for all bots at once.

## 11. Battlegrounds, arenas and PvP

- **`BattlegroundBotsFollowMaster`** is for your altbots and addclass bots. In an arena it changes nothing.
- **Bots that start battles on their own** need `RandomBotJoinBG = 1`, `RandomBotAutoJoin.BG = 1`, and for each battle a level group and a number. Example, one Arathi Basin for level 20 to 29: `ABBrackets = 0` and `BGABCount = 1`.

## 12. Groups, dungeon finder and guilds

**Random bots that go out in groups:** [what it does, and why it is off](Playerbot-Configuration.md#groups-of-random-bots).

**Guilds of random bots**

- Of 100 bots 20 want no guild at all, and the others one of at most 30 to 250 members. A bot leaves a guild that is larger than it likes.
- Players only get an invitation with `RandomBotInvitePlayer = 1`, and a bot never changes the rank of a player.
- **`RandomBotGuild.Form`:** the bot buys a charter, and asks bots around it to sign it.
- **`GuildBank`:** in a city bots take gear and materials that they need, and put in trade goods that they have too much of. A leader that is a bot buys the first tab for 100 gold. With 2 they also use the bank of a guild of players, with the rights of their rank.

**Work for the guild:** the leader can give it in the game, without a setting. See [groups and guilds](Playerbot-Commands.md#12-groups-and-guilds).

## 13. Your own bots

**How they follow you:** [`wander` or `follow`](Playerbot-Commands.md#4-move).

**Characters that live on** (`AlwaysOnlineAlts`)

- They only sell grey things, and buy, destroy and give away nothing. Only their own account can invite them or tell them what to do.
- When the player logs in with such a character, the bot makes way.
- A change counts after a start or a reload. To delete or rename such a character, take it out of the list first.

**Autogear**

| Command | What it gives |
|---|---|
| `autogear` | Up to the two limits, `QualityLimit` and `ScoreLimit` |
| `autogear green` | Not better than this quality: white, green, blue, purple, orange |
| `autogear 200` | Up to this item level |
| `autogear match` | Up to the average item level of your own equipment |
| `autogear reset` | Takes everything off first. Also `autogear reset green` and so on. The old equipment of your own character goes to its bags, or nothing happens when it does not fit. That of other bots is gone |
| `autogear bis` | The best of a raid, from the table `playerbots_bis_gear`: the raid that fits `ScoreLimit`, or a lower item level with `autogear bis 245` |

| The item levels of the raids | |
|---|---|
| Classic | Tier 1 = 66, Tier 2 = 76, Tier 2.5 = 88, Tier 3 = 92 |
| Outland | Tier 4 = 120, Tier 5 = 133, Tier 6 = 164 |
| Northrend, 10 and 25 players | Tier 7 = 200 and 213, Tier 8 = 225 and 232, Tier 9 = 232 and 245, Tier 10 = 251 and 264, heroic 290 |

## 14. Cheats

The defaults are those of cmangos: Food, Item, Taxi and Breath on, Glyph, Gold, Health and Power off. Only Raid does not exist there.

| Cheat | In detail |
|---|---|
| `Food` | The bot still has to sit down |
| `Item` | It still drinks only one potion in a fight. After a teleport or a revive it also gets the ammo, potions and reagents that it misses. Random bots that are not with a player do not buy such things. They also craft simple things without materials, to look busy: such a thing is gone at once |
| `Glyph` | A new bot has its glyphs already |
| `Breath` | No bot comes up for air by itself, and some quests are deep under water |
| `Gold` | What a bot sells then gives it no money. Not for bots with a player or in the guild of a player: else players could let their bots buy things, and sell them for gold |
| `Raid` | Bots always tank, heal and fight. This helps in a few fights in Ulduar, Icecrown Citadel, Ruby Sanctum, Blackwing Lair and Ahn'Qiraj. For example: some small enemies die at once, a taunt of a bot tank always works, and bots teleport to their place in the fight with Yogg-Saron. 0 does not stop all of them: most of them in Icecrown Citadel and Ruby Sanctum, and a few at Mimiron, stay on |

## 15. Talk, emotes and greetings

- **`RandomBotTalk`:** bots answer what a player says near them, to them, or in their guild, group or channels. They also have ideas of their own, for example what to do or what they sell. In a fight they call for help when their health or mana is low.
- **The chance of each message** in the channels is in chapter 17, from 0 to 30000.

## 16. AI chat

A program with a language model writes the words of the bots, with players and with the NPCs that they visit.

**To try it:** start KoboldCPP with a model, set `LLM.Enabled = 1`, and whisper `cdebug llm hello` to a bot as a game master. The strategy for one bot: `nc +ai chat`. With 2 and 3 each bot that hears a player asks the model: think of `BlockedReplyChannels`.

**Another program.** The server drops the double quotes of the settings file, so write `'` for each `"`. For everything that speaks the language of OpenAI, with an address that ends with `/v1/chat/completions`:

```ini
Playerbots.LLM.ApiJson = "{'model': 'NAME', 'messages': [{'role': 'system', 'content': '<pre prompt> <context>'}, {'role': 'user', 'content': '<prompt>'}], 'max_tokens': 60}"
Playerbots.LLM.ResponseStartPattern = "('content':\s*')"
```

`LLM.DefaultPromptsFile` is in the folder where the server starts.

## 18. Equipment, mounts and pets

- **`EquipAndSpecPersistence = 0`:** the old equipment is gone when the level brackets give the bot a higher level. With 1 it goes to its bags.
- **`AutoUpgradeEquip = 0`** is as in cmangos: a bot gets its equipment once, and then wears what it finds, buys and gets for quests.
- **The item levels** for `RandomGear.ScoreLimit` are [with autogear](#13-your-own-bots).

## 19. Loot, professions and trade

- **`LootRoll.WaitForPlayer`:** with `roll need`, `roll greed` or `roll pass` your bots do what you say.
- **Fishing with you:** the bots need the skill, and altbots a fishing pole.

**Prices in a trade.** Each random bot has its own:

| | Price |
|---|---|
| You buy from the bot | 80% to 250% of the price in the auction house, and always more than a vendor pays |
| You sell to the bot | 50% to 120% of what a vendor asks, but not more than 70% of the price in the auction house |

## 20. Quests, spells and talents

- **`AttunementQuests`:** the game does not need them, but other modules can.

| Entrance | Quests |
|---|---|
| Caverns of Time | 10277 to 10285 and 10296 to 10298 |
| Magisters' Terrace | 11481 to 11492 |
| Serpentshrine Cavern, Tempest Keep | 10901, 10888 |
| Hyjal, Black Temple | 10445, 10985 |

- **`AutoLearnTrainerSpells`:** the skill of the professions grows with the level, with 0 and with 1. With 0 bots also buy their mounts.
- **`RandomBotSpellIds`:** when an item teaches the spell, the bot needs the level and the skill of that item.

## 21. World buffs and raids

- **`WorldBuffMatrix`:** whisper `nc +worldbuff` to a bot. There is an entry for each build of a dungeon or raid at level 60 to 69, 70 to 79 and 80.
- **`EnableICCBuffs`:** tanks also hold the enemies better. It counts at Deathwhisper, Putricide, Sindragosa and the Lich King.
