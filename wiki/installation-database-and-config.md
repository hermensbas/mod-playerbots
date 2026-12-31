# 2. The database

The server keeps everything in MySQL: accounts, characters, the world and the bots. You make one user. The server makes the rest by itself.

> **On Linux with our Makefile you need nothing of steps 1 to 3:** `make install` does them. On an older server, once: `make stop && make mysql-config && make start`.

**Which version?** MySQL 8.0.30 or later. We use and measure MySQL 9.7 LTS on Ubuntu 24.04. The core itself starts with 8.0.0, but one setting of step 3 is new in 8.0.30. Not MariaDB.

**Do these pages in this order:**

| Step | Page |
|---|---|
| 1. Server and maps | [install-guide-core-map-generation](install-guide-core-map-generation.md) |
| **2. Database** | You are here |
| 3. Playerbots and settings | [install-mod-playerbots-and-config-settings](install-mod-playerbots-and-config-settings.md) |
| 4. Speed | [install-mod-playerbots-performance-and-config](install-mod-playerbots-performance-and-config.md) |
| 5. Auction house | [playerbots-ah-config](playerbots-ah-config.md) |

## Step 1: make the user

```bash
sudo mysql
```

```sql
CREATE DATABASE IF NOT EXISTS acore_auth;
CREATE USER IF NOT EXISTS 'acore'@'%' IDENTIFIED BY 'acore';
GRANT ALL PRIVILEGES ON *.* TO 'acore'@'%';
FLUSH PRIVILEGES;
EXIT;
```

> Is your database open to the internet? Then use `'acore'@'localhost'` and another password, and put that password in the settings of step 2.

## Step 2: tell the server where it is

With the user above you change nothing. These are the defaults:

| File | Settings |
|---|---|
| `authserver.conf` | `LoginDatabaseInfo` |
| `worldserver.conf` | `LoginDatabaseInfo`, `WorldDatabaseInfo`, `CharacterDatabaseInfo` |
| `modules/playerbots.conf` | `PlayerbotsDatabaseInfo` |

They all look like this: `"127.0.0.1;3306;user;password;database"`.

At the first start the server makes four databases and fills them. That takes a few minutes.

| Database | What is in it |
|---|---|
| `acore_auth` | Accounts |
| `acore_characters` | Characters, of players and of bots |
| `acore_world` | Creatures, quests, items |
| `acore_playerbots` | Data of the bots |

## Step 3: make MySQL fast enough for bots

**Do not skip this with more than a few hundred bots.** MySQL waits for the disk after every save, and keeps a second copy of every change. Players then wait too, for example when they log in.

Stop the server first. Then put our settings in a file of their own:

```bash
sudo tee /etc/mysql/mysql.conf.d/zz-acore.cnf > /dev/null <<'EOF'
[mysqld]
disable_log_bin
innodb_flush_log_at_trx_commit = 2
innodb_buffer_pool_size = 5G
innodb_redo_log_capacity = 2G
EOF
sudo systemctl restart mysql
```

| Setting | What it does | What you give up |
|---|---|---|
| `disable_log_bin` | No second copy of every change | You cannot go back to any moment in time. Make backups |
| `innodb_flush_log_at_trx_commit = 2` | Writes to the disk once a second | When the power fails, you can lose the last second |
| `innodb_buffer_pool_size = 5G` | Keeps the data in memory | 5 GB of memory. Take an eighth of yours: 2G with 16 GB in total, 4G with 32 GB. All our data with 3,000 bots is 1.2 GB, so 5G holds it with room to grow |
| `innodb_redo_log_capacity = 2G` | Fewer interruptions while saving | 2 GB on the disk |

What it did on our server with 3000 bots, in seconds of waiting for each hour:

| | Before | After |
|---|---|---|
| Second copy (binlog) | 202 | 0 |
| Log | 78 | 16 |
| Data files | 72 | 22 |

**Check.** This must show `0`, `2` and `5`:

```bash
sudo mysql -e "SELECT @@log_bin, @@innodb_flush_log_at_trx_commit, @@innodb_buffer_pool_size / 1024 / 1024 / 1024"
```

To go back, delete `zz-acore.cnf` and restart MySQL.

> **Windows:** put the same lines under `[mysqld]` in `C:\ProgramData\MySQL\MySQL Server 8.4\my.ini`, and restart the MySQL service.

## Step 4: free the disk

The old copies of MySQL can take a lot of space. Ours took 34 GB. This deletes them. Do not do it when you copy your database to a second server:

```bash
sudo mysql -e "PURGE BINARY LOGS BEFORE NOW()"
```

## Backups

On Linux with our Makefile: `make backup`, and `make restore` to put one back. By hand:

```bash
for db in acore_auth acore_characters acore_playerbots; do mysqldump -u acore -p $db > $db.sql; done
```

To put it back, stop the server, make the three databases empty again, and fill them: `mysql -u acore -p acore_auth < acore_auth.sql`, and the same for the others.

Do this before every update. `acore_world` can always be made again. One character is enough? Type this in the console of the worldserver: `pdump write file.txt CharacterName`.

## Problems

| What you see | What to do |
|---|---|
| `Unknown database 'acore_playerbots'` | The user may not make databases. Do step 1 again |
| `Access denied for user 'acore'` | The password in the settings is not the one of step 1 |
| `Table '...' doesn't exist` | Set `Playerbots.Updates.EnableDatabases = 1` and `Updates.EnableDatabases = 7`, and start again |

**Next:** [3. Playerbots and settings](install-mod-playerbots-and-config-settings.md)
