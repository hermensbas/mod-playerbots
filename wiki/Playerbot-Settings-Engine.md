# The settings in detail: engine

> **Only for developers and advanced users.** All bots were tested with these numbers. A wrong one makes bots stand still, walk on without an end or stop fighting, or the server slow for all players. Is something wrong with your bots or your server? Look at the [speed](install-mod-playerbots-performance-and-config.md) first, or at [something does not work](Troubleshooting.md).

The details of the chapters 30 to 37 of `playerbots.conf`. What each setting does stands in the file itself. The other parts: [server](Playerbot-Settings-Server.md) · [levels and builds](Playerbot-Settings-Levels-and-Builds.md) · [auction house](playerbots-ah-config.md)

Change one number at a time, on a test server. When you are lost, delete the line from `playerbots.conf`: then the default counts again.

## 30. Dynamic reaction times

It is dynamic: a bot in a fight thinks often, a bot that nobody sees thinks seldom. An action can need a longer wait. On a walk a bot thinks again after at most 3 seconds.

A lower number does not make bots better: [what does not help](install-mod-playerbots-performance-and-config.md#what-does-not-help).

## 31. The manager of the random bots

It looks at each bot every 1 to 25 minutes: 5 times `MaxRandomBotReviveTime` of chapter 10. It only changes a bot that has nothing to do.

## 32. The search for a way

It has a page of its own: [how far one search reaches](playerbots-travelnode-system.md#how-far-one-search-reaches).

## 33. Waits

These are about how bots behave, not about speed.

| Setting | In detail |
|---|---|
| `GlobalCooldown` | A paused bot adds it to its pause |
| `RepeatDelay` | It is also the time between two chances for everything that bots do now and then, such as an emote |
| `ErrorDelay` | Only whole seconds count |
| `ReturnDelay` | After it a bot also looks for a new place to run to |

## 34. Distances and moving

For one bot you can change many of them with a whisper, see [`range`](Playerbot-Commands.md#4-move):

| Setting | For one bot |
|---|---|
| `LootDistance`, `GroupMemberLootDistance` | `range loot 40` |
| `FollowDistance`, `RaidFollowDistance` | `range follow 3`, `range followraid 8` |
| `SightDistance`, after the command `guard` | `range guard 30`: how far from its place an enemy may be |
| How far it casts and heals. Only shorter than in the game | `range spell 25`, `range heal 25` |

- **`AggroDistance`:** a tank also counts others this near to its target.
- **With `wander`** a bot may go `WanderMaxDistance` away from you, to an NPC around you.

## 35. Health, mana, area spells and buffs

These numbers decide when a bot heals, takes a potion, eats, drinks or runs away.

| Below | In percent | What a bot does |
|---|---|---|
| `CriticalHealth` | 25 | A healthstone or a healing potion, and the strongest spells, such as Lay on Hands and Ice Block. A random bot without a group runs away from creatures, when its mana is below `LowMana` too or it has no mana at all |
| `LowHealth` | 45 | Heals, a bandage when nothing hits the bot, and spells that keep it alive, such as Evasion and Deterrence |
| `MediumHealth` | 65 | Heals. Outside of a fight it eats |
| `AlmostFullHealth` | 85 | Small heals, such as Renew. Above this a healer starts no heal, and a ready check is good |
| `LowMana` | 15 | Spells that bring mana back, such as Evocation and Life Tap. Without a group a mana potion |
| `MediumMana` | 40 | In a group a mana potion. More spells for mana, such as Innervate and Mana Tide Totem |
| `HighMana` | 65 | The cheap ways to get mana, such as a mana gem and Divine Plea. Outside of a fight it drinks |

With `Cheat.Food = 0` a bot drinks below `MediumMana`, and can wait with food until `LowHealth`.

**`AvoidRingSpells`:** healers and ranged bots step away from an enemy that casts a spell on everybody around it. Only in dungeons and raids, only when the spell takes a good part of their health, and only when they can get out in time. At a boss with rules of its own, those rules decide.

**`ForceRebuff.OnReadyCheck`:** bots renew their buffs, and are ready after that.

## 36. Extra strategies

All names, and what they do: [all strategies](Playerbot-Strategies.md).

## 37. Logs and tests

How to read the log, and how to measure: [measure and find mistakes](advanced-measure-and-debug.md). The decisions of the bots are in the log with `Logger.playerbots=6` in `worldserver.conf`.
