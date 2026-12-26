# Changes in this branch

This file describes what is different in this branch, compared with mod-playerbots `master`:

- [Core](#core): what this branch needs from the core.
- [Map data](#map-data): bots find better paths with map data that you extract yourself.
- [GM commands](#gm-commands), [bot behaviour](#bot-behaviour), [fights](#fights),
  [fights against players](#fights-against-players), [battlegrounds](#battlegrounds), [what is removed](#removed),
  [bot strategy](#bot-strategy),
  [debug commands](#debug-commands-for-a-bot) and [configuration](#configuration): what is added or changed. All other
  commands work as in upstream mod-playerbots.

Two changes of mod-playerbots `test-staging` are in this branch already, because it builds on them: #2951
(keep cross-zone quests) and #2794 (leave quest loot to the player).

This branch works only with the core branch `master` (AzerothCore of 2026-12-23 or later) of
`hermensbas/azerothcore-wotlk`.

## Core

The path search of the bots is in this module (`src/Mgr/Move/BotPathGenerator`). The core branch differs
from AzerothCore in two things only:

| What | Where | Why |
|---|---|---|
| The script hook `WorldObjectScript::CanCalculatePath` | `src/server/game` | The module gives the core the path of a bot. Without the hook the module does not compile. |
| Fixes in the mmap generator | `src/tools/mmaps_generator` | Better map data, see [Map data](#map-data). The server itself does not need them. |

All differences between the core branch and AzerothCore:
<https://github.com/azerothcore/azerothcore-wotlk/compare/master...hermensbas:azerothcore-wotlk:master>

The core has no build flag and no settings for this module. So add these yourself:

- In `worldserver.conf`, for the bot log file. Without these two lines only errors of the bots are logged:

  ```
  Appender.Playerbots=2,5,0,Playerbots.log,w
  Logger.playerbots=5,Console Playerbots
  ```

- With Docker, in `docker-compose.override.yml` under the worldserver service, next to the other database
  settings:

  ```
  AC_PLAYERBOTS_DATABASE_INFO: "ac-database;3306;root;${DOCKER_DB_ROOT_PASSWORD:-password};acore_playerbots"
  ```

## Map data

Bots find their way with the navigation data in the `mmaps` folder. The server loads the ready-made mmaps
of AzerothCore, and bots work with them. The core branch also has an improved mmap generator. With its
mmaps, bots get stuck less often, for example on spiral ramps and in places where the ready-made mmaps have
holes.

So the extraction is not required, but we advise it: generate the mmaps once, and again after some updates
(see [After an update](#after-an-update)).

### What you need

| You have | You must do | Game client needed |
|---|---|---|
| `dbc`, `maps` and `vmaps` of a working AzerothCore server | Step 3 only | No |
| Nothing yet | Steps 1, 2 and 3 | Yes |

The folders `dbc`, `maps` and `vmaps` are the same as for AzerothCore. Only `mmaps` is different.

### Game client files

For steps 1 and 2 you need the `Data` folder of a World of Warcraft 3.3.5a client (build 12340). The tools
read these files:

| Where | Files |
|---|---|
| `Data` | `common.MPQ`, `common-2.MPQ`, `expansion.MPQ`, `lichking.MPQ`, `patch.MPQ`, `patch-2.MPQ`, `patch-3.MPQ` |
| `Data/<language>`, for example `Data/enUS` | `locale-enUS.MPQ`, `expansion-locale-enUS.MPQ`, `lichking-locale-enUS.MPQ`, `patch-enUS.MPQ`, `patch-enUS-2.MPQ`, `patch-enUS-3.MPQ` |

Copy the whole `Data` folder to the server: about 17 GB. The tools only read it.

### Build the tools

Build the core with the tools. Without this option the tools are not built:

- CMake: `-DTOOLS_BUILD=all`
- `acore.sh`: set `CTOOLS_BUILD=all` before `compiler configure`

After `make install` the folder with `worldserver` also holds `map_extractor`, `vmap4_extractor`,
`vmap4_assembler`, `mmaps_generator` and `mmaps-config.yaml`. The mmap settings are in `mmaps-config.yaml`.
Do not change them: the bot movement was tested with these settings.

### The three steps

| Step | Tool | Makes | Needs |
|---|---|---|---|
| 1 | `map_extractor` | `dbc`, `maps`, `Cameras` | The game client files |
| 2 | `vmap4_extractor`, then `vmap4_assembler` | `vmaps` | The game client files |
| 3 | `mmaps_generator` | `mmaps` | `maps` and `vmaps` |

Stop the server before you start. You can run the steps with the script or by hand. The result is the same.

### Option 1: with the script

For Linux. The script `extract_ac_client_data.sh` is in the root of this module.

1. Open the script and set the paths at the top:

   | Setting | Value |
   |---|---|
   | `WOW_CLIENT_DATA` | The folder that holds the `.MPQ` files, or the folder that holds `Data` |
   | `TOOLS_DIR` | The folder with the tools from the build |
   | `SERVER_DATA_DIR` | Where the data goes: the `DataDir` of `worldserver.conf`. Default: the same as `TOOLS_DIR` |

2. Choose the steps. To run only step 3, set the first two to `false`:

   | Setting | Step |
   |---|---|
   | `EXTRACT_DBC_AND_MAPS` | 1 |
   | `EXTRACT_VMAPS` | 2 |
   | `EXTRACT_MMAPS` | 3 |

3. Run the script:

   ```
   ./extract_ac_client_data.sh
   ```

Each step deletes its own output folders first. The script asks for the `sudo` password once, in step 3.
To use fewer processor cores, set `MMAP_THREADS` in the script.

### Option 2: without the script

For Windows, or when you want to run the tools yourself. On Windows the tools end with `.exe`.

All commands run in the data folder: the `DataDir` of `worldserver.conf`. In a default install that is
the folder with `worldserver` and the tools. If your tools are in another folder, put that folder before
each command.

1. Make the client files available in the data folder under the name `Data`. Skip this when you only run
   step 3.

   | System | Command |
   |---|---|
   | Linux | `ln -s /path/to/client/Data Data` |
   | Windows, as administrator | `mklink /D Data "C:\path\to\client\Data"` |

2. Step 1. Delete the folders `dbc`, `maps` and `Cameras` if they exist. Then:

   ```
   map_extractor -e 7 -f 0
   ```

3. Step 2. Delete the folders `Buildings` and `vmaps` if they exist. Then make an empty `vmaps` folder and
   run both tools:

   ```
   vmap4_extractor -l -d ./Data
   vmap4_assembler Buildings vmaps
   ```

   Delete the `Buildings` folder when both are done. It is only a work folder.

4. Step 3. Delete the folder `mmaps` if it exists, and make an empty one. The folders `maps` and `vmaps`
   must be there. Then:

   ```
   mmaps_generator --config mmaps-config.yaml --threads 8
   ```

   Set `--threads` to the number of processor cores that you want to use.

5. Delete the `Data` link from point 1. Do not delete the client files.

### Time, memory and disk space

- Step 3 takes most of the time. Each thread needs 1 to 2 GB of memory, so use fewer threads on a machine
  with little memory.
- On a server with 24 cores all three steps take about 9 minutes, of which step 3 takes 8. With fewer
  cores step 3 takes longer in proportion.
- The result is about 5.5 GB: `maps` 0.5 GB, `vmaps` 1.3 GB, `mmaps` 3.4 GB.

### Check the result

- The `mmaps` folder holds about 3,800 `.mmtile` files.
- `worldserver.conf` has `MoveMaps.Enable = 1` and `PreloadAllNonInstancedMapGrids = 1`.
- After the server start, `Errors.log` has no line with `MMAP:loadMap`.

### After an update

Run step 3 again when an update of the core branch changes the generator. To see that, compare the old and
the new commit:

```
git diff --stat <old commit> <new commit> -- src/tools/mmaps_generator
```

No output means that you do not need a new extraction. Steps 1 and 2 are only needed again when AzerothCore
itself changes its map or vmap format.

The generator skips each tile that exists already with the same settings. So delete the `mmaps` folder
before you run it again. The script does this for you; by hand it is point 4 of option 2.

The server cannot tell the ready-made mmaps from generated ones: both have version 20. To see which ones
you have, look at the dates of the files in the `mmaps` folder.

Mmaps that an older generator of this branch made must be generated again. In those, steep ground has
only its own flag, and the core now reads that as ground where nobody can walk.

### Problems

| What you see | Cause | What to do |
|---|---|---|
| `map_extractor: No such file or directory` | The tools are not built | Build with `TOOLS_BUILD=all` |
| `no .mpq files in ...` (script) | `WOW_CLIENT_DATA` is wrong | Set it to the folder with the `.MPQ` files |
| A tool finds no MPQ archive (by hand) | No `Data` folder or link in the data folder | Do point 1 of option 2 |
| `Errors.log`: `was built with generator v.., expected v20` | The mmaps are from an older generator | Run step 3 |
| Bots stand still or do not travel | No mmaps, or refused ones | Check the three points above |
| Step 3 stops, the system is out of memory | Too many threads | Lower `MMAP_THREADS` |

## GM commands

| Command | Where | What it does |
|---|---|---|
| `.playerbots debug zone showpath=node` | In game | Shows a tall light on each travel node in your current zone, for 60 seconds. |
| `.playerbots debug zone showpath=link` | In game | Shows the walking links between those nodes, as an effect on the ground every 10 yards. At most 500 markers, on the links nearest to you first. |
| `.playerbots debug zone showpath=all` | In game | Shows the nodes and the links. |
| `.playerbots travel addnode [name]` | In game | Adds a travel node where you stand, in memory, and links it to the nodes around it. Bots use it at once. Without a name, the node gets the name of the area. |
| `.playerbots travel remnode` | In game | Removes the nearest travel node within 50 yards, in memory. Nodes that were connected through it get links to each other. Bots stop using it at once. A node of a flight, ship, lift or portal stays. |
| `.playerbots travel savenode` | In game or console | Writes the nodes that you added or removed to the database. |
| `.playerbots travel generatenode` | In game or console | At the next server start, adds the nodes that are missing and makes all walking links new. All nodes stay, also the ones that you added. |
| `.playerbots ah stats` | In game or console | Shows how many auctions of bots and of players there are, and what still comes, see [Auction house](#auction-house). |
| `.playerbots ah price <item>` | In game or console | Shows what bots ask and pay for an item. |
| `.playerbots ah update` | In game or console | The bots check the auction houses now, not at the next interval. |
| `.playerbots ah clear` | In game or console | Ends all auctions of bots without a bid. For new prices and amounts after a change of the configuration. |

### Travel nodes

One path search of the core covers about 300 yards. The search of the bots goes further, and they put searches
together, but a long trip can still end in front of a mountain or the sea. For such a trip there are travel nodes:

- A travel node is a place where bots want to go, or that they must pass to get somewhere.
- A link says that a bot can go from one node to another. The server has tested it.
- A route is a chain of links to a far place. The bot takes the fastest one, with the real time of each flight and ship.
  When walking all the way is faster than a flight or ship, it walks.

Bots try the direct way first. They use the nodes when that way does not arrive.

The nodes come from SQL files. They hold the result of a full generation (see below) of 2026-12-25 with the stock map
data of AzerothCore: 4,722 nodes with 21,251 links. It started from the node set of cmangos for WotLK, plus the
innkeepers, flight masters and spirit healers of this world database that were missing. A simulated bot walked every
link: 92% to 98% arrive. The pictures in `travelnodes/` show the nodes and walking links of each zone.
The tool in `travelnodes/tool` draws them, also for the nodes of your own database, see its
[README](travelnodes/tool/README.md).

The database updater loads these files by itself at the next server start, and replaces all nodes and links. **Did you
add nodes yourself with `travel savenode`? They are gone after this update: add them again.**

### Travel node generation

Generation does not run while the server runs, because it uses and changes the navmesh of each map. It runs at the
server start, before any map runs, and saves the result to the database.

**Missing links** come by themselves: when a node has no links yet, for example after you add and save one, the next
server start makes them. It changes only the links of that node. Without such a node the server does nothing.

**A full generation** runs only when you ask for it with `.playerbots travel generatenode`. The command stores a
request in the playerbots database for the next server start. That start does these steps:

1. It removes the walking links. All nodes stay, also the ones that you added. The links of flights, portals, ships and
   lifts stay too.
2. It looks up the places in the game data: innkeepers, flight masters, spirit healers, world bosses, some dungeon
   bosses, start places, portals, dungeon entrances, ships, lifts and the centre of each area. 32 fixed places in the
   code, for example in caves, count too. A place without a node within 5 yards gets one, unless there is a node with
   the same name near it (within 100 yards; for the centre of an area: on the same map).
3. It makes the walking links. From each node it looks for a path to every node within 2000 yards, with the same path
   search and navmesh that the bots use. Only a path that arrives becomes a link.
4. It removes links that add nothing, and new groups of fewer than 5 nodes without a flight master. An old walking link
   comes back when there is no other way without a flight between its two nodes. So no connection is lost.
5. It calculates the cost of each link from the distance, the swimming and the levels of the creatures on the way. Then
   it adds the flights from the taxi data of the game.
6. It saves the nodes and links to the database.

With empty tables, it makes all nodes. The server never does that by itself; it only writes an error to the log.

You normally do not need a full generation, because the SQL files have the nodes and links. It is useful after a change
of the map data or the world database. The server start waits until it is done: about 18 minutes on the test server.
After the line `Saved` in the log, the server still writes to the database for half a minute. Make a backup of the three
tables first:

```bash
mysqldump --set-gtid-purged=OFF -u <user> -p acore_playerbots playerbots_travelnode playerbots_travelnode_link \
  playerbots_travelnode_path > travelnodes_backup.sql
```

Without `--set-gtid-purged=OFF`, the same MySQL server can refuse to load the backup. To put it back, stop the server
and use `mysql -u <user> -p acore_playerbots < travelnodes_backup.sql`.

### Add a node for guidance

Use a manual node where bots must take a certain way, for example at a junction in a cave:

1. Stand on the ground at the junction, with flying off, and use `.playerbots travel addnode <name>`. The server pauses
   for a moment while it looks for the links.
2. Check the node and its links with `.playerbots debug zone showpath=all`.
3. Test it. Whisper `nc +debug move` to a bot, and it tells for each step whether it uses a node route. A bot only uses
   nodes when it cannot walk directly to its target.
4. Good? Use `.playerbots travel savenode`. Not good? Use `.playerbots travel remnode`, or restart without saving.

The links for the test are quick ones. After `travel savenode`, the next server start makes the final links, which also
keep away from mob camps. All other links stay as they are. You do not need `generatenode` for this. The changes apply
to all bots.

A full generation adds a place of the game data again, for example an innkeeper, when you removed its node.

## Bot behaviour

| What | How it works now |
|---|---|
| Flying | A bot with a flying mount flies to a destination more than 150 yards away, where flying is allowed. It lands to fight, to talk and to use things (from cmangos). It also flies to a near place that it cannot reach on foot. It flies around a no-fly zone such as Dalaran. |
| Home | After a random teleport, the home of the bot is the closest inn (from cmangos). |
| Creatures on the way | A bot walks around hostile creatures also when its way begins or ends near them (from cmangos). It attacks a creature that is about to attack it, instead of walking past, also when that creature is up to 28 yards higher or lower (from cmangos). |
| A creature that is far too strong | With more than 150 yards to go, a bot does not stop to fight a creature that is 6 or more levels higher. It runs on (from cmangos). |
| A creature that the bot cannot reach | The bot drops it as target after one minute, and leaves it alone for 5 minutes (from cmangos). It does the same when the two stand in a fight and cannot reach each other. |
| A creature that cannot die | A script keeps some creatures alive at 1 health, like the servants in the Blasted Lands. A bot does not fight them any longer than that. |
| Quest items | A bot uses an item only on a creature or object that the quest of that item still needs, and not again on the same one for 20 seconds (from cmangos). It also looks in the scripts and conditions of the database for the creature that the item works on. A key that it collected opens the cage of a prisoner. |
| Quests on another continent | A bot can choose a quest on another continent and travels there by ship, zeppelin, tram or portal (from cmangos). Quests nearby come first. Outland is for level 58 and higher, Northrend for level 68 and higher. |
| Objects under water | A bot swims down to an object on the sea floor, also into a sunken ship. From land it swims to the place above the object first. |
| A quest that a bot cannot do | After two deaths without experience in between, a bot leaves the quest alone for an hour. When it finds no path twice in a short time, it leaves the quest alone for 15 minutes. The bots also share what they learn: when a quest was given up five times and no bot handed it in, 9 of 10 bots skip it until the server restarts. |
| A dead bot | It runs to its corpse, or revives at the graveyard when enemies are near the corpse. On a trip, that is the graveyard near its goal (from cmangos). After two deaths in a row it revives at another place. When it is still dead after `MinRandomBotReviveTime` to `MaxRandomBotReviveTime`, the manager revives it at a random place. Before, the time was often already over at the moment of the death. |
| Quest markers | A bot also uses the markers for the materials of a quest and for a place to explore. It gets the materials first. In a place to explore, it reports the area trigger, as the client of a player does. When nobody knows which creature or object belongs to a marker, the bot goes to a creature in the marked area. |
| Other quest steps | At the quest place, a bot buys an item that a vendor sells there, casts a spell that the quest wants on a creature (Gift of the Naaru, the Garments quests of the priest), and talks to a creature when that counts for the quest, or when the creature has an item for it. It also uses the objects that only this quest needs, such as an altar or a signal fire. |
| Quest givers nearby | A bot with at least 5 free places in its quest log also goes to quest givers within 400 yards (10 more for each level), and not only when it has no quest left (from cmangos). It does so only for 3 or more quests in one place, because the way for a single quest costs more than it brings. |
| Escorts and vehicles | Bots do not take a quest where they must escort a creature or drive a vehicle. |
| Items on a corpse | When a quest item works only on a dead creature, the bot kills the creature first. |
| Clicks on creatures | A bot clicks on a creature when that counts for its quest (from cmangos). |
| Jumping down | A bot jumps down up to 40 yards when the way on foot is much longer or does not exist, and when at least 30% of its health is left after the fall. It does so on a trip, to an enemy outside dungeons, and to follow a player (from cmangos). |
| Looking around | On its way, a bot looks for enemies every 20 yards, also on a mount. A bot that searches in the water swims around. |
| Places without a way | When two bots cannot reach a place, the others leave it alone. 1 of 10 still tries. |
| Standing still | A bot that repeats the same move for 30 seconds without getting anywhere gives up its trip or its target (from cmangos). |
| No way out | When four trips in a row find no path from the same place, the bot stands in a tower or on a ledge. It uses its hearthstone, or goes to the graveyard when that is not ready. |
| Flights | A bot takes a flight only at the flight master where it stands, to a place that this flight master offers. |
| Platforms without a navmesh | At Malygos, at the Lich King and on the gunships of Icecrown Citadel, bots walk in a straight line to a point that they see. |
| Ships, trams and lifts | A bot does not become a passenger of a ship, tram or lift that comes in below it. Only the bots of a player ride along, and bots in an instance. |

## Fights

These rules are for a bot without a group, unless the table says otherwise. Most of them come from cmangos.

| What | How it works now |
|---|---|
| Tanks | A tank starts the fight from a distance, with a shot, a taunt or a spell, and waits for the enemy where it stands. |
| Low health | Each class uses its own ways to survive: a stun, a fear, a defensive cooldown, an escape such as Vanish, or a heal for itself. |
| Potions | A bot drinks a healing potion when its health is critical, before its other emergency actions. One potion for each fight. This is also for bots in a group. |
| Bandages | At low health a bot uses a bandage when nothing hits it, for example while its pet or the tank has the enemy (from cmangos). Healers do this only without mana, and the tank of a dungeon never. |
| A second enemy | A mage (Polymorph), priest (Shackle Undead), druid (Hibernate), warlock (Banish) or Survival hunter (Wyvern Sting) takes it out of the fight, and attacks the first one. |
| Controlled enemies | An enemy under Polymorph, Shackle Undead, Sap, Hibernate, Freezing Trap, Gouge, Repentance, Blind, Hex or Scatter Shot is left alone until the others are dead, and so is a feared one (from cmangos). This is also for bots in a group. When a player is the master, the bot leaves a controlled enemy alone all the time, and does attack a feared one. |
| Life Tap | A warlock uses it only in a fight, and only when its mana is nearly gone. The same in a battleground. In a group it works as before. |
| Vanish | A rogue leaves the fight after it. |
| Sacrifice | The Voidwalker gives its warlock a shield at low health. |
| Anti-Magic Shell | A death knight uses it when its enemy casts a spell at it and Mind Freeze is not possible. This is also for bots in a group. |
| Distance | A caster runs away from an enemy that is slow, rooted or stunned and comes within 60% of the spell range, and from an enemy that fights somebody else within 40%. It goes to the place that is the farthest from all creatures, and never close to another one (from cmangos). An enemy at full speed would keep up, so there the bot stays. This is also for bots in a group; in dungeons it only takes a few steps from an enemy next to it. A hunter keeps this distance only to players. It steps back from a creature that is next to it and fights the pet, cannot move or is slow. |
| Interrupts | A bot interrupts only a spell that can be interrupted. A stun counts as an interrupt when the enemy is not immune to it. This is also for bots in a group. |
| Class spells | Many rules of the classes never worked, because of a wrong name or a missing part. They work now, for example Mind Freeze on a healer, Rune Strike, the freezing trap, Repentance, Shadowfiend and Water Shield. |

### Spells of a build that were never used

Bots knew these spells and talents, but no rule started them, or another rule always came first.

| Class | What it does now |
|---|---|
| Death knight | Chains of Ice on a player out of reach, or on a creature that runs for help. Strangulate on a caster when Mind Freeze is not possible. Blood Boil when the enemies have the diseases already. |
| Blood | Death Strike before Icy Touch, and Mark of Blood on the enemy at medium health. |
| Unholy | Scourge Strike as its main attack, with a two-handed weapon. Death and Decay only in a group or against two or more enemies. |
| Shaman | Water Shield in a fight only when the mana is needed. |
| Shaman, Restoration | Tidal Force and Nature's Swiftness for the heal of a member at critical health. |
| Paladin, Holy | Divine Favor for such a heal, and Aura Mastery at low health. It keeps one aura, before it changed it in every fight. |
| Rogue | Eviscerate when the enemy is almost dead, before the combo points went into Slice and Dice again and again. Expose Armor only for a group. Dismantle against a melee player that attacks it, or against an armed creature below medium health. |
| Warlock | Without a group, Health Funnel for a demon with low health that holds the enemies. Curse of the Elements only on an enemy that lives for another 15 seconds. Destruction uses it only in a group, and Curse of Agony otherwise. |
| Warrior, Arms | Mortal Strike whenever it is ready. |
| Mage, Fire | Scorch for its debuff only with the talent for it. Before, a low mage used its wand instead of Fireball. |
| Warrior, Fury | Heroic Fury against a root. |
| Warrior | Cleave only with rage to spare, so that the main attack does not wait for rage. |
| Warrior, Protection | Battle Shout below level 68 only when no stronger Blessing of Might is on it. Before, it shouted again and again. |
| Rogue, Subtlety | Has its own strategy now, before it fought like Assassination. Premeditation and then Ambush, or Cheap Shot from the front or against a player. Shadowstep to an enemy out of reach, Hemorrhage for combo points, Shadow Dance for more of Ambush. |
| Rogue | Preparation at low health when Evasion is not ready. |
| Priest | Fear Ward on itself without a group and in a battleground, otherwise on the tank (from cmangos). |
| Paladin, Holy and Shaman, Elemental and Restoration | Prefer a shield with a one-handed weapon. |
| Druid | A cat or bear leaves its form to heal another one with Regrowth, also outside of a fight. |

## Fights against players

These rules are for bots in battlegrounds and in the world. All come from cmangos.

| What | How it works now |
|---|---|
| Target | A bot stays on its enemy. A ranged bot fights the weakest enemy player in its range, a melee bot the nearest one. |
| Attackers | A player that attacks the bot or its group counts as an attacker, also outside battlegrounds. So the bot fights back at once, and uses its ways to survive. |
| Out of reach | A bot leaves an enemy alone that stands on a roof or a ledge without a way to it, unless it can shoot him from where it stands. |
| Slow and stun | A bot slows or stuns an enemy player that moves, casts or attacks it: Concussive Shot, Hammer of Justice, Repentance, Shockwave, Piercing Howl or Hamstring, Frost Shock, Death Coil, Shadowfury. |
| Too close | Hunter: Freezing Trap at its own feet. Priest: Psychic Scream. Warlock: Howl of Terror, and Fear at low health or against a melee class. Mage: Frost Nova, and Blink. After that the bot walks away. |
| Too far | A death knight pulls its enemy with Death Grip. |
| Melee enemies | A Balance or Restoration druid uses Entangling Roots. |
| Buffs of the enemy | Purge, Spellsteal and the like only for a buff that lasts at most two minutes, such as a shield or haste. |
| Without control | A stunned, feared or confused bot uses the spells that work in that moment, such as Divine Shield, Barkskin or Berserker Rage. A mage blinks out of a root or a stun. This is also for fights against creatures. |
| Rooted or slowed | A druid leaves its form, which ends every root and slow (from cmangos), and a warrior uses Heroic Fury against a root. Both do it only when they cannot reach their enemy. A rogue uses Cloak of Shadows as soon as harmful magic is on it (from cmangos). A paladin uses Hand of Freedom, but not against a stun, because it does not end that. |
| Healers | A warlock stops the spell of an enemy healer with Spell Lock or Death Coil. |
| Spells over time | An enemy player gets them, unless he is nearly dead. |
| Kidney Shot | A rogue stuns an enemy player with 4 or 5 combo points. |
| Trinket against stuns | A bot uses it only against a stun, fear or polymorph that lasts for 3 seconds or more. Before, it used the trinket at the start of a fight like one for damage. |
| Marks | Hunter's Mark in a battleground only on a flag carrier, a rogue or a druid, and Faerie Fire on a player only on a rogue or a druid. The time for it is better used for damage. |
| Spells of PvP builds | Shadow priest: Psychic Horror. Arcane mage: Slow. Death knight: Lichborne out of a fear, Hungering Cold against two or more attackers (Frost), Anti-Magic Zone when the group takes a lot of damage (Unholy). |
| PvP builds | About 15% of the bots, see [Configuration](#configuration). They join battlegrounds more often than the others. |

## Battlegrounds

| What | How it works now |
|---|---|
| Strategy | A bot that enters a battleground gets the strategy of that battleground, and loses it when it leaves. |
| Way to the next goal | A bot goes straight to its next goal. Before, it took a random path first. |
| Mount | A bot mounts before it starts to walk. |
| Loot | Bots do not loot in a battleground. |
| The own flag carrier | A druid uses Travel Form and a shaman Ghost Wolf, because nobody can ride with the flag. Without the flag it leaves that form (from cmangos). |
| The enemy flag carrier | In a fight, a bot prefers him among the enemies near it, now also in the Eye of the Storm. |
| Eye of the Storm | At most five bots go to the same tower, because the core does not count more for the speed of a capture. The others go to another tower, or hold one of their own. |
| Healers | A healer first heals a member at critical health, and dispels after that. A Restoration druid stays in Tree of Life. A priest that is a spirit after its death (Spirit of Redemption) heals, and does not drink potions. Others do not heal such a spirit. |
| Shadow priests | Dispel others only when they are rooted or cannot act, because healers do the rest. |
| Bots in each other | When two bots stand in each other and a player is near, one steps aside (from cmangos). |
| Arena teams | The captain does not teleport its team to itself. Everybody joins the queue from where they are (from cmangos, against crashes). |

## Cities

A bot can visit a city of its side. This is off by default: set `Playerbots.RpgStatusProbWeight.GoCity` to a number above 0, for example 10. To test it, whisper `rpg status go city` to a bot.

| What | How it works |
|---|---|
| Which city | Mostly the nearest one, sometimes one farther away (from cmangos). Shattrath from level 58, Dalaran from level 68. |
| How often | At most once an hour, for bots of level 6 and higher (from cmangos). |
| What it does there | It walks to a bank, a mailbox, an auctioneer and two others, such as a trainer or a battlemaster, and stays 15 to 60 seconds at each. A place that it cannot reach is skipped. |
| Looks busy | It talks to the NPC in front of it, and he answers (from cmangos). |
| Auction house | The visit is only for the look. The auctions come from the [auction house bot](#auction-house). |
| Mail | At the mailbox it takes the money and the items out of its letters, and puts on what is better than its gear (from cmangos). It never pays for a letter. A letter with an item stays when the bags are full. |

## Auction house

The random bots fill the auction houses, and buy from players. The auction house bot of cmangos is the base. It has its
own file, `playerbots-ah.conf`, with the amount and the price for each kind of item and each quality. It is on by default.
**Do not use it together with another auction house bot**, or there are twice the items.

| What | How it works |
|---|---|
| Sellers | Each auction has the name of a random bot of the right side, if possible with the level for the item. So a player sees hundreds of different sellers. |
| Where the items come from | They are new. No bot loses anything, and what a bot loots still goes to a vendor. |
| First feed | An empty auction house fills in a few minutes, with 50 auctions each second. After that, every 15 minutes new ones replace what was sold or has ended. |
| Which items | Only what somebody can really get: from loot, a profession, a quest or a vendor with a limited stock. Not what a vendor always has. |
| Prices | From the vendor price, the item level, the quality and how rarely the item drops. The demand for each kind of item changes every 5 days. No price is below what a vendor pays, or below the price of the materials. |
| Sold | The gold goes to the bot by mail, and it takes it out at a mailbox. An auction without a buyer just ends. |
| Bots that buy | They buy or bid on auctions of players with a fair price, after 10 minutes to 2 hours. When a price is too high, a bot may write a letter with the price that it would pay, at most one in 2 hours. |
| Both sides together | With `AllowTwoSide.Interaction.Auction = 1` there is only the neutral auction house, so only that one is filled. |

The auction house bot of cmangos keeps its history in the database and asks for it for every item. That stops the world
for a moment, so this one keeps nothing.

## Removed

The old travel system is gone, because the new RPG system (`Playerbots.RpgStatusProbWeight`) does its work. With it went
the strategies `travel`, `explore`, `map` and `map full`, and the parts of the chat commands that used it: `go travel`
and `quests travel`.

## Bot strategy

| Strategy | What it does |
|---|---|
| `survive` | The ways to survive with low health, see [Fights](#fights). It is on by default for a bot without a group. |
| `avoid mobs` | Marks the navmesh around hostile mobs, so that bots walk around them (from cmangos). It is on by default. To switch it off for a bot, whisper `nc -avoid mobs`. |

## Debug commands for a bot

Whisper these to your bot.

| Command | What it does |
|---|---|
| `nc +debug move` | The bot whispers one line for each movement step: the route type (node route, direct, partial), the move it sends, special legs such as `transport-teleport`, and failures such as `no-path` and `no-progress`. It also shows its RPG status and its target. `nc -debug move` switches it off. |

## Configuration

| Option | Default | What it does |
|---|---|---|
| `Playerbots.BotCheats` | `food,item,taxi,raid` | New: `item`. A bot that has no healing potion, mana potion or bandage left gets new ones for its level. |
| `Playerbots.RpgStatusProbWeight.GoCity` | `0` | New. How often a bot visits a city, see [Cities](#cities). |
| `Playerbots.RandomClassSpecProb.<class>.<build>` | about 15% PvP builds | Changed. Before, no bot had a PvP build. Such a bot also has resilience on its gear and a trinket against stuns. It counts for new bots and for bots that get new talents. Set the `pvp` lines to 0 for a server without them. |
| `Playerbots.AH.*` | see `playerbots-ah.conf.dist` | New, in an own file, see [Auction house](#auction-house). |
| `Playerbots.TransportTeleportType` | `1` | `0` or `1`: the bot waits at the dock until its ship or zeppelin is there, then teleports to the far dock (after 10 minutes it teleports anyway). `2`: the bot teleports to the far dock at once. Bots never go on board. Elevators are always crossed at once. |
