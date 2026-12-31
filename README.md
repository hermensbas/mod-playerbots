<div align="center">
  <img src="banner.png" alt="Playerbots" width="700px">
  <br>
  <a href="travelnodes/worldmap.svg"><img src="travelnodes/worldmap.svg" alt="The world map with the ways that our bots know" width="700px"></a>
</div>

> **Thank you.** Most of the work behind these bots is not ours. It belongs above all to
> [cmangos playerbots](https://github.com/cmangos/playerbots) and
> [mod-playerbots](https://github.com/mod-playerbots/mod-playerbots). It all began with the
> [playerbots of ike3](https://github.com/ike3/mangosbot). [Who did what](#thanks).

# Playerbots

Bots that play World of Warcraft (3.3.5a, Wrath of the Lich King) with you, on your own server.

- They fill the world: they quest, travel, trade, gather, fish, chat, and join guilds.
- They play with you: invite them for quests, dungeons, raids and battlegrounds.
- Your own characters can come along as bots.

This is a module for [AzerothCore](https://www.azerothcore.org). It needs **our own version** of AzerothCore, which you
download in step 3. The normal AzerothCore does not work.

**Read more:** [All commands](wiki/Playerbot-Commands.md) · [Buttons for them](add-ons/multibot/README.md) · [Wiki](wiki/Home.md)

## Our code standard

Good bots need good code. These rules hold for every change:

- **Simple first.** The simplest code that does the job, in small functions that do one thing.
- **Readable.** One layout for all files, braces always, clear names, and above every class and every function one short
  sentence that says what it is for.
- **Safe.** Every pointer has a clear owner, and a bot never keeps a player or creature longer than one moment.
- **Real players come first.** No change may slow down or harm a real player.
- **Checked.** `make check` tests the rules that a computer can test. A push with a fault is refused.

[All rules, one by one](#the-code-standard-rule-by-rule)

## The idea behind the bots

**Your world feels like one with real players in it, also when you play alone.** Some bots are your buddies: for quests,
dungeons, raids and battlegrounds. The others live in the world and behave like players. They do quests, fight, travel,
gather, and hang around in the cities.

**Bots do it for real, like cmangos.** An example. A druid needs 5 Earthroot for a quest, but it cannot pick herbs:

| | What the bot does |
|---|---|
| Somebody sells Earthroot | It travels to a city, buys it at the auction house, takes it out of the mailbox, and goes on with its quest |
| Nobody sells it | The quest waits, and the bot does something else |

## Where our bots come from

We build on two projects, and each has its own role. **[cmangos playerbots](https://github.com/cmangos/playerbots)** is
our reference for the core of the bots: how they move, fight and live in the world.
**[mod-playerbots](https://github.com/mod-playerbots/mod-playerbots)** is our reference for bots that work out of the
box, and for everything that connects them to AzerothCore.

**cmangos is optimized for Classic, mod-playerbots for Wrath of the Lich King.** Our bots play Wrath. So we take from
cmangos how a bot behaves, and use the spells, talents and numbers of Wrath with it.

### 1. cmangos playerbots: the core of the bots

This is our first reference. What bots do here, they do for real, like cmangos.

**The brain**

- the engine: strategies, triggers, actions and values
- which bots are active and which are paused
- logging the random bots in and out, and managing them

**Movement and travel**

- movement and basic behaviour, including everything in `MovementAction`
- following, staying, keeping distance and fleeing
- long journeys: finding the way, travel nodes, flight paths, ships, lifts and portals
- mounts, flying and swimming

**Fighting**

- classes and class skills
- choosing a target, pulling, threat, healing, buffs and dispels
- pets, totems, potions, food and other items used in a fight
- dying, releasing, walking back to the body and reviving
- duels, arenas and battlegrounds

**Items and money**

- bag and bank management: what to keep, wear, sell, store or destroy
- looting and rolling for loot
- bank, guild bank, mail and trading
- auction house, vendors, repairs and saving money for a goal

**Questing**

- choosing a quest, accepting it and travelling to the right place
- doing it: fighting, collecting, using quest items and talking to NPCs
- getting quest items in another way, such as from the auction house
- handing in the quest and choosing the best reward
- sharing quests with the group, and dropping quests that no longer make sense

**Errands: what a bot needs to do first**

- full bags: sell, store or auction items
- broken gear: repair it
- new spells: visit a trainer
- mail: collect it

**Skills**

- crafting, gathering and fishing
- trainers and professions

**Living with others**

- groups, the dungeon finder, meeting stones and ready checks
- guilds: inviting, guild orders and sharing items
- chat, emotes and greetings
- chat commands to the bots, and who may use them
- cheats, such as free food and reagents, each with its own setting

### 2. mod-playerbots: bots that work out of the box

This is our second reference. Bots should work right after the install, with little to no micromanagement.

**Out of the box**

- the scripted raids and dungeons
- talents and glyphs
- class skill optimization for Wrath (WotLK)
- level brackets, which balance the bots over the levels
- `RpgStatusProbWeight`, which steers how often bots choose each activity when they have no errand

**Working with AzerothCore**

- how the module connects to the core: its hooks and events
- how a bot logs in and plays without a game client: its session and the game packets
- how bots use the systems of the core: maps, spells, quests, groups, guilds, mail and the auction house
- how bots use the walking maps (mmaps) of the core
- the database of the bots, next to the databases of the core
- the rules and numbers of Wrath (3.3.5a), as AzerothCore has them

### Which one to follow

| Question | Follow |
|---|---|
| How does a bot move, fight, trade, craft or manage its bags? | cmangos |
| How does a bot do its quests? | cmangos |
| Which activity does a bot choose? | cmangos for what it needs: errands, bags and quests |
| How often does it choose each activity? | mod-playerbots: `RpgStatusProbWeight` |
| Which spells, talents and numbers does a bot use? | mod-playerbots: those of Wrath |
| How are bots balanced over the levels? | mod-playerbots: level brackets |
| How does a bot play a scripted raid or dungeon? | mod-playerbots |
| How do we write it in code? | AzerothCore |

**When both play a part:** cmangos tells us *what* a bot does, and AzerothCore decides *how* we write it. The core of
cmangos is a different one, so the same function can behave differently there. Take the rule from cmangos, then check
what AzerothCore does with it.

## What you need

| | |
|---|---|
| System | Linux: Ubuntu 24.04 or later, also in a virtual machine |
| Computer | Preferred: 8 cores, 32 GB memory, 100 GB SSD |
| Game | Your own World of Warcraft 3.3.5a, in English |

## Install

Copy each step into the terminal, one at a time. Does it end with `STOPPED`? Do what it says, and type the same command
again. Nothing gets lost.

### 1. Get the bots

```bash
sudo apt update && sudo apt install -y git make
git clone https://github.com/hermensbas/mod-playerbots.git --branch=master ~/azerothcore/modules/mod-playerbots
cd ~/azerothcore/modules/mod-playerbots
```

The first line installs `git` and `make`. You need `make` for all steps below.

Stay in this folder: all `make` commands work from here.

### 2. Check your settings

```bash
nano Makefile.env
```

Give your server a name at `REALM_NAME`. Everything else can stay as it is: the address and the number of cores are found
automatically. Save with `Ctrl+O` and `Enter`, and close with `Ctrl+X`.

### 3. Download the core and install the programs

```bash
make download
make deps
```

This downloads our AzerothCore, and installs the compiler, the MySQL database and some small tools.

### 4. Install the server

```bash
make install
```

This makes the database, compiles the server, downloads the maps and makes the settings files. The compile takes the
most time.

Do you want to see the menu with all commands? Type only `make`. Or open a new terminal and type `menu`: that works in
every folder, and `menu start` does the same as `make start`.

### 5. The database: read this once

`make install` did all of this for you. It is important, so this is what it did, and why.

| | |
|---|---|
| **Version** | MySQL 8.0.30 or later. We use and measure MySQL 9.7 LTS on Ubuntu 24.04: `make deps` installs that one there. Not MariaDB, it does not have all of these settings |
| **User** | `acore`, with the password `acore`. It works only on this computer, not from outside |
| **Databases** | `acore_auth` (accounts), `acore_characters` (characters, also of the bots), `acore_world` (the game), `acore_playerbots` (what bots remember) |
| **Our settings** | In a file of their own: `/etc/mysql/mysql.conf.d/zz-acore.cnf` |

**Why other settings?** MySQL waits for the disk after every save. Thousands of bots save all day long, and players wait
with them, for example when they log in. On our server with 3,000 bots MySQL waited 352 seconds in each hour. With these
settings it was only 38:

| Setting | What it does | What you give up |
|---|---|---|
| `disable_log_bin` | No second copy of every change. That copy is only for a second MySQL server | You cannot go back to any moment in time. So make backups: `make backup` |
| `innodb_flush_log_at_trx_commit = 2` | Writes to the disk once a second, not after every save | When the power fails, the last second can be lost |
| `innodb_buffer_pool_size` | Keeps the data in memory: an eighth of yours, from 1 to 5 GB. All data with 3,000 bots is 1.2 GB | That memory |
| `innodb_redo_log_capacity = 2G` | Fewer pauses to clean up while it saves | 2 GB on the disk |

**Change it:** set `MYSQL_MEMORY_GB` in `Makefile.env`. With `0` MySQL stays as it is, for example because it also works
for something else. Then, and also once on a server that you installed before 2027:

```bash
make stop && make mysql-config && make start
```

By hand, or on Windows: [the database page](wiki/installation-database-and-config.md).

### 6. Make the walking maps for the bots

```bash
make playerbot-map
```

With these maps bots find their way better. You need no game for it. It takes 10 minutes on 24 cores, and an hour on 4.

### 7. Set the number of bots

```bash
nano ~/azerothcore/env/dist/etc/modules/playerbots.conf
```

Search with `Ctrl+W` for `MinRandomBots`. Change that number and the one of `MaxRandomBots` below it.

| Your computer | Both numbers |
|---|---|
| 4 cores, 16 GB of memory | 500 |
| 6 cores, 32 GB of memory | 1500 |
| 8 fast cores, 32 GB of memory or more | 3000, that is the default |

### 8. Start

```bash
make start
make console
```

You now look at the server. The first start fills the database: wait some minutes until you see `ready...`. Then make
two accounts. Type this in the console, with your own names and passwords.

**An admin account**, to manage the server and to test:

```
account create myadmin mypassword
account set gmlevel myadmin 3 -1
```

**A normal account**, to play:

```
account create myname mypassword
```

| | Admin account | Normal account |
|---|---|---|
| Play, and take bots along | Yes | Yes |
| Commands such as `.server info` and `.modify speed` | Yes | No |
| `.playerbots` shows | Everything | Only `bot` and `account` |

`3` is the highest level, and `-1` means on every realm. Do you want to take it away again?
`account set gmlevel myadmin 0 -1`.

Leave the console with `Ctrl+B` and then `D`: the server goes on. `Ctrl+C` stops the server.

### 9. Play

1. Open `Data/enUS/realmlist.wtf` in the folder of your game, and put in the line that `make start` showed, such as
   `set realmlist 192.168.1.10`.
2. Start the game with `Wow.exe` and log in.
3. The bots log in during the first minutes. Then type this in the chat of the game:

| Type this | What happens |
|---|---|
| `.playerbots bot addclass priest` | A priest of your level comes to help you |
| `/w Name join` | This bot from the world joins your group |
| `/p follow` | Your bots follow you |
| `/p attack` | Your bots attack your target |

`.pb` is short for `.playerbots`. [All commands](wiki/Playerbot-Commands.md)

**Rather buttons?** Copy the folder [`add-ons/multibot`](add-ons/multibot/README.md) to `Interface\AddOns` in the folder of your
game, and name it `MultiBot`. It needs nothing else.

## Every day

First go to the folder: `cd ~/azerothcore/modules/mod-playerbots`. Or write `menu` in place of `make`: that works in
every folder. An older server learns that word with `make menu`, once.

| Type this | What it does |
|---|---|
| `make start` | Starts the server |
| `make console` | Shows the server. Leave with `Ctrl+B` and then `D`. Scroll with the mouse wheel. Hold `Shift` to select text |
| `make console-auth` | The same for the login server |
| `make stop` | Saves everything and stops the server |
| `make backup` | Copies your accounts, characters and bots to `~/azerothcore/var/backup` |
| `make restore` | Shows your backups, and how to put one back. What is there now is copied first |
| `make` | Shows all commands |

**Update to the newest version:**

```bash
make stop && make backup && make download && make build && make config && make start
```

`make backup` saves your accounts and characters first. A new version can have new settings: they are in
`playerbots.conf.dist`, next to your own `playerbots.conf`.

**Begin again with the bots.** Stop the server first. These two only show what would go. Add `SURE=yes` to really do it:
then they make a backup, and delete.

| Type this | What it deletes | What stays |
|---|---|---|
| `make delete-bots` | All random bots, with their items, guilds and auctions. The next start makes new ones | Players, with all their characters. But a guild that a bot leads goes too, with everything in its bank, also when you are a member of it |
| `make delete-auctions` | The hard reset: all auctions of the bots. They put up new ones | Auctions of players. Gold that a player bid on an item of a bot goes back to the player |

The soft reset of the auction house, while the server runs: `.playerbots ah clear`. The auctions of the bots end within a
minute, only those with a bid stay.

## Settings

Your own files are in `~/azerothcore/env/dist/etc`. Change those, and restart: `make stop && make start`. Click on a name
to see all settings in it, with their explanation.

| File | What is in it | Your own file |
|---|---|---|
| **[playerbots.conf](conf/playerbots.conf.dist)** | Everything about the bots | `modules/playerbots.conf` |
| [worldserver.conf](conf/worldserver.conf) | The game: what we changed. [All settings](https://github.com/hermensbas/azerothcore-wotlk/blob/master/src/server/apps/worldserver/worldserver.conf.dist) | `worldserver.conf` |
| [authserver.conf](https://github.com/hermensbas/azerothcore-wotlk/blob/master/src/server/apps/authserver/authserver.conf.dist) | The login. Most people never change it | `authserver.conf` |
| [Makefile.env](Makefile.env) | Name and address of the server, memory for MySQL, folder of your game, repositories | `Makefile.env`, in the folder of the bots |

For another repository in `Makefile.env` you also need the update line above.

The first install fills `worldserver.conf` with our values: PvP, 1 gold for a new character, fast mail and more, see
[the list](conf/worldserver.conf). What you change later stays. Do you want to begin again? Delete the file, and type
`make config`.

### Make the bots as you like them

```bash
nano ~/azerothcore/env/dist/etc/modules/playerbots.conf
```

Search with `Ctrl+W`. Every setting has an explanation above it. These change the most:

| Setting | Default | What it does |
|---|---|---|
| `MinRandomBots`, `MaxRandomBots` | 3000 | How many bots there are, see [step 7](#7-set-the-number-of-bots) |
| `BotActiveAlone` | 10 | How many percent of the bots are fully active while no player is near them. The others travel on, but do little. Bots in your zone are always active |
| `BotActiveAloneSmartScale` | 1 | Fewer active bots when the server gets slow |
| `LevelBrackets.Enabled` | 1 | Keeps bots of every level in the world, by the table below it |
| `RandomBotTalk` | 0 | `1` = bots talk in the chat |
| `RpgStatusProbWeight` | see below | What bots do all day: quests, cities, fishing and more |

**All bots active, everywhere?** `BotActiveAlone = 100` and `BotActiveAloneSmartScale = 0`. Only for a fast computer: look
at `Mean` in `.server info`. It should stay below 100 ms.

**What do bots do all day?** Each time a bot is done, it draws a lot. The weight is the number of lots: a higher one =
more often, `0` = never. In the file it looks like this:

```
Playerbots.RpgStatusProbWeight.DoQuest = 100
Playerbots.RpgStatusProbWeight.GoCity = 30
```

| `RpgStatusProbWeight.` | Default | The bot |
|---|---|---|
| `DoQuest` | 100 | does quests |
| `GoCity` | 30 | hangs around in a city |
| `DoGrindNear` | 25 | fights the creatures near it |
| `DoGather` | 25 | gathers herbs, ore and skins |
| `GoInnOrVillage` | 20 | hangs around at an inn or in a village, such as Goldshire |
| `DoWanderNpc` | 10 | visits the NPCs near it |
| `GoFish` | 10 | fishes |
| `GoGrind` | 5 | travels to another place, and fights creatures of its level there |
| `GoExplore` | 5 | discovers new areas |
| `GoTravelFlight` | 5 | flies to another area |

Together these are 235 lots, so a bot chooses quests almost every second time. Busier cities? Set `GoCity` to 60. No
fishing? Set `GoFish` to 0. How long a bot stays with something: `RpgStatusMinMinutes` and `RpgStatusMaxMinutes`, next to
each weight.

Something else? Look it up in ["I want ..."](wiki/Playerbot-Configuration.md).

**How bots find their way,** and what to do when they cannot reach a place:
[the travel nodes](wiki/playerbots-travelnode-system.md).

## Debug the movement of bots

Moving well is the heart of a bot. This is how you watch it, with your own character as the bot. You need an admin
account for it, see [step 8](#8-start).

Type `/macro`, make a macro of each block, and put them on your action bar. Write the name of your character in place of
`MyName`.

**1. Your character plays by itself.** The same again stops it

```
.playerbots bot self
```

**2. It tells you every step.** `nc -debug move` stops it

```
/w MyName nc +debug move
```

**3. Good equipment, spells, talents and food**, so that it survives

```
/w MyName autogear
/w MyName maintenance
```

**4. Only quests**, and nothing else: no fishing, no cities, no exploring

```
/w MyName rpg only doQuest
```

It has no end until you stop it, switch the bot off, or log out. Everything again:

```
/w MyName rpg only off
```

In place of `doQuest` also `doGather`, `goCity`, `goFish`, `goExplore`, `goGrind` or `goTravelFlight`. With full bags or
broken gear the bot still goes to a vendor first.

**5. Twice as fast**, to see more in less time. `1` is normal

```
.modify speed all 2
```

**6. Show the travel nodes** and the ways between them as lights, for a minute

```
.playerbots travel show
```

**7. How do all bots do?** Journeys, journeys without a way, bots that stand still

```
.playerbots rndbot stats
```

**8. How does the server do?** `Mean` is the time of one update. Below 100 ms is good

```
.server info
```

To watch another bot, select it and write `%t` in place of `MyName`.

**What it tells you:**

```
[M] | new rpg do quest | MoveFar | travel | do-quest | step 59.5y | mob:Mangy Nightsaber @16.3y
```

From left to right: what the bot does, how it goes, its activity, how far this step is, and its goal with the distance.
**The distance to the goal goes down? Good.** It goes up, or the same line comes again and again? Then something is
wrong: type `.gps`, and [send us](#help-us) that place and the last lines.

More: [all debug commands](wiki/Playerbot-Commands.md#17-debug-what-does-this-bot-do-and-why) and
[the travel nodes](wiki/playerbots-travelnode-system.md).

## Something does not work

| What you see | What to do |
|---|---|
| `STOPPED: ...` | Do what the message says, and type the same command again |
| `Killed` while it compiles | Too little memory. Set `CPU_CORE_COUNT=2` in `Makefile.env`, and type `make build` |
| You cannot connect | Is the line in `realmlist.wtf` the one that `make start` showed? Do friends play from another place? Set `REALM_IP` in `Makefile.env`, and open the ports 3724 and 8085 in your router |
| No bots | Wait 5 minutes: they do not all log in at once |
| The server is slow | Fewer bots, see step 7. Did you do step 5? |
| The server crashes | `make stop && make build-debug && make start-debug`. This server is slow, so use fewer bots. After the next crash the report is in `~/azerothcore/env/dist/crashes`. Back to normal: `make stop && make build && make start` |
| Something else | [The complete list](wiki/Troubleshooting.md) |

## Help us

- **You found a mistake?** [Open an issue](https://github.com/hermensbas/mod-playerbots/issues). Write what you did and
  what you saw, and add the crash report if you have one.
- **You repaired something?** Send a pull request to `master`.
  1. Make your own copy (fork) of this project on GitHub, and a branch in it. One subject per pull request, and the
     simplest change that does it: see [keep it simple](.agents/docs/design.md#keep-it-simple-kiss).
  2. [The map of the code](.agents/docs/architecture.md) shows what is where, and where your change belongs. Check it
     with `make check`, or `python3 apps/codestyle/check.py`.
  3. Test it in the game, and write in the pull request how you did that.

## The code standard, rule by rule

For everybody who changes the code. Why we have it: see [our code standard](#our-code-standard).

| | Rule | Who checks it |
|---|---|---|
| 1 | One layout for all files. `make format` makes it | `make check` |
| 2 | Braces always, also around a single line | `make check` |
| 3 | One short, plain sentence above every class and every function, after `///`: what is it for. Only once: in the header, or in the `.cpp` when the function is only there | `make check` |
| 4 | A function has 100 lines at most. An old one that is longer may not grow | `make check` |
| 5 | No `NULL`, no `#define` for a number, no cast like `(Player*)` | `make check` |
| 6 | No warnings of the compiler | `make check-warnings` |
| 7 | Every pointer has a clear owner. A bot remembers a player or a creature by its GUID, never by its pointer | review |
| 8 | A comment with `//` in the code only for what the code does not say: why. No switched-off code | review |
| 9 | Real players notice nothing: not slower, not different | review and test |

```mermaid
flowchart LR
    change([Your change]) --> format["make format"] --> check["make check"] --> build[Build]
    build --> test["Test on a second server"] --> push([Push])
    push -. "the same check: a fault? Refused" .-> check
```

- **Install `clang-format` once,** it makes the layout. On Ubuntu:
  `sudo apt install -y pipx && pipx install clang-format==23.1.1`. On Windows:
  `python -m pip install clang-format==23.1.1`. You do not need it to install or play.
- **Before a push** the check runs by itself. Switch that on once: `git config core.hooksPath .githooks`.
- **The dungeons and raids** are left alone. They stay almost the same as in the original project, so its repairs still
  fit.
- **More:** [the rules with their reasons](.agents/docs/cpp-playerbots.md), [how we work](.agents/docs/workflow.md), and
  [what a good bot is](.agents/docs/design.md).

## Thanks

These bots are the work of many people, over many years. We only build on it.

- **[cmangos playerbots](https://github.com/cmangos/playerbots) did most of the work.** How our bots move, travel, do
  quests, fight, trade and live in the world comes from there.
  - **[mostlikely4r](https://github.com/mostlikely4r)** made half of all changes in that project. Without this work our
    bots would not be what they are. Thank you!
  - **[celguar](https://github.com/celguar)** made nearly a quarter of them, and an addon for the bots.
- **[mod-playerbots](https://github.com/mod-playerbots/mod-playerbots)** made the bots work with AzerothCore and Wrath of
  the Lich King: the raids and dungeons, the talents, the gear, and bots that play well right after the install. The
  [readme of that project](readme_old.md) is still here too.
  - **[ZhengPeiRu21](https://github.com/ZhengPeiRu21/mod-playerbots)** began it.
  - **[liyunfan1223](https://github.com/liyunfan1223)** made by far the most changes in that project. Thank you!
- **[ike3](https://github.com/ike3/mangosbot)** wrote the first playerbots. Everything began there.
- **[Macx-Lio](https://github.com/Macx-Lio/MultiBot)** made the add-on MultiBot, and
  [Wishmaster117](https://github.com/Wishmaster117) made it much larger.
- **[AzerothCore](https://github.com/azerothcore/azerothcore-wotlk)** made the world that the bots live in.

### The people who made them

Those with the most commits first.

**In [cmangos playerbots](https://github.com/cmangos/playerbots), with more than 20 commits:**
[mostlikely4r](https://github.com/mostlikely4r), [celguar](https://github.com/celguar),
[flekz-games](https://github.com/flekz-games), [ike3](https://github.com/ike3), ile,
[Velite12](https://github.com/Velite12), ConanHUN, [apock69](https://github.com/apock69), davidonete,
[Redbu11dev](https://github.com/Redbu11dev), [kadeshar](https://github.com/kadeshar),
[cyberium](https://github.com/cyberium), [Exxenoz](https://github.com/Exxenoz),
[icemansparks](https://github.com/icemansparks) and
[many others](https://github.com/cmangos/playerbots/graphs/contributors).

**In [mod-playerbots](https://github.com/mod-playerbots/mod-playerbots), with more than 20 commits:**
[liyunfan1223](https://github.com/liyunfan1223), [kadeshar](https://github.com/kadeshar),
[brighton-chi](https://github.com/brighton-chi), [avirar](https://github.com/avirar),
[Celandriel](https://github.com/Celandriel), [ZhengPeiRu21](https://github.com/ZhengPeiRu21),
[Bobblybook](https://github.com/Bobblybook), [noisiver](https://github.com/noisiver),
[fuzzdeveloper](https://github.com/fuzzdeveloper), [Wishmaster117](https://github.com/Wishmaster117),
[nl-saw](https://github.com/nl-saw), [atidot3](https://github.com/atidot3), [NoxMax](https://github.com/NoxMax),
[EricksOliveira](https://github.com/EricksOliveira), [ThePenguinMan96](https://github.com/ThePenguinMan96),
[Noscopezz](https://github.com/Noscopezz) and
[many others](https://github.com/mod-playerbots/mod-playerbots/graphs/contributors).

## Architecture overview

What is where, and what it is for. More, for developers: [the map of the code](.agents/docs/architecture.md).

```text
src/
├─ bootstrap/                   BORN. Makes a bot and brings it into the world
│  ├─ generator/                gives it a name and a face, then talents, spells, gear and food for its level
│  └─ login/                    logs bots in and out, and keeps the bots of one player together
│
├─ heartbeat/                   ALIVE. Each update of the server is one beat: "bot, it is your turn"
│  └─ population/               keeps the world filled: how many bots, of which level, and where
│
├─ bot/                         THINKS. What a bot does with its turn
│  │
│  ├─ base/                     the machine. It knows nothing about the game, it only knows how to choose
│  │  ├─ engine/                asks all triggers "is it time?", and runs the most important action
│  │  ├─ strategy/              a set of rules that you switch on or off: "when this, do that"
│  │  ├─ trigger/               WHEN: "my health is low"
│  │  ├─ action/                WHAT: "eat something"
│  │  ├─ value/                 a FACT, remembered for a moment: "my health is 30%"
│  │  ├─ context/               the phone book: finds the code that belongs to the name "eat"
│  │  └─ sense/                 eyes and ears: who is near, how far, am I behind it
│  │
│  ├─ behaviour/                what EVERY bot can do
│  │  ├─ movement/              how to get somewhere, never why
│  │  │  ├─ follow/             follow a player, stay, guard, stand in formation
│  │  │  ├─ path/               find a way, jump, swim, fly, flee, get unstuck
│  │  │  └─ travel/             long journeys: mounts, flight masters, ships, portals
│  │  ├─ combat/                everything about a fight
│  │  │  ├─ target/             whom to attack, whom to leave alone
│  │  │  ├─ attack/             pull, wait for the tank, attack or stay passive
│  │  │  ├─ spell/              heal, buff, cure, and which spells to skip
│  │  │  ├─ survival/           eat, drink, use potions, die and come back
│  │  │  ├─ pet/                tame a pet and give it orders
│  │  │  └─ pvp/                duels, arenas, enemy players
│  │  ├─ item/                  everything about things
│  │  │  ├─ inventory/          what is in the bags, and what is it worth to me
│  │  │  ├─ equipment/          wear what is better, glyphs, poisons and oils
│  │  │  ├─ loot/               take what lies there, roll for it, open locks
│  │  │  └─ trade/              vendors, repairs, mail, bank and auction house
│  │  ├─ activity/              what a bot does with its day
│  │  │  ├─ rpg/                chooses: quests, fight, explore, fish, rest at an inn
│  │  │  ├─ quest/              accept it, do it, hand it in
│  │  │  └─ profession/         learn, gather, craft, fish
│  │  ├─ social/                other people
│  │  │  ├─ order/              the commands of a player, and who may give them
│  │  │  ├─ chat/               talk, greet, emotes, and the AI chat when you switch it on
│  │  │  ├─ group/              invite, join, leave, dungeon finder
│  │  │  └─ guild/              guilds of bots, their bank and their work
│  │  └─ debug/                 look inside a bot: what does it think now
│  │
│  ├─ class/                    what only YOUR CLASS can do
│  │  ├─ deathknight/           diseases, runes and its ghoul
│  │  │  └─ strategy/           blood (tank), frost, unholy
│  │  ├─ druid/                 changes its body: bear, cat, owl, tree
│  │  │  └─ strategy/           balance, bear (tank), cat, restoration (healer)
│  │  ├─ hunter/                shoots, sets traps and has a pet
│  │  │  └─ strategy/           beast mastery, marksmanship, survival
│  │  ├─ mage/                  spells from far away, food and water for the group
│  │  │  └─ strategy/           arcane, fire, frostfire, frost
│  │  ├─ paladin/               blessings, shared out between all paladins of the group
│  │  │  └─ strategy/           holy (healer), protection (tank), retribution
│  │  ├─ priest/                shields, heals and shadow
│  │  │  └─ strategy/           discipline (healer), holy (healer), shadow
│  │  ├─ rogue/                 hides, saves combo points, uses poisons
│  │  │  └─ strategy/           assassination, combat, subtlety
│  │  ├─ shaman/                totems and shocks
│  │  │  └─ strategy/           elemental, enhancement, restoration (healer)
│  │  ├─ warlock/               curses and a demon
│  │  │  └─ strategy/           affliction, demonology, destruction
│  │  └─ warrior/               stances and rage
│  │     └─ strategy/           arms, fury, protection (tank)
│  │
│  └─ instance/                 what only counts in ONE PLACE
│     ├─ battleground/          flags, bases and towers
│     ├─ dungeon/               one folder for each dungeon: what is special about its bosses
│     │  ├─ ahnkahet/           Ahn'kahet: The Old Kingdom
│     │  ├─ auchenaicrypts/     Auchenai Crypts
│     │  ├─ azjolnerub/         Azjol-Nerub
│     │  ├─ cullingofstratholme/  The Culling of Stratholme
│     │  ├─ draktharonkeep/     Drak'Tharon Keep
│     │  ├─ forgeofsouls/       The Forge of Souls
│     │  ├─ gundrak/            Gundrak
│     │  ├─ hallsoflightning/   Halls of Lightning
│     │  ├─ hallsofstone/       Halls of Stone
│     │  ├─ hellfireramparts/   Hellfire Ramparts
│     │  ├─ magistersterrace/   Magisters' Terrace
│     │  ├─ maraudon/           Maraudon
│     │  ├─ mechanar/           The Mechanar
│     │  ├─ nexus/              The Nexus
│     │  ├─ oculus/             The Oculus
│     │  ├─ pitofsaron/         Pit of Saron
│     │  ├─ sethekkhalls/       Sethekk Halls
│     │  ├─ trialofthechampion/ Trial of the Champion
│     │  ├─ underbog/           The Underbog
│     │  ├─ utgardekeep/        Utgarde Keep
│     │  ├─ utgardepinnacle/    Utgarde Pinnacle
│     │  └─ violethold/         The Violet Hold
│     └─ raid/                  one folder for each raid. action/: one file per boss, util/: its helpers
│        ├─ blacktemple/        Black Temple
│        ├─ blackwinglair/      Blackwing Lair
│        ├─ eyeofeternity/      The Eye of Eternity
│        ├─ gruulslair/         Gruul's Lair
│        ├─ hyjalsummit/        Hyjal Summit
│        │  └─ util/
│        ├─ icecrowncitadel/    Icecrown Citadel
│        │  └─ action/
│        ├─ karazhan/           Karazhan
│        ├─ magtheridonslair/   Magtheridon's Lair
│        │  └─ util/
│        ├─ moltencore/         Molten Core
│        ├─ naxxramas/          Naxxramas
│        │  └─ action/
│        ├─ obsidiansanctum/    The Obsidian Sanctum
│        ├─ onyxiaslair/        Onyxia's Lair
│        ├─ rubysanctum/        The Ruby Sanctum
│        │  └─ action/
│        ├─ ruinsofahnqiraj/    Ruins of Ahn'Qiraj
│        ├─ serpentshrinecavern/  Serpentshrine Cavern
│        │  └─ util/
│        ├─ sunwellplateau/     Sunwell Plateau
│        │  ├─ action/
│        │  └─ util/
│        ├─ tempestkeep/        Tempest Keep
│        │  └─ util/
│        ├─ templeofahnqiraj/   Temple of Ahn'Qiraj
│        │  └─ util/
│        ├─ ulduar/             Ulduar
│        │  └─ util/
│        ├─ vaultofarchavon/    Vault of Archavon
│        ├─ zulaman/            Zul'Aman
│        └─ zulgurub/           Zul'Gurub
│
├─ command/                     the .playerbots commands of a player or an administrator
├─ hook/                        the door to AzerothCore: here the server calls us
├─ config/                      reads playerbots.conf, at the start and on a reload
├─ repository/                  reads from the database and writes to it
└─ common/                      small tools that everybody uses
```
