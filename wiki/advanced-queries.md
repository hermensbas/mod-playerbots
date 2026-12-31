# Queries for developers

> **Advanced.** 89 queries, to see what the bots do and to find things in the world. For everything that a server owner needs: [Useful queries](Playerbot-Queries.md).

The position, the quests and the items of a bot are saved every few minutes, so they are not of this second. What happens now: `rndbot zones` and `rndbot stats`, see [Measure](advanced-measure-and-debug.md). Put your own name or number in the last lines, for example in place of `BotName`.

**On this page:** [Bots](#bots) · [Quests](#quests) · [Items, gold and the auction house](#items-gold-and-the-auction-house) · [Groups and guilds](#groups-and-guilds) · [Find something in the world](#find-something-in-the-world) · [Travel nodes](#travel-nodes) · [MySQL and speed](#mysql-and-speed)

## Bots

**How many bots are on each continent, in battlegrounds and in dungeons**

```sql
SELECT CASE WHEN map = 0 THEN 'Eastern Kingdoms' WHEN map = 1 THEN 'Kalimdor' WHEN map = 530 THEN 'Outland'
            WHEN map = 571 THEN 'Northrend' WHEN map IN (30, 489, 529, 566, 607, 628) THEN 'battleground'
            ELSE 'dungeon, raid or ship' END AS place, COUNT(*) AS bots, MIN(level) AS lowest, MAX(level) AS highest
FROM acore_characters.characters WHERE online = 1 GROUP BY place ORDER BY bots DESC;
```

**Places where many bots stand together.** In a town that is normal, in a wood it can be a bug

```sql
SELECT map, zone, ROUND(position_x / 10) * 10 AS x, ROUND(position_y / 10) * 10 AS y, COUNT(*) AS bots
FROM acore_characters.characters WHERE online = 1
GROUP BY map, zone, x, y HAVING bots > 5 ORDER BY bots DESC LIMIT 20;
```

**Level and money of each class**

```sql
SELECT ELT(c.class, 'Warrior', 'Paladin', 'Hunter', 'Rogue', 'Priest', 'Death Knight', 'Shaman', 'Mage', 'Warlock', '',
           'Druid') AS class, COUNT(*) AS bots, ROUND(AVG(c.level)) AS level, ROUND(AVG(c.money) / 10000) AS gold
FROM acore_characters.characters c
JOIN acore_auth.account a ON a.id = c.account
WHERE a.username LIKE 'RNDBOT%' GROUP BY c.class ORDER BY bots DESC;
```

**Professions, and how good the bots are**

```sql
SELECT ELT(FIELD(skill, 164, 165, 171, 182, 186, 197, 202, 333, 393, 755, 773, 129, 185, 356), 'Blacksmithing',
           'Leatherworking', 'Alchemy', 'Herbalism', 'Mining', 'Tailoring', 'Engineering', 'Enchanting', 'Skinning',
           'Jewelcrafting', 'Inscription', 'First Aid', 'Cooking', 'Fishing') AS profession,
       COUNT(*) AS characters, ROUND(AVG(value)) AS skill, MAX(value) AS best
FROM acore_characters.character_skills
WHERE skill IN (164, 165, 171, 182, 186, 197, 202, 333, 393, 755, 773, 129, 185, 356)
GROUP BY profession ORDER BY characters DESC;
```

**What the server remembers about one bot**, and until when

```sql
SELECT r.event, r.value, r.data, FROM_UNIXTIME(r.time) AS since, FROM_UNIXTIME(r.time + r.validIn) AS until
FROM acore_playerbots.playerbots_random_bots r
JOIN acore_characters.characters c ON c.guid = r.bot
WHERE c.name = 'BotName' ORDER BY r.event;
```

**What the server remembers about all bots together**, and how much of it is over

```sql
SELECT event, COUNT(*) AS bots, SUM(time + validIn < UNIX_TIMESTAMP()) AS is_over
FROM acore_playerbots.playerbots_random_bots GROUP BY event ORDER BY bots DESC;
```

**What players told their bots:** strategies, ranges and more

```sql
SELECT c.name, s.`key`, s.value
FROM acore_playerbots.playerbots_db_store s
JOIN acore_characters.characters c ON c.guid = s.guid
JOIN acore_auth.account a ON a.id = c.account
WHERE a.username NOT LIKE 'RNDBOT%' ORDER BY c.name, s.`key`;
```

**Bots for each ten levels, and of which side**

```sql
SELECT FLOOR(c.level / 10) * 10 AS from_level, COUNT(*) AS bots, SUM(c.race IN (1, 3, 4, 7, 11)) AS alliance,
       SUM(c.race IN (2, 5, 6, 8, 10)) AS horde
FROM acore_characters.characters c
JOIN acore_auth.account a ON a.id = c.account
WHERE a.username LIKE 'RNDBOT%' AND c.online = 1
GROUP BY from_level ORDER BY from_level;
```

**Everything about one bot**

```sql
SELECT c.guid, c.name, c.level, c.race, c.class, c.online, c.health, c.map, c.zone, ROUND(c.position_x) AS x,
       ROUND(c.position_y) AS y, ROUND(c.position_z) AS z, FLOOR(c.money / 10000) AS gold, ROUND(c.totaltime / 3600) AS hours,
       g.name AS guild
FROM acore_characters.characters c
LEFT JOIN acore_characters.guild_member m ON m.guid = c.guid
LEFT JOIN acore_characters.guild g ON g.guildid = m.guildid
WHERE c.name = 'BotName';
```

**Bots that played long and are still low**. Something may hold them back

```sql
SELECT c.name, c.level, c.race, c.class, c.map, c.zone, ROUND(c.leveltime / 3600, 1) AS hours_on_this_level
FROM acore_characters.characters c
JOIN acore_auth.account a ON a.id = c.account
WHERE a.username LIKE 'RNDBOT%' AND c.online = 1 AND c.level < 80
ORDER BY c.leveltime DESC LIMIT 20;
```

**Bots that are dead now, for each zone**

```sql
SELECT c.map, c.zone, COUNT(*) AS dead FROM acore_characters.characters c
WHERE c.online = 1 AND (c.health = 0 OR c.playerFlags & 16)
GROUP BY c.map, c.zone ORDER BY dead DESC LIMIT 20;
```

**Bots without a weapon**

```sql
SELECT c.name, c.level, c.class FROM acore_characters.characters c
JOIN acore_auth.account a ON a.id = c.account
LEFT JOIN acore_characters.character_inventory i ON i.guid = c.guid AND i.bag = 0 AND i.slot = 15
WHERE a.username LIKE 'RNDBOT%' AND c.online = 1 AND i.item IS NULL ORDER BY c.level DESC LIMIT 20;
```

**Broken gear that bots still wear.** They have no money for the repair, or do not find a vendor

```sql
SELECT t.entry, t.name, COUNT(*) AS bots, ROUND(AVG(c.level)) AS level
FROM acore_characters.character_inventory v JOIN acore_characters.characters c ON c.guid = v.guid
JOIN acore_characters.item_instance i ON i.guid = v.item JOIN acore_world.item_template t ON t.entry = i.itemEntry
WHERE v.bag = 0 AND v.slot < 19 AND t.MaxDurability > 0 AND i.durability = 0
GROUP BY t.entry, t.name ORDER BY bots DESC LIMIT 20;
```

**Which bots get a new place soon**. The random teleport

```sql
SELECT c.name, c.level, FROM_UNIXTIME(r.time + r.validIn) AS teleport_at
FROM acore_playerbots.playerbots_random_bots r JOIN acore_characters.characters c ON c.guid = r.bot
WHERE r.event = 'teleport' AND c.online = 1 ORDER BY teleport_at LIMIT 20;
```

**The spells and skills of one bot**

```sql
SELECT 'spell' AS what, s.spell AS id, s.specMask AS value, NULL AS max FROM acore_characters.character_spell s
JOIN acore_characters.characters c ON c.guid = s.guid WHERE c.name = 'BotName'
UNION ALL
SELECT 'skill', k.skill, k.value, k.max FROM acore_characters.character_skills k
JOIN acore_characters.characters c ON c.guid = k.guid WHERE c.name = 'BotName';
```

**The effects on one bot**

```sql
SELECT x.spell, x.stackCount, x.remainTime / 1000 AS seconds, x.remainCharges FROM acore_characters.character_aura x
JOIN acore_characters.characters c ON c.guid = x.guid WHERE c.name = 'BotName';
```

**The pets of hunters and warlocks**

```sql
SELECT p.entry, t.name, COUNT(*) AS pets, ROUND(AVG(p.level)) AS level, SUM(p.curhappiness < 333000) AS not_happy
FROM acore_characters.character_pet p LEFT JOIN acore_world.creature_template t ON t.entry = p.entry
GROUP BY p.entry, t.name ORDER BY pets DESC LIMIT 20;
```

**Where bots have their home**

```sql
SELECT h.mapId, h.zoneId, COUNT(*) AS characters FROM acore_characters.character_homebind h
GROUP BY h.mapId, h.zoneId ORDER BY characters DESC LIMIT 20;
```

**The texts that bots say**

```sql
SELECT name, text, say_type, reply_type FROM acore_playerbots.ai_playerbot_texts WHERE text LIKE '%gold%' LIMIT 20;
```

## Quests

**Quests that many bots have, and nearly nobody finished.** This finds quests that bots cannot do

```sql
SELECT q.ID, q.LogTitle, open.bots AS have_it, COALESCE(done.bots, 0) AS finished
FROM (SELECT quest, COUNT(*) AS bots FROM acore_characters.character_queststatus WHERE status = 3 GROUP BY quest) open
JOIN acore_world.quest_template q ON q.ID = open.quest
LEFT JOIN (SELECT quest, COUNT(*) AS bots FROM acore_characters.character_queststatus_rewarded GROUP BY quest) done
       ON done.quest = open.quest
WHERE open.bots >= 10 ORDER BY finished / open.bots, open.bots DESC LIMIT 30;
```

**How full the quest logs are**. 25 is full

```sql
SELECT quests, COUNT(*) AS bots
FROM (SELECT COUNT(*) AS quests FROM acore_characters.character_queststatus WHERE status <> 0 GROUP BY guid) q
GROUP BY quests ORDER BY quests DESC;
```

**Quests that are done, but not handed in**. A long row for one quest: bots do not find the way to who takes it

```sql
SELECT q.ID, q.LogTitle, q.QuestLevel, COUNT(*) AS bots
FROM acore_characters.character_queststatus s JOIN acore_world.quest_template q ON q.ID = s.quest
WHERE s.status = 1 GROUP BY q.ID, q.LogTitle, q.QuestLevel ORDER BY bots DESC LIMIT 20;
```

**Quests that bots finish most**

```sql
SELECT q.ID, q.LogTitle, q.QuestLevel, COUNT(*) AS bots
FROM acore_characters.character_queststatus_rewarded r JOIN acore_world.quest_template q ON q.ID = r.quest
GROUP BY q.ID ORDER BY bots DESC LIMIT 20;
```

**The quests of one bot**. 1 = done, 3 = busy, 5 = failed

```sql
SELECT q.ID, q.LogTitle, s.status, s.mobcount1, s.mobcount2, s.itemcount1, s.itemcount2
FROM acore_characters.character_queststatus s
JOIN acore_characters.characters c ON c.guid = s.guid
JOIN acore_world.quest_template q ON q.ID = s.quest
WHERE c.name = 'BotName';
```

**Who starts and who ends a quest, and where**

```sql
SELECT 'starts' AS what, t.entry, t.name, c.map, ROUND(c.position_x) AS x, ROUND(c.position_y) AS y, ROUND(c.position_z) AS z
FROM acore_world.creature_queststarter s JOIN acore_world.creature_template t ON t.entry = s.id
JOIN acore_world.creature c ON c.id = s.id WHERE s.quest = 783
UNION ALL
SELECT 'ends', t.entry, t.name, c.map, ROUND(c.position_x), ROUND(c.position_y), ROUND(c.position_z)
FROM acore_world.creature_questender e JOIN acore_world.creature_template t ON t.entry = e.id
JOIN acore_world.creature c ON c.id = e.id WHERE e.quest = 783;
```

**What a quest wants**. Above 0 = a creature, below 0 = an object

```sql
SELECT ID, LogTitle, QuestLevel, RequiredNpcOrGo1, RequiredNpcOrGoCount1, RequiredNpcOrGo2, RequiredNpcOrGoCount2,
       RequiredItemId1, RequiredItemCount1, RequiredItemId2, RequiredItemCount2, StartItem
FROM acore_world.quest_template WHERE LogTitle LIKE '%Kobold%';
```

**What comes before and after a quest**

```sql
SELECT q.ID, q.LogTitle, a.PrevQuestID, p.LogTitle AS before_it, a.NextQuestID, n.LogTitle AS after_it, a.ExclusiveGroup,
       a.RequiredSkillID, a.RequiredMinRepFaction
FROM acore_world.quest_template q LEFT JOIN acore_world.quest_template_addon a ON a.ID = q.ID
LEFT JOIN acore_world.quest_template p ON p.ID = ABS(a.PrevQuestID)
LEFT JOIN acore_world.quest_template n ON n.ID = a.NextQuestID
WHERE q.LogTitle LIKE '%Defias Brotherhood%' ORDER BY q.ID;
```

**Quests that begin with an item**

```sql
SELECT i.entry, i.name, q.ID, q.LogTitle, q.QuestLevel FROM acore_world.item_template i
JOIN acore_world.quest_template q ON q.ID = i.startquest ORDER BY q.QuestLevel LIMIT 50;
```

**Quests without somebody to start them**. Often an event, or an error in the data

```sql
SELECT q.ID, q.LogTitle, q.QuestLevel FROM acore_world.quest_template q
LEFT JOIN acore_world.creature_queststarter c ON c.quest = q.ID LEFT JOIN acore_world.gameobject_queststarter g ON g.quest = q.ID
LEFT JOIN acore_world.item_template i ON i.startquest = q.ID
WHERE c.id IS NULL AND g.id IS NULL AND i.entry IS NULL ORDER BY q.ID LIMIT 50;
```

## Items, gold and the auction house

**Auctions of bots and of players**

```sql
SELECT IF(a.username LIKE 'RNDBOT%', 'bots', 'players') AS seller, h.houseid, COUNT(*) AS auctions,
       ROUND(AVG(h.buyoutprice) / 10000, 1) AS gold_each, SUM(h.buyguid > 0) AS with_a_bid
FROM acore_characters.auctionhouse h
JOIN acore_characters.characters c ON c.guid = h.itemowner JOIN acore_auth.account a ON a.id = c.account
GROUP BY seller, h.houseid;
```

**What there is most in the auction house**

```sql
SELECT t.entry, t.name, COUNT(*) AS auctions, SUM(i.count) AS pieces, ROUND(MIN(h.buyoutprice / i.count) / 10000, 2) AS cheapest_gold
FROM acore_characters.auctionhouse h
JOIN acore_characters.item_instance i ON i.guid = h.itemguid JOIN acore_world.item_template t ON t.entry = i.itemEntry
GROUP BY t.entry ORDER BY auctions DESC LIMIT 20;
```

**Auctions below the price of a vendor**. A player could buy them and sell them to a vendor. There should be none

```sql
SELECT t.entry, t.name, COUNT(*) AS auctions, ROUND(MIN(h.buyoutprice / i.count) / 10000, 2) AS gold_each,
       ROUND(t.SellPrice / 10000, 2) AS vendor_pays
FROM acore_characters.auctionhouse h
JOIN acore_characters.item_instance i ON i.guid = h.itemguid JOIN acore_world.item_template t ON t.entry = i.itemEntry
WHERE h.buyoutprice > 0 AND h.buyoutprice < t.SellPrice * i.count
GROUP BY t.entry, t.name, t.SellPrice ORDER BY auctions DESC LIMIT 20;
```

**All gold: bots and players**

```sql
SELECT IF(a.username LIKE 'RNDBOT%', 'bots', 'players') AS who, COUNT(*) AS characters,
       FLOOR(SUM(c.money) / 10000) AS gold, FLOOR(MAX(c.money) / 10000) AS richest
FROM acore_characters.characters c JOIN acore_auth.account a ON a.id = c.account GROUP BY who;
```

**How many things bots carry**. The backpack alone has 16 places

```sql
SELECT things AS from_, things + 19 AS to_, COUNT(*) AS characters
FROM (SELECT FLOOR(COUNT(*) / 20) * 20 AS things FROM acore_characters.character_inventory
      WHERE bag > 0 OR slot BETWEEN 23 AND 38 GROUP BY guid) b
GROUP BY things ORDER BY things;
```

**Items that are nowhere**: in no bag, mail, auction or guild bank. When this number grows, something loses items

```sql
SELECT t.entry, t.name, COUNT(*) AS items, MAX(i.guid) AS newest
FROM acore_characters.item_instance i JOIN acore_world.item_template t ON t.entry = i.itemEntry
LEFT JOIN acore_characters.character_inventory v ON v.item = i.guid
LEFT JOIN acore_characters.mail_items m ON m.item_guid = i.guid
LEFT JOIN acore_characters.auctionhouse h ON h.itemguid = i.guid
LEFT JOIN acore_characters.guild_bank_item g ON g.item_guid = i.guid
WHERE v.item IS NULL AND m.item_guid IS NULL AND h.id IS NULL AND g.item_guid IS NULL
GROUP BY t.entry, t.name ORDER BY items DESC LIMIT 20;
```

**What a bot wears**

```sql
SELECT v.slot, t.entry, t.name, t.ItemLevel, t.Quality
FROM acore_characters.character_inventory v
JOIN acore_characters.characters c ON c.guid = v.guid
JOIN acore_characters.item_instance i ON i.guid = v.item JOIN acore_world.item_template t ON t.entry = i.itemEntry
WHERE c.name = 'BotName' AND v.bag = 0 AND v.slot < 19 ORDER BY v.slot;
```

**Items that bots carry most**

```sql
SELECT t.entry, t.name, COUNT(DISTINCT i.owner_guid) AS characters, SUM(i.count) AS pieces
FROM acore_characters.item_instance i JOIN acore_world.item_template t ON t.entry = i.itemEntry
GROUP BY t.entry ORDER BY characters DESC LIMIT 20;
```

**Mail that waits**

```sql
SELECT c.name, COUNT(*) AS mails, SUM(m.has_items) AS with_items, FROM_UNIXTIME(MIN(m.deliver_time)) AS oldest
FROM acore_characters.mail m JOIN acore_characters.characters c ON c.guid = m.receiver
GROUP BY c.guid ORDER BY mails DESC LIMIT 20;
```

## Groups and guilds

**Groups, by size**

```sql
SELECT members, COUNT(*) AS `groups`
FROM (SELECT COUNT(*) AS members FROM acore_characters.group_member GROUP BY guid) g
GROUP BY members ORDER BY members;
```

**The largest guilds**

```sql
SELECT g.name, COUNT(*) AS members, FLOOR(g.BankMoney / 10000) AS gold, g.motd
FROM acore_characters.guild g JOIN acore_characters.guild_member m ON m.guildid = g.guildid
GROUP BY g.guildid ORDER BY members DESC LIMIT 20;
```

**Guilds with players and bots together**

```sql
SELECT g.name, COUNT(*) AS members, SUM(a.username LIKE 'RNDBOT%') AS bots, SUM(a.username NOT LIKE 'RNDBOT%') AS players
FROM acore_characters.guild g JOIN acore_characters.guild_member m ON m.guildid = g.guildid
JOIN acore_characters.characters c ON c.guid = m.guid JOIN acore_auth.account a ON a.id = c.account
GROUP BY g.guildid, g.name HAVING players > 0 ORDER BY members DESC;
```

**Groups of players, with their bots**

```sql
SELECT l.name AS leader, GROUP_CONCAT(c.name ORDER BY c.name) AS members
FROM acore_characters.`groups` g
JOIN acore_characters.characters l ON l.guid = g.leaderGuid JOIN acore_auth.account a ON a.id = l.account
JOIN acore_characters.group_member m ON m.guid = g.guid JOIN acore_characters.characters c ON c.guid = m.memberGuid
WHERE a.username NOT LIKE 'RNDBOT%' GROUP BY g.guid, l.name;
```

**Work that players gave their guild**. The officer notes, see [Commands](Playerbot-Commands.md#12-groups-and-guilds)

```sql
SELECT g.name AS guild, c.name, m.offnote FROM acore_characters.guild_member m
JOIN acore_characters.guild g ON g.guildid = m.guildid JOIN acore_characters.characters c ON c.guid = m.guid
WHERE m.offnote <> '' LIMIT 50;
```

**Linked accounts**

```sql
SELECT a.username, b.username AS linked_with, l.created_at FROM acore_playerbots.playerbots_account_links l
JOIN acore_auth.account a ON a.id = l.account_id JOIN acore_auth.account b ON b.id = l.linked_account_id;
```

**Arena teams**

```sql
SELECT t.name, t.type AS size, t.rating, t.seasonGames, t.seasonWins, c.name AS captain
FROM acore_characters.arena_team t JOIN acore_characters.characters c ON c.guid = t.captainGuid
ORDER BY t.rating DESC LIMIT 20;
```

## Find something in the world

**Where a creature is**. Go there with `.go xyz <x> <y> <z> <map>`

```sql
SELECT t.entry, t.name, t.minlevel, t.maxlevel, t.rank, c.guid, c.map, ROUND(c.position_x) AS x, ROUND(c.position_y) AS y,
       ROUND(c.position_z) AS z, c.spawntimesecs
FROM acore_world.creature_template t LEFT JOIN acore_world.creature c ON c.id = t.entry
WHERE t.name LIKE '%Hogger%';
```

**Where an object is**

```sql
SELECT t.entry, t.name, t.type, g.map, ROUND(g.position_x) AS x, ROUND(g.position_y) AS y, ROUND(g.position_z) AS z
FROM acore_world.gameobject_template t LEFT JOIN acore_world.gameobject g ON g.id = t.entry
WHERE t.name LIKE '%Soulwell%' LIMIT 50;
```

**What is near a place**. Within 30 yards

```sql
SELECT t.entry, t.name, t.faction, t.npcflag, ROUND(SQRT(POW(c.position_x + 8949, 2) + POW(c.position_y + 132, 2))) AS yards
FROM acore_world.creature c JOIN acore_world.creature_template t ON t.entry = c.id
WHERE c.map = 0 AND ABS(c.position_x + 8949) < 30 AND ABS(c.position_y + 132) < 30 ORDER BY yards;
```

**Who drops an item**

```sql
SELECT t.entry, t.name, t.minlevel, l.Chance, l.GroupId, l.MinCount, l.MaxCount
FROM acore_world.creature_loot_template l JOIN acore_world.creature_template t ON t.lootid = l.Entry
WHERE l.Item = (SELECT entry FROM acore_world.item_template WHERE name = 'Linen Cloth' LIMIT 1)
ORDER BY ABS(l.Chance) DESC LIMIT 20;
```

**Who sells an item**

```sql
SELECT t.entry, t.name, t.subname, v.maxcount, v.ExtendedCost
FROM acore_world.npc_vendor v JOIN acore_world.creature_template t ON t.entry = v.entry
WHERE v.item = (SELECT entry FROM acore_world.item_template WHERE name = 'Coarse Thread' LIMIT 1);
```

**The best weapons for a level**. For a look at what bots should wear

```sql
SELECT entry, name, RequiredLevel, ItemLevel, Quality, subclass, ROUND((dmg_min1 + dmg_max1) / 2 / (delay / 1000), 1) AS dps
FROM acore_world.item_template WHERE class = 2 AND RequiredLevel BETWEEN 28 AND 30
ORDER BY dps DESC LIMIT 20;
```

**The script of a creature**. SmartAI

```sql
SELECT id, event_type, event_param1, event_param2, action_type, action_param1, target_type, comment
FROM acore_world.smart_scripts WHERE entryorguid = 448 AND source_type = 0 ORDER BY id;
```

**Creatures and spells with a C++ script**

```sql
SELECT entry, name, ScriptName FROM acore_world.creature_template WHERE ScriptName LIKE '%boss_%' ORDER BY ScriptName LIMIT 30;
SELECT spell_id, ScriptName FROM acore_world.spell_script_names WHERE ScriptName LIKE '%lightwell%';
```

**Events of the year**. Which one is on now

```sql
SELECT eventEntry, description, start_time, end_time, occurence, length FROM acore_world.game_event
WHERE start_time IS NOT NULL ORDER BY description;
```

**Service people near a place**. Flight masters 8192, innkeepers 65536, repair 4096, spirit healers 16384, bankers 131072

```sql
SELECT t.entry, t.name, t.subname, ROUND(SQRT(POW(c.position_x + 8949, 2) + POW(c.position_y + 132, 2))) AS yards,
       ROUND(c.position_x) AS x, ROUND(c.position_y) AS y, ROUND(c.position_z) AS z
FROM acore_world.creature c JOIN acore_world.creature_template t ON t.entry = c.id
WHERE c.map = 0 AND t.npcflag & 65536 ORDER BY yards LIMIT 5;
```

**Rare creatures and world bosses**. Rank 2 and 4 = rare, 3 = boss

```sql
SELECT t.entry, t.name, t.minlevel, t.rank, c.map, ROUND(c.position_x) AS x, ROUND(c.position_y) AS y, c.spawntimesecs / 3600 AS hours
FROM acore_world.creature_template t JOIN acore_world.creature c ON c.id = t.entry
WHERE t.rank IN (2, 3, 4) AND c.map IN (0, 1, 530, 571) ORDER BY t.minlevel LIMIT 50;
```

**Everything that a creature drops**. Also through the shared lists

```sql
SELECT i.entry, i.name, i.Quality, l.Chance, 'own list' AS source FROM acore_world.creature_template t
JOIN acore_world.creature_loot_template l ON l.Entry = t.lootid JOIN acore_world.item_template i ON i.entry = l.Item
WHERE t.entry = 448 AND l.Reference = 0
UNION ALL
SELECT i.entry, i.name, i.Quality, r.Chance, CONCAT('shared list ', l.Reference) FROM acore_world.creature_template t
JOIN acore_world.creature_loot_template l ON l.Entry = t.lootid
JOIN acore_world.reference_loot_template r ON r.Entry = l.Reference JOIN acore_world.item_template i ON i.entry = r.Item
WHERE t.entry = 448 AND l.Reference > 0;
```

**The spells and the texts of a creature**

```sql
SELECT Spell FROM acore_world.creature_template_spell WHERE CreatureID = 639;
SELECT GroupID, ID, Text, Type, Probability FROM acore_world.creature_text WHERE CreatureID = 639;
```

### How far a creature reaches

For [`Playerbots.NoFlyZone.Creatures`](Playerbot-Configuration.md#i-want-): something shoots bots off their flying mount. Which creature, and how many yards must they stay away?

1. **Find the id:** go there, type `.gps`, and use "What is near a place" above. Or select the creature, and type `.npc info`.
2. **Find the range** with this query. It shows the spells in the script of the creature, and in the scripts of others that point at it, such as an invisible helper that aims.
3. **Add 15 yards,** and put it in the setting as `id:yards`.

```sql
SELECT s.owner, s.name, s.how, s.spell, c.ConditionValue2 AS yards, c.Comment
FROM (
  SELECT t.entry AS owner, t.name, 'is hit by' AS how, x.event_param1 AS spell, x.target_type, x.target_param1
  FROM acore_world.smart_scripts x JOIN acore_world.creature_template t ON t.entry = x.entryorguid
  WHERE x.source_type = 0 AND x.event_type = 8 AND x.event_param1 > 0
  UNION
  SELECT t.entry, t.name, 'casts', x.action_param1, x.target_type, x.target_param1
  FROM acore_world.smart_scripts x JOIN acore_world.creature_template t ON t.entry = x.entryorguid
  WHERE x.source_type = 0 AND x.action_type IN (11, 85, 86)
) s
LEFT JOIN acore_world.conditions c ON c.SourceTypeOrReferenceId IN (13, 17) AND c.SourceEntry = s.spell
  AND c.ConditionTypeOrReference = 35
WHERE s.owner = 23076 OR (s.target_type IN (9, 11, 19) AND s.target_param1 = 23076)
ORDER BY yards DESC, s.owner;
```

`yards` is `NULL`? Then the database has no limit for that spell, and its range is only in the game files. Search for the number of the spell on a Wrath database website, and take its range. An empty list means that the creature has no such script: look at "The spells and the texts of a creature", or at "Creatures and spells with a C++ script".

**The walking route of a creature**

```sql
SELECT w.id, w.point, ROUND(w.position_x) AS x, ROUND(w.position_y) AS y, ROUND(w.position_z) AS z, w.delay
FROM acore_world.creature c JOIN acore_world.creature_addon a ON a.guid = c.guid
JOIN acore_world.waypoint_data w ON w.id = a.path_id
WHERE c.id = 68 ORDER BY w.id, w.point LIMIT 50;
```

**Who teaches a spell**

```sql
SELECT t.entry, t.name, t.subname, s.MoneyCost, s.ReqLevel, s.ReqSkillLine, s.ReqSkillRank FROM acore_world.trainer_spell s
JOIN acore_world.creature_default_trainer d ON d.TrainerId = s.TrainerId
JOIN acore_world.creature_template t ON t.entry = d.CreatureId WHERE s.SpellId = 143 LIMIT 20;
```

**Ore, herbs and chests, and how many**. Type 3 = something to open

```sql
SELECT t.entry, t.name, g.map, COUNT(*) AS places FROM acore_world.gameobject_template t
JOIN acore_world.gameobject g ON g.id = t.entry WHERE t.type = 3 AND t.name LIKE '%Vein%'
GROUP BY t.entry, t.name, g.map ORDER BY places DESC LIMIT 30;
```

**Places for `.tele`**

```sql
SELECT name, map, ROUND(position_x) AS x, ROUND(position_y) AS y, ROUND(position_z) AS z
FROM acore_world.game_tele WHERE name LIKE '%Dalaran%';
```

**Conditions on something**. For example source 19 = who may take a quest

```sql
SELECT SourceTypeOrReferenceId, SourceGroup, SourceEntry, ConditionTypeOrReference, ConditionValue1, ConditionValue2,
       NegativeCondition, Comment
FROM acore_world.conditions WHERE SourceTypeOrReferenceId = 19 LIMIT 20;
```

**What the core switched off**. 0 = spell, 1 = quest, 2 = map, 3 = battleground

```sql
SELECT sourceType, entry, flags, comment FROM acore_world.disables ORDER BY sourceType, entry LIMIT 50;
```

**Dead creatures that come back soon**

```sql
SELECT r.mapId, t.name, FROM_UNIXTIME(r.respawnTime) AS back_at FROM acore_characters.creature_respawn r
JOIN acore_world.creature c ON c.guid = r.guid JOIN acore_world.creature_template t ON t.entry = c.id
WHERE r.instanceId = 0 ORDER BY r.respawnTime LIMIT 20;
```

**Which creatures are dead most now**. Bots or players hunt them

```sql
SELECT t.entry, t.name, r.mapId, COUNT(*) AS dead FROM acore_characters.creature_respawn r
JOIN acore_world.creature c ON c.guid = r.guid JOIN acore_world.creature_template t ON t.entry = c.id
WHERE r.instanceId = 0 AND r.respawnTime > UNIX_TIMESTAMP() GROUP BY t.entry, t.name, r.mapId ORDER BY dead DESC LIMIT 20;
```

## Travel nodes

A node is `manual` (yours, made with `addnode`, or a special one that came with the module) or `generated` (made by the server from the game data). See [the travel nodes](playerbots-travelnode-system.md#nodes-links-and-paths).

**How many nodes and links: manual, generated, and all together**

```sql
SELECT IF(GROUPING(n.origin), 'all', n.origin) AS origin, COUNT(DISTINCT n.id) AS nodes, COUNT(l.node_id) AS links,
       SUM(l.type = 1) AS links_on_foot, COUNT(DISTINCT IF(l.node_id IS NULL, n.id, NULL)) AS nodes_without_link
FROM acore_playerbots.playerbots_travelnode n
LEFT JOIN acore_playerbots.playerbots_travelnode_link l ON l.node_id = n.id
GROUP BY n.origin WITH ROLLUP;
```

**All manual nodes, where they are, and their links**. For the others, write `generated`

```sql
SELECT n.id, n.name, n.map_id, ROUND(n.x, 1) AS x, ROUND(n.y, 1) AS y, ROUND(n.z, 1) AS z,
       COALESCE(o.links, 0) AS links_from, COALESCE(i.links, 0) AS links_to
FROM acore_playerbots.playerbots_travelnode n
LEFT JOIN (SELECT node_id, COUNT(*) AS links FROM acore_playerbots.playerbots_travelnode_link GROUP BY node_id) o
       ON o.node_id = n.id
LEFT JOIN (SELECT to_node_id, COUNT(*) AS links FROM acore_playerbots.playerbots_travelnode_link GROUP BY to_node_id) i
       ON i.to_node_id = n.id
WHERE n.origin = 'manual' ORDER BY n.map_id, n.name;
```

**Manual and generated nodes and their links, for each map**

```sql
SELECT n.map_id, n.origin, COUNT(DISTINCT n.id) AS nodes, COUNT(l.node_id) AS links
FROM acore_playerbots.playerbots_travelnode n
LEFT JOIN acore_playerbots.playerbots_travelnode_link l ON l.node_id = n.id
GROUP BY n.map_id, n.origin ORDER BY nodes DESC LIMIT 20;
```

**Travel nodes that no other node leads to**

```sql
SELECT n.id, n.name, n.map_id, ROUND(n.x) AS x, ROUND(n.y) AS y, ROUND(n.z) AS z
FROM acore_playerbots.playerbots_travelnode n
LEFT JOIN acore_playerbots.playerbots_travelnode_link l ON l.to_node_id = n.id
WHERE l.node_id IS NULL ORDER BY n.map_id, n.name;
```

**Nodes and links, for each map**. Type 1 = walk

```sql
SELECT n.map_id, l.type, COUNT(*) AS links, COUNT(DISTINCT n.id) AS nodes, ROUND(AVG(l.distance)) AS yards
FROM acore_playerbots.playerbots_travelnode n JOIN acore_playerbots.playerbots_travelnode_link l ON l.node_id = n.id
GROUP BY n.map_id, l.type ORDER BY links DESC LIMIT 30;
```

**The nodes near a place**

```sql
SELECT id, name, ROUND(SQRT(POW(x + 8949, 2) + POW(y + 132, 2))) AS yards, ROUND(x) AS x, ROUND(y) AS y, ROUND(z) AS z
FROM acore_playerbots.playerbots_travelnode WHERE map_id = 0 ORDER BY yards LIMIT 10;
```

**Where one node leads to**

```sql
SELECT b.name, b.map_id, l.type, ROUND(l.distance) AS yards, l.max_creature_0 AS max_level
FROM acore_playerbots.playerbots_travelnode a
JOIN acore_playerbots.playerbots_travelnode_link l ON l.node_id = a.id
JOIN acore_playerbots.playerbots_travelnode b ON b.id = l.to_node_id
WHERE a.name LIKE '%Goldshire%' ORDER BY yards;
```

## MySQL and speed

**Does MySQL have our settings?** What they do: [the database](installation-database-and-config.md#step-3-make-mysql-fast-enough-for-bots). Good is `off`, `once a second`, and 1 or more for both numbers

```sql
SELECT VERSION() AS version, IF(@@log_bin, 'ON', 'off') AS second_copy,
       IF(@@innodb_flush_log_at_trx_commit = 1, 'AFTER EVERY SAVE', 'once a second') AS writes_to_disk,
       ROUND(@@innodb_buffer_pool_size / 1073741824, 1) AS memory_gb, ROUND(@@innodb_redo_log_capacity / 1073741824, 1) AS log_gb;
```

**How long MySQL waited for the disk**, since it started. This is how we measured the settings

```sql
SELECT CASE WHEN EVENT_NAME LIKE '%binlog%' THEN 'second copy' WHEN EVENT_NAME LIKE '%innodb_log%' THEN 'log'
            WHEN EVENT_NAME LIKE '%innodb_data%' THEN 'data' ELSE 'other' END AS what,
       ROUND(SUM(SUM_TIMER_WAIT) / 1e12) AS seconds, ROUND(SUM(SUM_TIMER_WAIT) / 1e12 /
       (SELECT VARIABLE_VALUE / 3600 FROM performance_schema.global_status WHERE VARIABLE_NAME = 'Uptime'), 1) AS each_hour
FROM performance_schema.file_summary_by_event_name GROUP BY what ORDER BY seconds DESC;
```

**Dungeons and raids that are open now.** The server keeps an empty one for 30 minutes. Many of them cost memory

```sql
SELECT map, COUNT(*) AS copies FROM acore_characters.instance GROUP BY map ORDER BY copies DESC;
```

**The queries that cost the most time** since MySQL started

```sql
SELECT ROUND(SUM_TIMER_WAIT / 1e12) AS seconds, COUNT_STAR AS times, ROUND(AVG_TIMER_WAIT / 1e9, 2) AS ms_each,
       SCHEMA_NAME AS db, LEFT(DIGEST_TEXT, 120) AS query
FROM performance_schema.events_statements_summary_by_digest
WHERE SCHEMA_NAME LIKE 'acore%' ORDER BY SUM_TIMER_WAIT DESC LIMIT 15;
```

**The largest tables**

```sql
SELECT table_schema AS db, table_name AS name, table_rows AS about_rows,
       ROUND((data_length + index_length) / 1024 / 1024) AS mb
FROM information_schema.tables WHERE table_schema LIKE 'acore%'
ORDER BY data_length + index_length DESC LIMIT 15;
```

**The last updates of the database of the bots**

```sql
SELECT name, state, timestamp FROM acore_playerbots.updates ORDER BY timestamp DESC LIMIT 10;
```

**What MySQL does now**

```sql
SELECT id, db, command, time AS seconds, state, LEFT(info, 100) AS query
FROM information_schema.processlist WHERE command <> 'Sleep' ORDER BY time DESC;
```

**Tables that are read and written most**

```sql
SELECT OBJECT_SCHEMA AS db, OBJECT_NAME AS name, COUNT_READ AS reads_, COUNT_INSERT AS inserts, COUNT_UPDATE AS updates,
       COUNT_DELETE AS deletes, ROUND(SUM_TIMER_WAIT / 1e12) AS seconds
FROM performance_schema.table_io_waits_summary_by_table WHERE OBJECT_SCHEMA LIKE 'acore%'
ORDER BY SUM_TIMER_WAIT DESC LIMIT 15;
```

**Queries that use no index**. They get slow in a large table

```sql
SELECT SCHEMA_NAME AS db, COUNT_STAR AS times, ROUND(AVG_TIMER_WAIT / 1e9, 1) AS ms_each, SUM_ROWS_EXAMINED AS rows_read,
       LEFT(DIGEST_TEXT, 100) AS query
FROM performance_schema.events_statements_summary_by_digest
WHERE SCHEMA_NAME LIKE 'acore%' AND SUM_NO_INDEX_USED > 0 ORDER BY SUM_ROWS_EXAMINED DESC LIMIT 15;
```

**Start to count again**, before a measurement. This one empties the counters of MySQL, all others only look

```sql
TRUNCATE performance_schema.events_statements_summary_by_digest;
```

**Is the memory for MySQL large enough?** Above 99 is good

```sql
SELECT ROUND(100 - 100 * SUM(IF(variable_name = 'Innodb_buffer_pool_reads', variable_value, 0)) /
       SUM(IF(variable_name = 'Innodb_buffer_pool_read_requests', variable_value, 0)), 2) AS percent_from_memory
FROM performance_schema.global_status;
```

**How many rows the tables of the bots have**

```sql
SELECT table_name AS name, table_rows AS about_rows, ROUND((data_length + index_length) / 1024) AS kb
FROM information_schema.tables WHERE table_schema = 'acore_playerbots' ORDER BY table_rows DESC;
```

**Does MySQL keep a copy of every change?** `log_bin = OFF` is faster and saves disk space. When it is ON, `SHOW BINARY LOGS;` tells how large they are

```sql
SHOW VARIABLES LIKE 'log_bin';
```

**How many connections MySQL has**

```sql
SELECT user, db, COUNT(*) AS connections FROM information_schema.processlist GROUP BY user, db;
```

**Accounts with extra rights**

```sql
SELECT a.username, g.gmlevel, g.RealmID FROM acore_auth.account_access g JOIN acore_auth.account a ON a.id = g.id;
```
