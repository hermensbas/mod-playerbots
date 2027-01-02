# 1. Install the server and make the maps

This page takes you from an empty computer to a compiled server with maps.

**Do these pages in this order:**

| Step | Page |
|---|---|
| **1. Server and maps** | You are here |
| 2. Database | [installation-database-and-config](installation-database-and-config.md) |
| 3. Playerbots and settings | [install-mod-playerbots-and-config-settings](install-mod-playerbots-and-config-settings.md) |
| 4. Speed | [install-mod-playerbots-performance-and-config](install-mod-playerbots-performance-and-config.md) |
| 5. Auction house | [playerbots-ah-config](playerbots-ah-config.md) |

**No time for this?** On Ubuntu 24.04 our Makefile does all steps for you: [the install in the README](https://github.com/hermensbas/mod-playerbots#install). At the end you have the same server.

## What you need

| | Minimum | Good for 3000 bots |
|---|---|---|
| Processor | 4 cores | 8 cores or more, with a high speed |
| Memory | 16 GB | 32 GB or more |
| Disk | 60 GB, SSD | 100 GB, NVMe |
| System | Ubuntu 24.04. Windows and macOS also work, see [the AzerothCore guide](https://www.azerothcore.org/wiki/installation) | Ubuntu 24.04 |

> **Use the right source code.** mod-playerbots needs changes in the core. The normal AzerothCore does not work: you get hundreds of errors when you compile.

## Step 1: install the programs

```bash
sudo apt update
sudo apt install -y git cmake make gcc g++ clang libmysqlclient-dev libssl-dev libbz2-dev \
    libreadline-dev libncurses-dev mysql-server gdb libboost-all-dev unzip tmux
```

## Step 2: download the source code

```bash
cd ~
git clone https://github.com/hermensbas/azerothcore-wotlk.git --branch=master azerothcore
cd azerothcore/modules
git clone https://github.com/hermensbas/mod-playerbots.git --branch=master
cd ..
```

The folder must have the name `mod-playerbots`, inside `modules`.

## Step 3: compile

```bash
export CTYPE=Release
export CTOOLS_BUILD=all        # also makes the tools for the maps
./acore.sh compiler configure
./acore.sh compiler compile
```

The first time takes long, later only what changed is made again. The server is then in `env/dist/bin`, and the settings are in `env/dist/etc`.

## Step 4: get the maps

The server needs four folders: `dbc`, `maps`, `vmaps` and `mmaps`. Download them ready-made:

```bash
cd ~/azerothcore/env/dist/bin
wget https://github.com/wowgaming/client-data/releases/download/v22.0/Data.zip
unzip -q Data.zip && rm Data.zip
```

**You can stop here.** Bots work with these files. The next step is a bonus.

## Step 5 (advised): make better mmaps

Bots find their way with the `mmaps`. The generator of our core makes better ones than the download: bots get stuck less often, for example on spiral ramps. You do this once, and you do **not** need a game client for it.

Stop the server when it is running, and type:

```bash
cd ~/azerothcore/modules/mod-playerbots
make playerbot-map
```

Out of memory? Each core that it uses needs 1 to 2 GB. Set `CPU_CORE_COUNT=2` in `Makefile.env` and try it again.

It takes about 10 minutes on 24 cores. With 4 cores, count on an hour.

**Check:** the folder `mmaps` has about 3,800 files that end with `.mmtile`.

How bots use them on a long journey: [the travel nodes](playerbots-travelnode-system.md).

<details>
<summary>Windows, or without the script</summary>

Run this in the folder with `worldserver`. `maps` and `vmaps` must be there.

1. Delete the folder `mmaps`, and make an empty one with the same name.
2. Run `mmaps_generator --config mmaps-config.yaml --threads 8` (on Windows `mmaps_generator.exe`).

Do not change `mmaps-config.yaml`. The movement of the bots was tested with these settings.
</details>

<details>
<summary>Make all files from your own game client</summary>

You need a 3.3.5a client (build 12340), about 17 GB. Fill in its folder at `CLIENT_DATA` in `Makefile.env`, and type `make client-map` in place of `make playerbot-map`. Use a client in **English (enUS)**: bots look up spells by their English name.
</details>

## When to make the mmaps again

Only when an update changes the maps. `make start` tells you when yours are too old. Then:

```bash
make download-map      # the new ready-made maps
make playerbot-map     # better walking maps, made from them
```

Did you make all files from your own game client? Then only `make client-map`.

An update can also make the generator better without a new version. This command shows nothing when there is no change:

```bash
git diff --stat <old commit> <new commit> -- src/tools/mmaps_generator src/common/Navigation
```

## Problems

| What you see | What to do |
|---|---|
| Hundreds of errors when you compile | You have the normal AzerothCore. Go back to step 2 |
| `mmaps_generator: No such file` | Set `CTOOLS_BUILD=all` and compile again |
| The computer runs out of memory in step 5 | Set `CPU_CORE_COUNT=2` in `Makefile.env`, and type `make playerbot-map` again |
| `make start` says that your maps have another version, or the log says `Failed to find map files for starting areas` | The maps are too old: [make them again](#when-to-make-the-mmaps-again) |

**Next:** [2. The database](installation-database-and-config.md)
