# The settings in detail: levels and builds

The details of the chapters 22, 23, 28 and 29 of `playerbots.conf`. What each setting does stands in the file itself. The other parts: [server](Playerbot-Settings-Server.md) · [auction house](playerbots-ah-config.md) · [engine](Playerbot-Settings-Engine.md)

## 22. How many bots for each level

**The level of a bot decides in which zone it is.** So this table also decides how full each zone is.

```text
number of bots (4)  ──>  percent of each level (22)  ──>  zones for that level (23)
```

- **Bots that exist get another level too,** one after another, so that the server does not stand still: a check each 300 seconds, and then 10 bots each 15 seconds.
- **The sum is 100 for each side.** Each level stands in one range, and there are as many ranges as `NumRanges`.

**Example:** most bots at level 80, with three ranges. Delete or leave the other ranges, they do not count.

```ini
Playerbots.LevelBrackets.NumRanges = 3

Playerbots.LevelBrackets.Alliance.Range1.Lower = 1
Playerbots.LevelBrackets.Alliance.Range1.Upper = 59
Playerbots.LevelBrackets.Alliance.Range1.Pct   = 20

Playerbots.LevelBrackets.Alliance.Range2.Lower = 60
Playerbots.LevelBrackets.Alliance.Range2.Upper = 79
Playerbots.LevelBrackets.Alliance.Range2.Pct   = 20

Playerbots.LevelBrackets.Alliance.Range3.Lower = 80
Playerbots.LevelBrackets.Alliance.Range3.Upper = 80
Playerbots.LevelBrackets.Alliance.Range3.Pct   = 60
```

The same for `Horde`.

**Bots near your own level:** `Dynamic.UseDynamicDistribution = 1` and `Dynamic.RealPlayerWeight = 10`.

## 23. Levels of each zone

The name has the number of the zone. Without a line the levels in the code count, and those are the same as the defaults. To keep bots out of a zone: `0,0`.

## 28. How often each build

- **PvP builds** are 15% of a class together. Such a bot also has equipment with resilience and a trinket against stuns. For a server without them, set their `RandomClassSpecProb` to 0.
- **Healers while leveling** (`LevelingHealers`): as players do, most of them level with another build. A paladin, priest, shaman or druid chooses again at level 61, or at `RandomBotMaxLevel` when that is lower, with the chances of its class. So there are healers enough for dungeons and raids. A bot in the group of a player keeps its build.

The classes: 1 warrior, 2 paladin, 3 hunter, 4 rogue, 5 priest, 6 death knight, 7 shaman, 8 mage, 9 warlock, 11 druid.

## 29. The builds

Three lines make a build. To add one, take a number from 0 to 19 that the class does not use yet, and give it a chance in chapter 28.

| Line | What it is |
|---|---|
| `PremadeSpecName.<class>.<number>` | The name |
| `PremadeSpecGlyph.<class>.<number>` | The glyphs, as item ids: major 1, minor 1, major 2, minor 2, minor 3, major 3 |
| `PremadeSpecLink.<class>.<number>.<level>` | The talents at this level. Make them with the [calculator](https://www.wowhead.com/wotlk/talent-calc), and copy the last part of the address |

`PremadeHunterPetLink.<kind>.<points>` are the talents of the pets: 0 = Ferocity, 1 = Tenacity, 2 = Cunning, for pets with 16 and with 20 talent points.
