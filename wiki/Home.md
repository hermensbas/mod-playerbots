# Playerbots

Bots that play World of Warcraft with you: they fill the world, quest, trade, fight in battlegrounds, and go into dungeons and raids with you.

What are they, and what are they not? [The idea behind the bots](https://github.com/hermensbas/mod-playerbots#the-idea-behind-the-bots).

Where do they come from? How they move, fight, do quests and look after their things follows the cmangos playerbots. The scripted raids and dungeons, the balance of the levels and the weights of what they do follow the original mod-playerbots: bots that work right after the install. [The complete list](https://github.com/hermensbas/mod-playerbots#where-our-bots-come-from).

```mermaid
flowchart LR
    you([You]) -- "whisper or party chat" --> mine["Your bot"] --> does["follows you, fights, heals, trades"]
```

```mermaid
flowchart LR
    world(["A bot of the world"]) --> need{"Does it need something?"}
    need -- yes --> errand["sells, repairs, learns, takes its mail"]
    need -- no --> draw["draws what to do: a quest, a city, a fight, herbs, fishing, a flight"]
    errand --> need
    draw --> need
```

**Choose what fits you:**

| | |
|---|---|
| [**I want to play**](#i-want-to-play) | Get bots, tell them what to do, and go into a dungeon or raid |
| [**I have a server**](#i-have-a-server) | Install it, choose the number of bots, and change the settings |
| [**Advanced**](#advanced) | Repair the ways of the bots, measure, or change the code |

## I want to play

| Page | |
|---|---|
| [Commands](Playerbot-Commands.md) | How you get bots, what you can tell them, and macros to copy. Begin with the quick start |
| [All strategies](Playerbot-Strategies.md) | How a bot behaves, and how you change it |
| [Raids and dungeons](Playerbot-Raid-Strategy-Guide.md) | Which ones you can finish, what bots do in each fight, and what you do |
| [Addons](Playerbot-Addons.md) | Buttons in place of commands: MultiBot comes with the bots |

## I have a server

**The easy way, on Linux:** the [README of the module](https://github.com/hermensbas/mod-playerbots#readme). A few `make` commands, and you are done.

**By hand, or on Windows:** do these pages in this order. Each one ends with a link to the next.

| | Page | What you have after it |
|---|---|---|
| **1** | [Server and maps](install-guide-core-map-generation.md) | A compiled server, with the bots in it |
| **2** | [Database](installation-database-and-config.md) | A database that is fast enough |
| **3** | [Playerbots and settings](install-mod-playerbots-and-config-settings.md) | A server that runs, with bots |
| **4** | [Speed](install-mod-playerbots-performance-and-config.md) | The right number of bots for your computer |
| **5** | [Auction house](playerbots-ah-config.md) | Prices and amounts as you want them |

**When it runs:**

| Page | |
|---|---|
| [Settings](Playerbot-Configuration.md) | "I want ..." and the setting for it |
| The settings in detail | [Server](Playerbot-Settings-Server.md) · [levels and builds](Playerbot-Settings-Levels-and-Builds.md) · [auction house](playerbots-ah-config.md) · [engine](Playerbot-Settings-Engine.md) |
| [The settings of the core for speed](core-performance-config.md) | Threads, memory, network and database in `worldserver.conf`: what they do, and when it helps to change them |
| [Something does not work](Troubleshooting.md) | What you see, why, and what to do |
| [Queries](Playerbot-Queries.md) | For the database |

<details>
<summary>Update by hand</summary>

Always the core **and** the module, together:

```bash
cd ~/azerothcore && git pull
cd modules/mod-playerbots && git pull
cd ../..
export CTOOLS_BUILD=all        # also the tools for the maps
./acore.sh compiler build
```

Then look for new settings in `playerbots.conf.dist`. Make a [backup](installation-database-and-config.md#backups) first.
</details>

## Advanced

You do not need these pages to play or to have a server.

| Page | For |
|---|---|
| [The travel nodes](playerbots-travelnode-system.md) | Game masters: how bots find their way on long journeys, and how to help them to a place that they cannot reach |
| [Measure and find mistakes](advanced-measure-and-debug.md) | Everybody who wants to know what bots do, why the server is slow, or where it crashed |
| [Where the time of the server goes](performance_analyzed.md) | Everybody who wants to know what costs time, and what could be faster |
| [Queries for developers](advanced-queries.md) | What the bots do, and how to find things in the world |
| [How the code works](../.agents/docs/architecture.md) | Developers and their AI agents: where everything is, and [what a good bot is](../.agents/docs/design.md) |
| [Our code standard](Code-Standard.md) | Everybody who changes the code: the rules, and `make check` tests most of them |
