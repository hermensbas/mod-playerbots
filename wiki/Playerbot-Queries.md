# Useful queries

For MySQL. **Make a backup first, and stop the server** before you delete or change something:

```bash
mysqldump -u acore -p acore_characters > characters.sql
```

The accounts of random bots are called `rndbot` and a number. If you changed `RandomBotAccount.Prefix`, use your own name below.

## Look, change nothing

**How many bots are online, for each level**

```sql
SELECT c.level, COUNT(*) AS bots
FROM acore_characters.characters c
JOIN acore_auth.account a ON a.id = c.account
WHERE a.username LIKE 'RNDBOT%' AND c.online = 1
GROUP BY c.level ORDER BY c.level;
```

**Characters of real players**

```sql
SELECT a.username, c.name, c.level, c.online
FROM acore_characters.characters c
JOIN acore_auth.account a ON a.id = c.account
WHERE a.username NOT LIKE 'RNDBOT%'
ORDER BY a.username, c.level DESC;
```

**The characters of one account**

```sql
SELECT a.id AS account, c.guid AS character_id, c.name
FROM acore_auth.account a
JOIN acore_characters.characters c ON c.account = a.id
WHERE a.username = 'MYNAME';
```

**The richest bots**

```sql
SELECT c.name, c.level, FLOOR(c.money / 10000) AS gold
FROM acore_characters.characters c
JOIN acore_auth.account a ON a.id = c.account
WHERE a.username LIKE 'RNDBOT%'
ORDER BY c.money DESC LIMIT 20;
```

**The size of the databases**

```sql
SELECT table_schema AS db, ROUND(SUM(data_length + index_length) / 1024 / 1024) AS mb
FROM information_schema.tables
WHERE table_schema LIKE 'acore%' GROUP BY table_schema;
```

## For developers

What the bots do, quests that nobody finishes, where a creature is, who drops an item, what costs MySQL time: [Queries for developers](advanced-queries.md).

## The address and the name of the server

A player on another computer needs this address:

```sql
UPDATE acore_auth.realmlist SET address = '192.168.1.10', name = 'My server' WHERE id = 1;
```

## Empty the auction house

**Only those of the bots:**

- **Soft reset:** `.playerbots ah clear`, while the server runs. The auctions of the bots end within a minute, those with a bid stay.
- **Hard reset:** `make delete-auctions SURE=yes`, with the server stopped. All auctions of the bots go, and a player gets the gold of a bid back.

This query deletes **all** auctions, with their items, also those of players. Nobody gets something back, also not the gold of a bid:

```sql
DELETE i FROM acore_characters.item_instance i JOIN acore_characters.auctionhouse h ON h.itemguid = i.guid;
DELETE FROM acore_characters.auctionhouse;
```

## Free the disk

Old copies that MySQL keeps. Not when you copy your database to a second server:

```sql
PURGE BINARY LOGS BEFORE NOW();
```

## Delete all random bots

**The easy way, on Linux:** `make stop`, and then `make delete-bots`. It first shows how many there are, and makes a backup before it deletes. A guild that a bot leads goes too, with its bank, also when you are a member of it.

**By hand, without a query:** set `Playerbots.DeleteRandomBotAccounts = 1`, start the server, and set it back to `0` when it stopped.

<details>
<summary>The same with a query, with the server stopped</summary>

It keeps all players and their characters.

```sql
USE `acore_playerbots`;
DELETE FROM `playerbots_random_bots`;
DELETE FROM `playerbots_account_type`;

USE `acore_characters`;
DELETE FROM `characters` WHERE `account` IN (SELECT `id` FROM `acore_auth`.`account` WHERE `username` REGEXP '^RNDBOT[0-9]+$') OR `account` NOT IN (SELECT `id` FROM `acore_auth`.`account`);
DELETE `item_instance` FROM `item_instance` JOIN `auctionhouse` ON `auctionhouse`.`itemguid` = `item_instance`.`guid` WHERE `auctionhouse`.`itemowner` NOT IN (SELECT `guid` FROM `characters`);
-- The gold that a player bid on the item of a bot goes back.
UPDATE `characters` JOIN (SELECT `buyguid`, SUM(`lastbid`) AS `bids` FROM `auctionhouse` WHERE `itemowner` NOT IN (SELECT `guid` FROM `characters`) GROUP BY `buyguid`) AS `lost` ON `lost`.`buyguid` = `characters`.`guid` SET `characters`.`money` = LEAST(`characters`.`money` + `lost`.`bids`, 2147483646);
DELETE FROM `auctionhouse` WHERE `itemowner` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `arena_team_member` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `arena_team` WHERE `arenaTeamId` NOT IN (SELECT `arenaTeamId` FROM `arena_team_member`);
DELETE FROM `character_account_data` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_achievement` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_achievement_progress` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_action` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_aura` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_glyphs` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_homebind` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `item_instance` WHERE `owner_guid` NOT IN (SELECT `guid` FROM `characters`) AND `owner_guid` > 0;
DELETE FROM `character_inventory` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_pet` WHERE `owner` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `pet_aura` WHERE `guid` NOT IN (SELECT `id` FROM `character_pet`);
DELETE FROM `pet_spell` WHERE `guid` NOT IN (SELECT `id` FROM `character_pet`);
DELETE FROM `pet_spell_cooldown` WHERE `guid` NOT IN (SELECT `id` FROM `character_pet`);
DELETE FROM `character_queststatus` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_queststatus_rewarded` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_reputation` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_skills` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_social` WHERE `friend` NOT IN (SELECT `guid` FROM `characters`) OR `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_spell` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_spell_cooldown` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_talent` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `corpse` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `groups` WHERE `leaderGuid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `group_member` WHERE `memberGuid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `mail` WHERE `receiver` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `mail_items` WHERE `receiver` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `guild` WHERE `leaderguid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `guild_bank_eventlog` WHERE `guildid` NOT IN (SELECT `guildid` FROM `guild`);
DELETE FROM `guild_member` WHERE `guildid` NOT IN (SELECT `guildid` FROM `guild`) OR `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `guild_rank` WHERE `guildid` NOT IN (SELECT `guildid` FROM `guild`);
DELETE FROM `petition` WHERE `ownerguid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `petition_sign` WHERE `ownerguid` NOT IN (SELECT `guid` FROM `characters`) OR `playerguid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_arena_stats` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);
DELETE FROM `character_entry_point` WHERE `guid` NOT IN (SELECT `guid` FROM `characters`);

USE `acore_auth`;
DELETE FROM `account` WHERE `username` REGEXP '^RNDBOT[0-9]+$';
DELETE FROM `realmcharacters` WHERE `acctid` NOT IN (SELECT `id` FROM `account`);
```

Thanks to [noisiver](https://github.com/noisiver/codebase/blob/master/SQL%2FAzerothCore%2Fdelete_playerbots.sql).
</details>
