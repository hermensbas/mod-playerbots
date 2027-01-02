# Something does not work

Look in the list, or press `Ctrl+F` and search for the text that you see.

**First of all, always:**

1. Do the core **and** the module belong together? Always update both at the same time.
2. What does the log say? On Linux in the folder of `LogsDir`: `Errors.log`, `Server.log`, `Playerbots.log`.
3. Does it also happen with the default settings?

## Install

| What you see | Why | What to do |
|---|---|---|
| Hundreds of errors when you compile | You have the normal AzerothCore | Use [our core](install-guide-core-map-generation.md#step-2-download-the-source-code) |
| Errors after an update | Core and module do not fit | Update both, delete the `build` folder, compile again |
| `git pull` in `mod-playerbots` says "divergent branches", or finds conflicts in files that you never changed | We sometimes group our commits again. The files are the same, the history is another one | `make download` does it right by itself. By hand: `git merge --abort` if it is in the middle of it, then `git fetch` and `git reset --keep origin/master`. That keeps changes that you did not commit, or stops when they are in the way |
| Another module does not compile | It is made for a newer AzerothCore | Take an older version of that module |
| Windows: Visual Studio runs out of memory | Too much at the same time | *Tools > Options > Projects and Solutions > Build and Run*: 4 projects at once |
| Warnings about "unused parameter" | | Nothing. They are harmless |

## Start

| What you see | Why | What to do |
|---|---|---|
| `Unknown database 'acore_playerbots'` | The user may not make databases | [Step 1 of the database page](installation-database-and-config.md#step-1-make-the-user) |
| `Table '...' doesn't exist` | The updater is off | `Playerbots.Updates.EnableDatabases = 1` and `Updates.EnableDatabases = 7` |
| `Missing property Playerbots....` | Your `playerbots.conf` is older than the module | Harmless, the default counts. Copy the new lines if you want them |
| The server stops after "delete bots" | `DeleteRandomBotAccounts` is still 1 | Set it to 0 |
| The first start takes very long | 3000 characters are made | Wait. It is only this once |
| `was built with generator v...`, or `Failed to find map files for starting areas` | The maps do not fit the server | [Make them again](install-guide-core-map-generation.md#when-to-make-the-mmaps-again) |

## Settings

| What you see | Why | What to do |
|---|---|---|
| A change does nothing | You changed the file with `.dist` | Change `playerbots.conf` in `etc/modules` |
| Still nothing | The server did not read it | Type `.playerbots rndbot reload`. Some settings need a restart |
| Settings from an old file, or from another playerbots, do nothing | Their names are different. All of ours begin with `Playerbots.`, also those of the auction house | Copy `playerbots.conf.dist` again, and put your own numbers in it |
| `.playerbots` is an unknown command | The module is not in the server | Put it in `modules/mod-playerbots`, and compile again |

## In the game

| What you see | Why | What to do |
|---|---|---|
| "Cannot connect", or you do not get into the world | The address of the realm is wrong | [Set it](Playerbot-Queries.md#the-address-and-the-name-of-the-server) |
| No bots | They are off, or still log in | `Playerbots.Enabled = 1`, `RandomBotAutologin = 1`. Wait 5 minutes |
| Only a few bots | Your number is low | `MinRandomBots` and `MaxRandomBots` |
| Bots stand still | No mmaps | [Check them](install-guide-core-map-generation.md#step-4-get-the-maps). `MoveMaps.Enable = 1` |
| Bots far away stand still, or do little | They are paused, that is normal | [How many bots think](install-mod-playerbots-performance-and-config.md#4-how-many-bots-think) |
| Bots cast no spells | The `dbc` files are not English | Use the files in enUS. Your own game can have any language |
| A bot does not listen | It has another master, or a filter | Whisper `follow`. Then `reset botAI` |
| A bot is stuck | | Whisper `summon` |
| Your bots react late | The server is too slow for more: look at **Mean** in `.server info` | [Speed](install-mod-playerbots-performance-and-config.md). A lower `ReactDelay` does not help |
| A bot is suddenly gone | It had nothing to do, and went to another place. That happens after 30 to 40 minutes at the earliest, and never next to a player | Nothing. Bots in your group stay |
| The levels of the bots do not follow the brackets | They change slowly: a few bots at a time, and not next to a player or in the group of one | Wait an hour |
| Many bots do not reach the same place | A travel node is missing there | [Add one](playerbots-travelnode-system.md#bots-cannot-reach-a-place) |
| A bot does not want to join | Its level or your equipment | `GroupInvitationPermission = 2`, `GearScoreCheck = 0` |
| Bots do not talk | The chat is off by default | [The five lines](install-mod-playerbots-and-config-settings.md#step-3-playerbotsconf) |
| Bots talk too much | | Set those lines to 0 |
| The auction house is empty | It needs a few minutes, or it is off | `.playerbots ah stats` |
| Everything is in the auction house twice | Two auction house bots | Remove `mod-ah-bot` |

## Slow, or a crash

**Slow:** see [a fast server](install-mod-playerbots-performance-and-config.md). The short answer: fewer bots.

**A crash:** we can only repair it when we know where it happened.

- **Linux:** start the server like this, and wait for the next crash:

  ```bash
  cd ~/azerothcore/env/dist/bin
  gdb -ex run -ex "thread apply all bt" -ex quit --batch ./worldserver > crash.txt 2>&1
  ```

- **Windows:** there is a file in the folder `Crashes` next to `worldserver.exe`.

Send that file with your report, and write what you did just before.

## Docker

- The bots need their own database too. Give the user the right to make databases.
- Put the module in as a volume: `./modules:/azerothcore/modules:ro`
- Settings go in as `AC_PLAYERBOTS_...`, see [here](Playerbot-Configuration.md#settings-without-a-file).

## Still stuck?

[Open an issue](https://github.com/hermensbas/mod-playerbots/issues) with: what you see, what you expected, your system, the number of bots, and the lines from the log.
