# Commands

There are two kinds:

| Kind | How | Example |
|---|---|---|
| **Chat commands** | Whisper them to a bot, or write them in the group (`/p`) or raid (`/r`) for all bots | `/p follow` |
| **Dot commands** | Type them in the chat, with a dot. In the console of the server without the dot | `.playerbots bot add Bob` |

**`.pb` is short for `.playerbots`:** `.pb bot addclass priest`. In the console: `pb rndbot stats`.

**Rather buttons?** Take the addon [MultiBot](Playerbot-Addons.md).

Whisper `help` to a bot, and it tells you all chat commands that it knows. For the dot commands, type `.playerbots`, or a part such as `.playerbots bot`: it shows each word with an explanation.

**On this page**

1. [Quick start](#1-quick-start)
2. [Get bots](#2-get-bots)
3. [Talk to some of your bots only](#3-talk-to-some-of-your-bots-only)
4. [Move](#4-move)
5. [Fight](#5-fight)
6. [Spells and buffs](#6-spells-and-buffs)
7. [Talents, glyphs and equipment](#7-talents-glyphs-and-equipment)
8. [Items, loot and trade](#8-items-loot-and-trade)
9. [Quests](#9-quests)
10. [Send bots on their own way](#10-send-bots-on-their-own-way)
11. [Pets](#11-pets)
12. [Groups and guilds](#12-groups-and-guilds)
13. [Ask a bot something](#13-ask-a-bot-something)
14. [Strategies: how a bot behaves](#14-strategies-how-a-bot-behaves)
15. [What bots do by themselves](#15-what-bots-do-by-themselves)
16. [For game masters](#16-for-game-masters)
17. [Debug: what does this bot do, and why?](#17-debug-what-does-this-bot-do-and-why)
18. [Macros to copy](#18-macros-to-copy)

`[item]`, `[quest]` = a link: hold Shift and click on it. `<name>` = write a name there.

---

## 1. Quick start

Five bots for a dungeon, in one minute:

```
.playerbots bot addclass warrior
.playerbots bot addclass priest
.playerbots bot addclass mage
.playerbots bot addclass rogue
/p summon
/p maintenance
/p autogear
```

Then:

| Say | It does |
|---|---|
| `/p follow` | They come with you |
| `/p attack` | They attack your target |
| `/p stay` | They wait here |
| `/p flee` | They run to you and ignore everything |
| `/p summon` | They are next to you at once |
| `/p leave` | They leave the group |

## 2. Get bots

**A new bot of a class**

| Command | What it does |
|---|---|
| `.playerbots bot addclass <class>` | A bot of your level. Classes: `warrior paladin hunter rogue priest dk shaman mage warlock druid` |
| `.playerbots bot addclass <class> male` or `female` | The same, and you choose the gender |
| `.playerbots bot lookup` | Shows the classes, with pictures |

**Your own characters** (altbots)

| Command | What it does |
|---|---|
| `.playerbots bot add <name1,name2>` | Your characters log in as bots |
| `.playerbots bot add *` | All altbots of your group |
| `.playerbots bot addaccount <account>` | All characters of an account |
| `.playerbots bot remove <name>` | Logs the bot out. `*` = all of your group |
| `.playerbots bot list` | Your bots, and the characters that can be one |
| `.playerbots bot self` | The bot plays your own character. The same command stops it. Only with an admin account |
| `.playerbots bot always <name>` | This character of yours lives on in the world as a bot while you are away. The same command ends it. The server must allow it: `AlwaysOnlineAlts = 1` |

**A bot from the world**: invite it as you invite a player, or whisper `join`.

**Characters of another account.** The other account chooses a key, and you use it once. After that each of the two accounts can use the characters of the other:

| Command | What it does |
|---|---|
| `.playerbots account setKey <key>` | On the other account: choose a key, one word of at least 8 characters |
| `.playerbots account link <account> <key>` | On your account: link it. After 5 wrong keys you must wait 10 minutes |
| `.playerbots account linkedAccounts` | Shows your links |
| `.playerbots account unlink <account>` | Ends the link, for both |

> Choose a long key that nobody can guess, as for a password. Who knows it can log in your characters as bots, and take their gold and items.

## 3. Talk to some of your bots only

Put one of these in front of a command in the group or raid:

| Filter | Who listens |
|---|---|
| `@tank` `@heal` `@dps` | By role |
| `@melee` `@ranged` `@meleedps` `@rangeddps` | By distance |
| `@warrior` `@priest` ... | By class |
| `@group1` `@group2-4` `@group1,3` | By raid group |
| `@60` `@60-70` | By level |
| `@tier7` `@tier7-8` | By equipment: the average item level is that of this raid equipment |
| `@skull` `@star` ... | Whoever attacks the target with this icon |
| `@aura <spell id>` `@noaura <spell id>` | Whoever has this effect, or not |
| `@aggroby <name>` | Whoever is attacked by this creature |
| `@notank` `@noheal` `@nodps` | Everybody but these |
| `@human` `@orc` `@nightelf` ... | By race |
| `@leader` `@raid` `@noraid` `@nogroup` | By place in a group |
| `@needrepair` `@bagfull` `@bagalmostfull` | Whoever has a problem with its equipment or bags |
| `@inside` `@outside` `@<zone>` | Whoever is in a dungeon, outside of one, or in this zone |
| `@nc=<strategy>` `@co=<strategy>` `@react=<strategy>` `@dead=<strategy>` | Whoever has this [strategy](#14-strategies-how-a-bot-behaves). `@nonc=` and so on = whoever does not |
| `@need=[item]` `@use=[item]` `@sell=[item]` `@greed=[item]` | Whoever needs it, can use it, would sell it, or would only take it |
| `@quest=[quest]` | Whoever has this quest, also when it is finished. You can name several |
| `@random` `@random=25` | Half of them, or 25%. `@fixedrandom=25` = always the same ones |
| `@guild` `@guild=<name>` `@noguild` `@gleader` `@rank=<name>` | Bots in a guild, in this guild, without one, guild leaders, and bots with this rank. Names without spaces: `@rank=guildmaster`. A new rank name works after 5 minutes at most |

Example: `/r @ranged stay`, `/r @group2 attack`, `/r @tank tank attack`. You can write several: `/r @60 @tank stay`.

**More words that go in front**

| Write | What it does |
|---|---|
| `queue <command>` | One bot after the other, a second apart. In a group or raid: `/p queue jump` |
| `do <action>` | Does this action at once, by its name in the code: `do attack my target` |
| `#p <command>` | The bot answers in the group. Also `#r` raid, `#g` guild, `#w` whisper |

`chat party` makes it answer there from now on. Also `raid`, `guild` and `whisper`.

A random bot that is not in your group listens only to `who`, `where`, `join`, `invite`, `ginvite`, `lfg`, `leave`, `wts`, `sendmail`, `pvp stats` and `rpg status`. The bot of another player only answers `who`, `where`, `pvp stats` and `rpg status`.

## 4. Move

| Command | What it does |
|---|---|
| `wander` | Follows you loosely, and looks around while you stand in a town. This is the default |
| `follow` | Follows you to its exact place |
| `stay` | Stays here |
| `free` | A bot of your group goes its own way, until you say something else |
| `guard` | Guards this place: it fights around it and comes back after a fight. With `nc +grind` it also attacks what comes near by itself. `follow` ends it |
| `flee` | Runs to you and leaves every fight, until you say `follow`, `wander` or `attack` |
| `runaway` | Runs from the enemy |
| `summon` | Teleports to you |
| `go <name>` or `go <x>,<y>` | Goes to an NPC, a player, an object, a `position` or a place near it. `go ?` shows where it is |
| `go travel <name>` | A long journey to an area or a creature: `go travel Goldshire` |
| `go to <name>` | The same for a bot that does not follow you. One that follows tells the way |
| `go how <name>` | How far it is, and in which direction |
| `follow target <name>` | Follows this member of the group and not you. `follow target none` ends it |
| `wait <seconds>` | Does nothing, 20 seconds at most |
| `where` | Where the bot is, what it does, whom it follows, and whether it is stuck |
| `move from group` | Goes away from the group |
| `jump` `jump forward` `jump back` | Jumps |
| `formation <name>` | How they walk with you: `near` `far` `melee` `queue` `chaos` `circle` `line` `shield` `arrow`. `custom` = each bot keeps the place that it has now, seen from you. `reset` = the usual one |
| `disperse set <yards>` | Keeps this distance to the others |
| `disperse disable` | Stops that |
| `position <name> set` `?` `reset` | Remembers a place under a name |
| `enter vehicle` `leave vehicle` | Gets in or out |
| `teleport` | Uses a portal or teleporter next to it |
| `taxi ?` | Shows the flights at a flight master. `taxi <number>` takes one |
| `home` | Makes the selected innkeeper its home |

**`wander` or `follow`?**

| | `wander` (the default) | `follow` |
|---|---|---|
| When you walk | It comes after you when it is more than 5 yards from its place | It always goes to its exact place |
| When you stand in a town | It walks to the NPCs around you and looks at them. It sells and buys nothing | It stands next to you |
| When you stand somewhere else | A random bot does its own quests, gathers and fights near you | It stands next to you |
| Loot, eating, herbs | First that, then it comes | The same |
| More than 50 yards away | It comes back | It comes back |

- They look more like real players with `wander`. With `follow` they stay in a tight group, which is easier in small corridors.
- For all bots: `Playerbots.UseWanderAsDefaultFollowStrategy = 0` makes `follow` the default.
- A bot keeps what you told it. One that you know from before still has `follow`: whisper `wander` once.
- `nc -follow` ends both.

**How far: `range`**

`range <what> <yards>` changes a distance for one bot, `range <what> 0` gives the default back, and `range ?` shows all of them. The bot remembers it.

| `<what>` | What it is | Default |
|---|---|---|
| `follow` `followraid` | How near it follows you, and the same in a raid | 1.5 and 5 |
| `wandermin` `wandermax` | With `wander`: when it comes after you, and how far it may go from you | 5 and 50 |
| `loot` | How far it goes for loot, 50 at most | 25 alone, 15 in a group, 10 in your group |
| `guard` | With `guard`: how far from its place an enemy may be | 75 |
| `spell` `shoot` `heal` `flee` | In a fight | 28.5, 30, 38.5 and 8 |

Example: `/p range wandermax 20` keeps them closer to you.

**Send bots to a place with the mouse** ([video](https://www.youtube.com/watch?v=Pwt7schIC08))

| Command | What it does |
|---|---|
| `rtsc` | Gives you the spell "aedm". Click next to bots to choose them, and then on the place where they go |
| `rtsc select` | Chooses bots without a click: `/r @tank rtsc select`. `rtsc toggle` changes it, `rtsc cancel` ends it |
| `rtsc move` | From now on, every click moves these bots |
| `rtsc last` | Goes to the last click |
| `rtsc save <name>` | The next click is saved under this name. `rtsc save here <name>` saves where the bot stands |
| `rtsc go <name>` | Bots go there: `/r @tank rtsc go 1` |
| `rtsc show` | Shows the saved names. `rtsc show <name>` marks the place |
| `rtsc unsave <name>` | Forgets the place |
| `rtsc reset` | Forgets all places, and takes the spell away |

## 5. Fight

| Command | What it does |
|---|---|
| `attack` | Attacks your target. `attack rti` = the one with the icon |
| `do attack my target` | The same, but stops everything else, and says why when it cannot |
| `tank attack` | Only the tanks attack |
| `pull` | A tank pulls your target. Others do it too after `co +pull`. `pull rti target` = the one with the icon |
| `max dps` | All damage, no care for mana or threat |
| `grind` | Attacks everything nearby |
| `warning` | Bots leave a dangerous place |
| `release` `revive` | A dead bot leaves its body, or comes back at a spirit healer |
| `reset` | Stops what it does now, and starts again |
| `reset botAI` | The bot forgets all your orders and strategies |

**Icons above targets**

| Command | What it does |
|---|---|
| `rti <icon>` | The bots attack the target with this icon first, also before the one of `attack`: `skull cross circle star square triangle diamond moon` |
| `rti cc <icon>` | They keep the target with this icon out of the fight, for example with Polymorph. Default: `moon` |
| `do attack rti target` | Attack the icon now |

**Orders for one member of the group**

| Command | What it does |
|---|---|
| `order assist <name>` | Attacks what this member attacks |
| `order protect <name>` | Attacks who attacks this member |
| `order none` | Chooses again by itself |

**Healers**

| Command | What it does |
|---|---|
| `focus heal +<name>` | Heals only this player, and nobody else in the group. More names: more players. `-<name>` takes one off the list |
| `focus heal ?` | Shows the list. `focus heal clear` empties it: the bot heals everybody again. So it does after a logout, or when these players leave the group |
| `boost target +<name>` | Innervate and Power Infusion are for this player |
| `revive target +<name>` | Rebirth and the soulstone are for this player |
| `buff target +<name>` | Fear Ward is for this player |

`-<name>` takes one off, `?` shows the list and `none` empties it.

**Hunters:** `range shoot <yards>`. The same for `spell`, `heal`, `flee`. `range shoot ?` shows it.

## 6. Spells and buffs

| Command | What it does |
|---|---|
| `spells` | Shows its spells. `spell <name>` shows one |
| `aura` | Shows all effects on it, with the time that is left |
| `cast <spell>` | Casts it. `cast <spell> on <name>` = on somebody, `cast <spell> 3` = three times. The bot ends its running cast first. It stops, stands up, gets off its mount and leaves its form for it |
| `cast summon <name>` | Warlock: summons this member of the group. It needs three members at the place, the warlock too, but no spell and no soul shard |
| `castnc <spell>` | The same, outside of a fight |
| `cancel cat form` | Druid: ends the form. Also `bear`, `travel`, `tree`, `moonkin` and `aquatic` |
| `ra [spell]` | Takes an effect off the bot |
| `ss +<spell>` | Never uses this spell, nor an item that casts it. `ss -<spell>` allows it again. Also several: `ss fireball, -frostbolt` |
| `ss ?` `ss reset` | Shows the list, or empties it |
| `place totems` | Shaman: sets the totems of its strategies now |
| `rebuff` | Gives all buffs again |
| `buff` | Shows the food, elixirs and so on in its bags that give a buff |
| `trainer` | What it can learn from the selected trainer. `trainer learn` learns it |
| `runeforge` | Death knight, near a runeforge: a rune on its weapon. With a link it takes that rune, and keeps it |

## 7. Talents, glyphs and equipment

| Command | What it does |
|---|---|
| `maintenance` | Everything at once: spells, talents, food, repair, enchantments, gems |
| `autogear` | Better equipment |
| `autogear green` | Not better than this quality: `white green blue purple orange` |
| `autogear 200` | Up to this item level |
| `autogear match` | As good as yours |
| `autogear reset` | Takes everything off first. Your own character keeps the old equipment in its bags, for other bots it is gone |
| `autogear bis` | The best of a raid. Needs `AutoGear.BisCommand = 1`. The old equipment as with `reset` |
| `equip upgrade` | Puts on better items from its bags |
| `talents` | Shows the build |
| `talents spec list` | Shows all builds. `talents spec <name>` takes one |
| `talents apply <link>` | Takes the talents of a link |
| `talents switch` | Changes between the first and the second build |
| `talents reset` | Forgets all talents |
| `glyphs` | Shows its glyphs. `glyph equip <6 ids>` puts them in, `remove glyph` takes them out |
| `glyph [item]` | Uses this glyph from its bags. `glyph [item] 2` = in slot 2. `glyph remove 2` empties slot 2, `glyph wanted` = what it still needs |
| `skill` | Shows its skills. `skill cooking` = one. `skill unlearn mining` forgets a profession, not for a random bot |

## 8. Items, loot and trade

| Command | What it does |
|---|---|
| `c`, `items` or `inv` | Shows its bags. `c [item]` = how many it has |
| `e [item]` | Puts it on. `ue [item]` takes it off. `e mh [item]` and `e oh [item]` choose the hand, `e ?` shows what it wears |
| `u [item]` | Uses it. `u [item] [target]` = on something. `u go` = the nearest object, such as a door or a chest. A bandage or a scroll also works on your target. With the cheat `Cheat.Item` it also uses a potion, elixir, scroll, bandage or bomb that it does not have |
| `s [item]` | Sells it. `s *` = all grey items, `s vendor` = everything that sells. `bb [item]` buys it back |
| `b [item]` | Buys it |
| `t [item]` | Trades it to you. `nt [item]` = without an answer |
| `2g 3s 5c` | Gives you this money |
| `bank [item]` | Puts it in the bank. `bank -[item]` takes it out |
| `gb [item]` | The same for the guild bank. A random bot does this only for an admin |
| `sendmail <name> [item]` | Sends it by mail |
| `mail ?` | Shows its mail. Also `mail take`, `mail read`, `mail delete`. A bot without a player sends your letter back |
| `repair` | Repairs everything at a smith near it |
| `destroy [item]` | Destroys it |
| `eat` `drink` | Now |
| `open items` | Opens bags and boxes with loot in them |
| `unlock items` | Rogue: opens the locked boxes in its bags. `unlock traded item` = the one in the trade window |
| `lockpick` | Rogue: opens the locked door or chest nearest to you, up to 30 yards away |
| `roll [item]` | Rolls for it when it is better than what it has. `roll 1 50` rolls the dice |
| `roll need` `roll greed` `roll pass` `roll de` | Its choice for the open rolls of the group, with a link for one item. `roll auto` = as it likes |
| `keep [item]` | Never sells it. Also `keep need`, `greed`, `equip` or `bag`: what it does with it. `keep none [item]` ends it, `keep ?` shows all |
| `ah [item] 5g` | Your own character offers it at the auction house. `ah bid [item] 5g` buys it there |
| `auction` | Shows what it sells there. `auction remove [item]` takes it back |
| `craft [item]` | Makes it for you |
| `mill` `mill [herb]` | Scribe: turns five herbs into pigments |
| `prospect` `prospect [ore]` | Jewelcrafter: looks for gems in five pieces of ore |
| `wts [item]` | A random bot may say what it would pay for it |
| `qi [item]` | Says what it thinks about an item |

**Outfits**

| Command | What it does |
|---|---|
| `outfit <name> +[item]` | Adds an item. `-[item]` takes it off the list |
| `outfit <name> update` | Saves what it wears now |
| `outfit <name> equip` | Puts it on. `replace` takes everything else off first |
| `outfit ?` | Shows all. `outfit <name> reset` deletes one |

**What bots pick up**

| Command | What it does |
|---|---|
| `nc +loot` | Bots take loot |
| `ll all` `ll normal` `ll gray` `ll quest` `ll skill` | What they take. `ll +trash` or `ll -vendor` changes only that kind: `equip` `quest` `skill` `disenchant` `use` `vendor` `trash` |
| `ll [item]` | Also this item. `ll -[item]` = not any more |
| `ll ![item]` `ll ![object]` | Never this. `ll -![item]` = again. `ll clear` empties all lists |
| `survey` | What it can collect here. `find [object]` goes there and waits |
| `get [object]` | Collects or opens it, and comes back |
| `add all loot` | Takes everything around it now |
| `loot` | The same |

**Words in place of an item.** `s gray`, `gb herb` and `bank recipe all` work too:

| Group | Words |
|---|---|
| Quality | `gray white green blue epic legendary` |
| Materials | `cloth leather ore meat herb elemental enchanting` |
| To use | `potion elixir flask scroll food bandage` |
| Other | `recipe` (that it can learn), `recipe all`, `arrows`, `bullets`, and places such as `head` or `trinket 1` |

## 9. Quests

| Command | What it does |
|---|---|
| `quests` | How many it has. `quests all` = the list |
| `[quest]` or `q [quest]` | How far it is |
| `accept [quest]` | Takes it from the selected NPC. `accept *` = all |
| `drop [quest]` | Gives it up. `drop all` = every quest |
| `share [quest]` | Shares it with the group |
| `talk` | Talks to the selected NPC, and hands quests in |
| `r [item]` | Takes this reward |
| `quest reward auto` | It chooses the reward itself. `list` = you choose, `ask` = only when more than one is good, `reset` = as in the settings |
| `u [object]` | Uses an object. `los` shows the links |

## 10. Send bots on their own way

| Command | What it does |
|---|---|
| `rpg status` | What the bot does now |
| `rpg status do quest` | Works on its quests. `rpg status do quest <id>` = this one |
| `doquest [quest] [quest]` | Only these quests. It first fetches those that it does not have, and tells you which ones it cannot take. When all are done it comes back. `doquest ?` shows the list, `doquest` ends it |
| `rpg do quest [quest]` | A quest that it has |
| `rpg only doQuest` | From now on only quests, without an end. For tests. Works with each activity below. `rpg only off` = everything again |
| `rpg status do grind near` | Kills the creatures of its level near it |
| `rpg status go grind` | Travels to a place with creatures of its level, and kills them there |
| `rpg status go city` | Visits a city |
| `rpg status go fish` | Goes fishing |
| `rpg status go explore` | Discovers areas that it does not know |
| `rpg status do gather` | Gathers herbs, ore or skins |
| `rpg status go inn or village` | Goes to an inn or flight master |
| `rpg status go travel flight` | Takes a flight |
| `rpg status do wander npc` | Visits NPCs |
| `rpg status do rest` | Rests |
| `rpg status idle` | Chooses something new |

An altbot gets the strategy `rpg` for such an order.

**Your own bots quest by themselves:** `/p nc +rpg,+grind,-follow`. Then you can leave the group.

**What they do on such a journey**

| Command | What happens |
|---|---|
| `rpg status do gather` | The bot goes to the nearest herbs, ore veins or creatures of its level, for one of its professions: Herbalism, Mining or Skinning. It goes from one to the next for 15 minutes. It leaves a herb or vein alone when two strong enemies stand next to it |
| `rpg status go explore` | The bot goes to an area of its level where it has never been, and from there to others nearby, up to five. It gets the experience for them. It does not go to the towns of the other side, and takes no quests on the way. By itself a bot stays within `ExploreMaxDistance` (1,000 yards), your order has no limit |
| `rpg status go fish` | The bot fishes for 15 minutes at a lake, a river or the sea |
| `rpg status go city` | Bank, mailbox, auction house and trainers |

Bots without a player do all this by themselves. How often: chapter 7 of the settings, see [Configuration](Playerbot-Configuration.md).

## 11. Pets

| Command | What it does |
|---|---|
| `pet aggressive` `pet defensive` `pet passive` | What the pet does by itself. `pet stance` shows it |
| `pet attack` `pet follow` `pet stay` | Now |
| `pet autocast <spell>` | The pet uses this by itself, or stops that |
| `pet dismiss` `pet call` | Sends it away, until you call it |
| `tame name <name>` | Hunter: gets this pet. Also `tame id <id>` and `tame family <family>`. A character of yours that has a pet first needs `tame abandon` |
| Without a pet | Hunter: it tames the beast that it fights, by itself. Not in a dungeon |
| `tame rename <name>` | A new name for the pet |
| `tame abandon` | Lets the pet go |

## 12. Groups and guilds

| Command | What it does |
|---|---|
| `join` | The bot joins your group |
| `invite` | The bot invites you to its group. `invite <name>` = somebody else |
| `leave` | Leaves the group |
| `bg free` | Leaves the battleground, or the queue for one |
| `logout` | One of your own bots logs out. `logout cancel` stops that |
| `give leader` | Gives you the lead |
| `lfg` | The bot fills an empty place: tank, healer or damage. `lfg 25` = for a raid of 25 |
| `ginvite` | Invites you to its guild. `ginvite <name>` = somebody else |
| `guild promote <name>` `guild demote <name>` | Changes a rank. A random bot does this, `guild remove` and `guild leader` only for an admin |
| `guild remove <name>` `guild leave` | Out of the guild |
| `guild join` | The bot joins your guild. You need the right to invite |
| `guild leader <name>` | A bot that leads its guild gives the lead to this member |

**Work for the guild.** You lead a guild with random bots? Then give them work without a whisper. Write it in the guild window:

| Where | Example | What the bots do |
|---|---|---|
| Message of the day | `Meeting: Goldshire 20:00 21:00` | All bots go there, from 30 minutes before the start until the end |
| Officer note of a bot | `Farm: Copper Ore 40` | Collects 40 pieces |
| | `Craft: Heavy Silk Bandage 20` | Makes 20 |
| | `Kill: Defias Pillager` | Hunts them |
| | `Explore: Westfall` | Walks around there |
| | `skip order` | Does no work for the guild |
| Guild information | `Share:` | What everybody should have, in the lines below it. The bots make it, farm it, buy it and give it to each other |
| | `all Heavy Runecloth Bandage 20` | For all members |
| | `tank Flask of the Titans 2` | Also `melee`, `ranged`, `dps`, `heal` or a class |

This work comes before everything else but a meeting: the bots leave what they do. Only a bot with broken equipment repairs it first.

It takes up to a minute until a bot begins. Times are those of the server.

Bots in your guild craft only with real materials. For the share list they pay at most 1.5 times the price that bots ask in the auction house.

## 13. Ask a bot something

| Command | What it does |
|---|---|
| `who` | Race, build, class, level, equipment, zone |
| `who <profession>` | Its skill |
| `stats` | Bags, gold, experience |
| `target` `attackers` | Whom it attacks, and who attacks it |
| `dps` | How much damage the group does, about |
| `calc [item]` | What an item is worth to it |
| `pvp stats` | Honor, arena points, teams |
| `rep all` | Its reputation with everybody. `rep` = only with the side of your target |
| `emblems` | Its emblems |
| `los` | What it can see: creatures, NPCs, objects, items |
| `target me` | It selects you |
| `speak /s Hello` | It says this. Also `/y /p /g /r`, or `/1` to `/3` for a channel |
| `emote <name>` | An emote |
| `flag cloak off` | Hides the cloak. Also `helm`, `pvp`, `sheathe`, and `on` or `toggle` |

## 14. Strategies: how a bot behaves

A strategy is a way to behave that you can switch on and off. `co` is for a fight, `nc` for outside of a fight, and `de` for a dead bot.

| Write | It does |
|---|---|
| `co ?` `nc ?` | Shows what is on |
| `co +aoe` | On |
| `co -aoe` | Off |
| `co +aoe,-threat` | Several at once |
| `co !` `nc !` | Back to normal |
| `save ai raid` `load ai raid` | Saves all strategies and settings of the bot under the name `raid`, and takes them back. `list ai` = all names |

Bots choose the right ones by their talents, so most of the time you need none of these. The ones that players use most:

| Write | It does |
|---|---|
| `co +passive` | Does nothing in a fight, until you say `attack` |
| `co -cc` | No Polymorph and so on |
| `co +focus` | Only one enemy, no spells that hit others |
| `co +threat` | Takes care not to get the enemy |
| `co +healer dps` | A healer also does damage |
| `co +wait for attack` | Waits first. `wait for attack time 5` = 5 seconds |
| `co +mark rti` | Puts icons above enemies |
| `co +tremor` | Shaman: this totem |
| `nc +loot` | Takes loot. `nc +gather` takes herbs and ore |
| `nc +rpg,+grind,-follow` | Quests on its own |
| `nc +silent` | Tells you nothing |
| `nc +felhunter` | Warlock: this demon |

**[All strategies](Playerbot-Strategies.md)**, also for each class, and your own order of spells.

## 15. What bots do by themselves

| You | Your bots |
|---|---|
| Take a quest | Take it too |
| Talk to a quest giver | Hand in their finished quests. When it collects something, such as wool cloth, they give what they have |
| Mount or dismount | Do the same |
| Go into a dungeon | Follow you |
| Go into a battleground | Stay next to you, and leave the flags and bases to others. The server can [change that](Playerbot-Configuration.md#i-want-) |
| Use a meeting stone | Teleport to it |
| Take a flight | Fly with you |
| Click an object and stop | Use it |
| Open a trade window | Show their bags |
| Fish | Fish next to you |
| Start a ready check | Answer it |

**Random bots** without a player also work with their professions in towns: they craft, put better enchantments on their gear, and turn herbs and ore into pigments and gems. Your own bots do that only when you ask: `craft`, `mill` and `prospect`, see [Items](#8-items-loot-and-trade).

They pay with their own money, and go to the place for it:

| Where | What they do there |
|---|---|
| Vendor | Sell, repair, buy food, water and arrows |
| Trainer | Learn new spells, recipes and riding. Then they buy a mount. The skill of their professions grows with their level |
| Bank | Put away what they need later, and take back what they need now |
| Auction house | Sell what others can use. Buy better equipment, glyphs, materials and things for a quest |
| Mailbox | Take money and items |

## 16. For game masters

**One bot.** The commands with `init=`, `levelup`, `refresh`, `random` and `quests` are only for bots that came with `addclass`. Normal players may use them too

| Command | What it does |
|---|---|
| `.playerbots bot init=auto <name>` | New level, talents and equipment, as yours |
| `.playerbots bot init=rare <name>` | The same with a quality: `white green blue epic legendary` |
| `.playerbots bot init=<number> <name>` | The same, with items up to this gear score |
| `.playerbots bot levelup <name>` | One level more |
| `.playerbots bot refresh <name>` | Repairs, heals, new food |
| `.playerbots bot refresh=raid <name>` | Removes its saved dungeons and raids |
| `.playerbots bot random <name>` | A completely new bot |
| `.playerbots bot quests <name>` | Finishes its class quests, and those that open dungeons and raids. **Careful:** it also empties its bags |
| `.playerbots bot initself` | **Careful:** does this with **your own** character. Also `initself=rare` and so on |
| `.playerbots bot reload` | Reads the settings again |
| `playerbots exec <bot> <command>` | This bot does it, as if it told itself |
| `cheat ?` | Whisper it, only as a game master: shows the help that a bot gets. `cheat +gold,-taxi` changes it: `gold` (buying, training and repairs are free), `taxi`, `food`, `item`, `glyph`, `raid`, `breath`, `health`, `mana`, `power` |
| `wipe` | Whisper it to your bot, or say it in the group: the bot dies at once |

**All random bots** (best in the console). With a name after it, most of these are for one bot: `playerbots rndbot init Bob`.

| Command | What it does |
|---|---|
| `playerbots rndbot zones` | How many bots there are in each zone, of which side and level. The busiest zone is first |
| `playerbots rndbot stats` | How many there are, what they do, which bots have a problem (no weapon, broken gear, full bags), how fast the server is, and what happened in the last 10 minutes. In the game the answer comes in your chat |
| `playerbots rndbot queststats` | Which quests the bots finish or give up. Needs `Playerbots.CollectDetailedQuestStats = 1`. `questdump` writes it to `playerbots_quest_stats.json` |
| `playerbots rndbot reload` | Reads the settings again |
| `playerbots rndbot update` | The manager looks at the bots now, not at its next turn |
| `playerbots rndbot init` | New level, talents and equipment for all. This and the next ones do one bot after the other, so with thousands of bots it takes minutes |
| `playerbots rndbot refresh` | Heals and repairs all |
| `playerbots rndbot teleport` | All to a place of their level |
| `playerbots rndbot grind` | All to a place with enemies of their level |
| `playerbots rndbot revive` | All dead bots come back |
| `playerbots rndbot levelup [name]` | One level more for all, or for one bot |
| `playerbots rndbot clear` | **All** back to the first level |
| `playerbots rndbot reset` | Forgets what the server remembers about the bots. Restart after it |

**Other**

| Command | What it does |
|---|---|
| `.playerbots ah stats` | How many auctions there are. Also `ah price [item]`, `ah update` and `ah clear`, see [the auction house](playerbots-ah-config.md#commands) |
| `.playerbots travel show` | Shows the [travel nodes](playerbots-travelnode-system.md#commands) and links of this zone as lights, for a minute. In a battleground: the ways of the bots. Also `show node` and `show link` |
| `playerbots travel stats` | How many travel nodes and links there are now, how many places there are in the game, and how many of those a bot can get to. `travel missing` lists the others, in the console |
| `.playerbots travel addnode <name>` | A new travel node. Also `remnode`, `savenode` and `generatenode` |
| `playerbots pmon toggle` | Measures what costs time, see [measuring](advanced-measure-and-debug.md#what-costs-time) |

## 17. Debug: what does this bot do, and why?

**It tells you all the time.** A minus in place of the plus ends it. Always with `nc`, it also works in a fight:

| Whisper | It tells you |
|---|---|
| `nc +debug` | Everything that it does: the action, 1 = done or 0 = not possible, how important it is, and why |
| `nc +debug move` | Each step on its way: straight, over the travel nodes, by ship, and why it stops. Also what it wants there |
| `nc +debug spell` | Each spell, and why a spell failed |
| `nc +debug quest` | Says when it takes, drops or finishes a quest, and what it has collected |
| `co +debug rpg` | Says only when it takes, drops or finishes a quest. This one needs `co` |
| `nc +debug llm` | The whole answer of the language model |

Several at once: `nc +debug move,+debug spell`. All off: `nc -debug,-debug move,-debug spell,-debug quest,-debug llm`.

**It tells you once.** Whisper `cdebug <word>`, or type `playerbots inspect <bot> <word>` as a game master, also in the console:

| Word | You see |
|---|---|
| `state` | In a fight, outside of a fight, or dead |
| `strategy` | Its strategies |
| `action` | The last things that it did |
| `target` `tpos` | Its enemy, and where that is |
| `hp` | Its health, and that of its enemy |
| `position` `movement` | Where it is, and where it goes |
| `budget` | Its money, and what it saves for |
| `values` | Everything that it knows. This is a lot of text |

**On the map**, for a game master:

| Command | What it does |
|---|---|
| `.playerbots travel show` | Shows the travel nodes and links of this zone for a minute, or in a battleground the ways of the bots |
| `.playerbots debug bg showpath=<number>` | In a battleground: only this way. Also `showcreature=<id>` and `showobject=<id>` |

**Only for game masters who work on the code:** `cdebug spell <id>`, `cdebug sound <id>` and `cdebug llm <text>` try a spell effect, a sound, or a question to the language model.

## 18. Macros to copy

Type `/macro` in the game, make a new one, and put it on your action bar.

**The tank pulls first.** The others begin 8 seconds later. `/in` needs the addon Slashin, or an ElvUI that has it:

```
/p @dps co +passive
/p @heal co +passive
/p @tank attack
/in 8 /p @dps co -passive
/in 8 /p @heal co -passive
```

**Bloodlust and Heroism: never, or again**

```
/p @shaman ss +2825,+32182
```

```
/p @shaman ss -2825,-32182
```

**Run away with me, and do not fight**

```
/p reset
/p nc -stay,+follow,+passive
/p co +passive
/p do follow
```

**Come with me, and fight again**

```
/p nc -stay,+follow,-passive
/p co -passive
/p do follow
```

**The skull on a creature by its name.** Here for Web Wrap in Naxxramas:

```
/target Web Wrap
/stopmacro [noharm][dead]
/script SetRaidTarget("target", 8)
```

---

Thanks to Whipowill for the [first manual](https://github.com/whipowill/wow-addon-playerbots/blob/master/MANUAL.md), and to fuzz1111 and Ky for testing many commands.
