# 3. Playerbots and the settings

At the end of this page your server has all settings that bots need. With our Makefile, `make config` did steps 2 and 4 for you.

**Do these pages in this order:**

| Step | Page |
|---|---|
| 1. Server and maps | [install-guide-core-map-generation](install-guide-core-map-generation.md) |
| 2. Database | [installation-database-and-config](installation-database-and-config.md) |
| **3. Playerbots and settings** | You are here |
| 4. Speed | [install-mod-playerbots-performance-and-config](install-mod-playerbots-performance-and-config.md) |
| 5. Auction house | [playerbots-ah-config](playerbots-ah-config.md) |

## Step 1: is the module in the server?

You downloaded it in step 1 of the guide, before you compiled. Check it:

```bash
ls ~/azerothcore/env/dist/etc/modules/playerbots.conf.dist
```

No file? Then the folder `modules/mod-playerbots` was not there when you compiled. Download it and compile again.

## Step 2: make your settings files

A file that ends with `.dist` holds the defaults. Never change that one: an update overwrites it. Make a copy without `.dist`:

```bash
cd ~/azerothcore/env/dist/etc
cp authserver.conf.dist authserver.conf
cp worldserver.conf.dist worldserver.conf
cp modules/playerbots.conf.dist modules/playerbots.conf
```

On Windows the folder is `configs`, next to `worldserver.exe`.

## Step 3: `playerbots.conf`

All settings of the bots are in this one file, also those of the auction house. It has five parts, and each setting has its explanation above it:

| Part | For whom |
|---|---|
| **SERVER** | Everybody. Look at chapters 1 to 5 first |
| **LEVEL BRACKETS** | How many bots there are of each level and in each zone |
| **AUCTION HOUSE** | What bots sell and buy |
| **BOT SPECS AND TALENTS** | Which builds bots have, and how often |
| **ENGINE** | Developers. Leave it alone |

**Number of bots.** The default is 3000. That needs a strong computer, so begin lower:

| Computer | `MinRandomBots` and `MaxRandomBots` |
|---|---|
| 4 cores, 16 GB | 500 |
| 6 cores, 32 GB | 1500 |
| 8 fast cores or more, 32 GB or more | 3000 |

**A livelier world?** These five lines are not on by default. We use them on our own server:

```ini
Playerbots.NonCombatStrategies = "+rpg,+grind,+loot"
Playerbots.RandomBotTalk = 1
Playerbots.RandomBotEmote = 1
Playerbots.EnableBroadcasts = 1
Playerbots.GuildRepliesRate = 100
```

The first line lets your own bots quest by themselves. The others make bots talk. Want a silent server? Leave the last four at 0.

## Step 4: `worldserver.conf`

All values that we use, and why, are in one short file: [conf/worldserver.conf](../conf/worldserver.conf). Change the same lines in your `worldserver.conf`. The last two are not in it yet: add them at the end.

- **Bots need:** `Quests.IgnoreAutoAccept`, `PreloadAllNonInstancedMapGrids`, and the block for speed. Fewer than 8 cores? Then look up [your number for `MapUpdate.Threads`](core-performance-config.md#which-number).
- **Taste:** all the others, for example PvP (`GameType`), money at the start, fast mail, and how a game master begins.
- **`Respawn.DynamicRateCreature`:** 2 = creatures come back faster in each zone with more than 2 players, and bots count too. So there is always something to fight for your quests, also where many bots are. 1 = always their normal time. Too fast for you? A higher number is slower: with 20 it only begins at 21 players.

## Step 5: check

This shows every line that is different from the defaults:

```bash
cd ~/azerothcore/env/dist/etc
for f in worldserver.conf modules/playerbots.conf; do
  echo "== $f"
  diff <(grep -E '^[A-Za-z]' $f.dist | sed 's/ *#.*//; s/ *= */=/' | sort) \
       <(grep -E '^[A-Za-z]' $f      | sed 's/ *#.*//; s/ *= */=/' | sort) | grep '^>'
done
```

For `playerbots.conf` you see what you changed: the number of bots, and the five lines if you took them. For `worldserver.conf` you see the lines of step 4.

## Step 6: first start

1. Set `Playerbots.Enabled = 0` in `playerbots.conf`. The first start makes the databases, and that goes better without bots.
2. Start the two servers, each in its own window:

   ```bash
   cd ~/azerothcore/env/dist/bin
   tmux new -s auth  ./authserver       # leave the window with Ctrl-b, then d
   tmux new -s world ./worldserver
   ```

3. Wait for `ready...` in the window of the worldserver. Then type there:

   ```
   account create NAME PASSWORD
   account set gmlevel NAME 3 -1
   server shutdown 1
   ```

4. Tell the database the address of your server. Without it a player on another computer cannot enter the world:

   ```bash
   mysql -u acore -p acore_auth -e "UPDATE realmlist SET address='192.168.1.10', name='My server'"
   ```

5. Set `Playerbots.Enabled = 1`, and start again. The server now makes all bots. With 3000 bots that takes a while, only this first time. After that 10 bots log in each second.

## Step 7: play

- Put `set realmlist 192.168.1.10` in `Data/enUS/realmlist.wtf` of your 3.3.5a client.
- Whisper `join` to a bot, or see [the commands](Playerbot-Commands.md).
- `.server info` shows how fast the server is. More about that on the next page.

**Next:** [4. Speed](install-mod-playerbots-performance-and-config.md)
