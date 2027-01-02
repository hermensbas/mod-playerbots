# Bots and the core: packets, threads, memory

Read this before you write C++ that touches anything beside the bot itself. Most crashes of this module came from what
is in this document.

**In short:**

1. A bot thinks in the update of its map. There it may touch only this map.
2. What belongs to the whole server changes only in the world thread: groups, guilds, mail, auctions, login, logout.
3. Between two turns keep an `ObjectGuid`, never a pointer.
4. After a call that can delete something, look it up again.

## A client, and a bot

A player clicks. The client sends a packet with an opcode (`CMSG_...`), the core does the work, and answers with other
packets (`SMSG_...`). A bot is the same `Player` with a `WorldSession`, only without a client and without a socket.

```
player:  client ─ CMSG ─> network thread ─> queue of the session ─> handler ─> the core ─ SMSG ─> client
bot:     action ─────────── one of the four ways below ──────────> handler ─> the core ─ SMSG ─> hook ─> trigger
```

| | Player | Bot |
|---|---|---|
| Who decides | A person | The engine (`PlayerbotAI::UpdateAI`) |
| Who empties the queue of the session | The core (`WorldSession::Update`, needs a socket) | The module, in the world thread (`PlayerbotHolder::HandleBotPackets`) |
| Who reads the answers | The client | The hook `OnPacketSent` makes a trigger of it: `SMSG_GROUP_INVITE` becomes "group invite" |
| Who sends what the client sends by itself | The client: "I am there" after a teleport, area triggers, the end of a movement | The module, for example `HandleTeleportAck`. Forget it, and the bot hangs |
| Checks against cheating | The handler | The same handler, so use it: it checks range, money, room in the bags |

**The answer never comes back as a return value.** After a handler look at the state (did the money go down, is the
item there), or react to the packet with a trigger.

## The threads

- **Network threads** only take packets from the sockets and put them in a queue.
- **One world thread** runs everything that is not a map.
- **A pool of map threads** (`MapUpdate.Threads`: 1 in the core, 8 in ours; for owners:
  [core-performance-config.md](../../../wiki/core-performance-config.md)). There is no thread for each map. Each map
  is a job, and a free thread takes the next job (`MapUpdater`).
  - One continent is **one** job, with all its zones. Each dungeon, raid and battleground is a job of its own, for each
    copy.
  - A map is never updated by two threads at the same time. But the next update can run in another thread, so nothing
    may depend on "my thread".
  - The search of the dungeon finder is a job too. It runs **beside** the maps.
- **The world thread waits** until all maps are done. So the world thread and the maps never work at the same time.
  That is why it may touch everything, and why everybody waits for it.

One update of the world:

```
world thread   auctions, sessions of the players (their thread-unsafe packets), logout
map threads    all maps side by side:  packets that are safe -> Player::Update -> OnPlayerAfterUpdate -> a bot thinks
world thread   creatures and objects that are gone get deleted
world thread   groups, battlegrounds, dungeon finder, answers of the database
world thread   the module: packets of the bots, WorldThread::Update, the managers
```

## Four ways to the core

Take the first one that fits.

| | Way | Runs | For |
|---|---|---|---|
| 1 | Call the core: `botAI->CastSpell(...)`, `bot->GetMotionMaster()` | Now, in the map | The bot itself, and its map |
| 2 | Call the handler: `bot->GetSession()->HandleGossipHelloOpcode(packet)` | Now, in the map | What a client would click, on this map |
| 3 | Queue the packet: `bot->GetSession()->QueuePacket(packet)` | Later, in the world thread | A handler that touches more than this map |
| 4 | Give the work away: `RunActionInWorldThread`, `RunInWorldThread` | Later, in the world thread | Several steps, or work without an opcode |

**Which one for a handler?** `Opcodes.cpp` in the core says it for each opcode:

| In `Opcodes.cpp` | The core runs it | A bot may call it (way 2) |
|---|---|---|
| `PROCESS_THREADSAFE` (88) | In the map | Yes |
| `PROCESS_INPLACE` (377) | Where it comes first, map or world | Read the handler: only when all it touches is on this map |
| `PROCESS_THREADUNSAFE` (261) | Only in the world thread | No: way 3 or 4 |

With way 3 and 4 the work is not done yet when the function returns. Do not read the result in the same turn.

### The world thread: `src/common/WorldThread`

`WorldThread::Add` puts a function in a list with a lock. `WorldThread::Update` runs the list, once in each update of
the world. An action begins with one line:

```cpp
if (botAI->RunActionInWorldThread(getName(), event))
    return true;  // Was in a map thread. The same action runs again in the world thread.
```

The engine asks `isUseful` again there, so never roll the dice in it. Or only a part of the work:

```cpp
botAI->RunInWorldThread([targetGuid](Player* bot)
{
    // It runs later: look everybody up again, and somebody can be gone.
    if (Player* target = ObjectAccessor::FindPlayer(targetGuid))
        ...
});
```

Use it when you need it, and keep it short: while it runs, all maps wait. Reading what never changes, such as the
templates of items and quests, needs no thread of its own.

## Who owns what, and when it is gone

| Object | Belongs to | It is gone |
|---|---|---|
| Creature, gameobject | Its map | After the update of all maps, or when its grid unloads. So a pointer is good for this turn, not for the next |
| `Player` | The map where it is now. After a teleport to another one: that map | At the logout, in the world thread |
| `Item` | Its player | **At once**, when it is destroyed, sold, stacked together, mailed or traded away (`Item::SetState` deletes a new item immediately) |
| `Spell`, `Aura` | Its caster or target | At any cast, hit, death or removal |
| Group, guild, arena team, channel, auction, mail | The world thread | There, at any moment |
| `PlayerbotAI`, `PlayerbotMgr` | The player (`Player::CustomSlots`) | Together with it |
| Tables of a manager | Everybody | Never, when they are made once and only read after that. Everything else needs a lock |

## The AI lives on its player

The AI of a bot is not in a list of the module. It sits on the player itself, in a place that we added to the core:

```cpp
std::array<std::unique_ptr<DataMap::Base>, 2> CustomSlots;    // Player.h of our core
player->CustomSlots[SLOT_BOT_AI] = std::make_unique<PlayerbotAI>(player);     // PlayerbotsMgr::AddPlayerbotData
```

So the AI is part of the life of its player: the player owns it, and it ends with the player. Nobody has to keep a list
right.

| | A list by GUID (before) | `Object::CustomData` | `Player::CustomSlots` (now) |
|---|---|---|---|
| Finds the AI | A search, with a lock | A search by name, each time | At once, no search and no lock |
| The player is gone | The entry stays until somebody removes it | Gone too | Gone too |
| Two objects of one character for a moment | Both get the **same** AI, and two maps update it: a crash | Each has its own | Each has its own |

The third line really happened: a bot in a teleport was loaded a second time, and the server stopped with a
"double-free".

- **Ask for it with `GET_PLAYERBOT_AI(player)`,** each time, and check for `nullptr`: a real player has none. Slot 0 is
  the AI, slot 1 the `PlayerbotMgr` with the bots of a player.
- **The end:** `OnDestructPlayer` runs while the player still exists. There the lists of the module forget the player,
  and then both slots are emptied. A list that you add must forget the player there too.
- **The AI may keep a pointer to its own bot,** because it cannot live longer. To every other player: only the GUID.
- **Data of one bot goes into its AI** (a value, `rpgInfo`), never into a table by GUID in a manager.
- For a real player nothing changes: 16 bytes, and nothing reads them.

## Five ways to crash, and how to prevent them

**1. A dangling pointer:** the object is gone, the pointer still shows where it was.

```cpp
Player* target;                    // a member of an action: wrong, the player can log out before the next turn
ObjectGuid targetGuid;             // right

Unit* target = botAI->GetUnit(targetGuid);     // each turn again, and only on this map
if (!target)
    return false;
```

"Is it still in the world?" does not help: that question reads the same dead memory. It happened with players that
logged out, with the player of a bot, and with lists of items after a sale: the sale put stacks together, and half of
the list was gone. Collect ids or GUIDs first, then work, and look up each one again.

The core keeps such pointers too. The target of a spell that somebody casts (`m_targets.GetUnitTarget()`) can have left
during the cast. Compare or look up `m_targets.GetUnitTargetGUID()`.

**2. Two threads on one object:** a bot touches something on another map, while the thread of that map changes it.

```cpp
Player* member = ref->GetSource();
if (!botAI->IsSafe(member))        // the same map and copy, and not in a teleport
    continue;
```

It happened with every loop over a group: auras, spells, items and targets of a member on another map. `FindPlayer`,
`GetMaster` and the members of a group can be anywhere. `GetUnit`, `GetCreature` and `GetPlayer` of `PlayerbotAI` only
find what is on this map.

**3. A shared table without a lock:** two bots fill it, or one fills it while another one reads. Make it once at the
start, or as a `static` inside a function (C++ makes that safe), and only read it after that. When it must change, it
needs a mutex, and that mutex must be one for all, not one for each call.

**4. One object too many, or gone in the middle of its own work:** the same character loaded twice, or a chat command
that logs out the bot while the chat code still uses it. Login and logout run in the world thread, after the code that
asked for them.

**5. A number or a text that nobody checked:** it comes from a player, the settings or the database.

- **What a player types is read before anybody asks who may give orders** (`ChatFilter`). Never use such a number for a
  loop, a size or an index. The whisper `@group1-2,1--1 x` gave a loop to four billion, so every player could stop the
  server.
- `urand(1, 0)` ends the server: the core has an `ASSERT` for it. Put two numbers in order first, and ask the setting
  that switches the feature off.
- `sscanf` gives 0 when it finds no number, not -1, and then the variable was never filled. Ask `== 1`.
- A command is a whole word. By its beginning "level" also fits "levelup", and the rest counts as a name.
- An empty text is found in every text: `find("")` is 0. With an empty separator a function called itself for ever.
- The settings can name a quest, a spell or an item that does not exist. Check for null.

## What the map does for a bot

Since 2027-01-01 our core does less for bots, and least for a paused one. All of it asks `WorldSession::IsHeadless()`
first: a player with a game client gets everything as before.

| What | For which bots | Where in the core |
|---|---|---|
| Creatures and objects that only paused bots see are not updated | Paused | `Player::SetKeepsSurroundingsActive`, `Map::Update`, `Creature::IsUpdateNeeded` |
| The bot itself gets 4 updates in a second, its pet too | Paused | `WorldObject::UpdateOrRest`, `GetUpdateInterval` |
| Creatures that stand or wander, chairs and signs get 1 to 4 updates in a second, patrols 4 | Where no client is near | `Creature::GetUpdateInterval`, `GameObject::GetUpdateInterval` |
| No blocks for new, changed and gone objects | All | `Object::BuildFieldsUpdate`, `Player::UpdateVisibilityOf`, `VisibilityUpdateBatch` |

- **The module says when:** `BotActivity::UpdatePeace` switches the surroundings off in a pause, and back on before the
  bot does anything. It also sets `UNIT_FLAG_IMMUNE_TO_NPC`, so that no creature attacks a paused bot.
- **The time adds up.** An update that comes later gets the whole time since the last one. So read the `diff`, and never
  count updates.
- **Do not count on these packets for a bot:** `SMSG_UPDATE_OBJECT`, `SMSG_DESTROY_OBJECT` and `SMSG_AURA_UPDATE_ALL`. A
  few still come (a ship, an object that is removed), most do not. Who sees whom is right as before: ask `HaveAtClient`
  or the state itself.
- **A bot that wakes up looks around once, also when it stands still** (`UpdateObjectVisibility(true)`). Without the
  force, the map skips the look of somebody who did not move, and the creatures around the bot go on resting.
- **Near a client each object needs each update** (`WorldObject::IsNearClient`), or a player sees creatures that move in
  jerks.
- Always each update: a fight, an event or a spell, active objects, summons, dungeons, raids and battlegrounds.

## Before you push

- [ ] No pointer to a player, creature, object or item in a member or a value.
- [ ] Each loop over a group asks `IsSafe`, or needs only the GUID.
- [ ] After selling, destroying, looting, trading or logging out: nothing from before is used again.
- [ ] No `THREADUNSAFE` handler from a map. `apps/codestyle/codestyle-cpp.py` finds the usual ones.
- [ ] A lambda for the world thread takes copies and GUIDs, no `this`, no pointers, no references.
- [ ] No database query that waits (`Query`) while a bot thinks: the whole map waits. Use `AsyncQuery`.
- [ ] What happens when the bot teleports, dies, or logs out between the two halves?
- [ ] A number from the chat, the settings or the database is checked before a loop, an index or `urand` uses it.

## It crashed

How you find the mistake, step by step: [after a crash](../debugging.md#after-a-crash).

## Our core

It is AzerothCore with a small number of changes, each a commit with its explanation. The three that this module cannot
do without: `Player::CustomSlots`, the hook `CanCalculatePath`, and `Player::SetKeepsSurroundingsActive`. So a push of
the core goes before one of the module.

- **New work goes to the branch `development`,** in the core and in the module. Only what is tested goes to `master`. The
  two branches belong together: the module of `development` does not compile with the core of `master`.
- **Arena:** AzerothCore wants a player next to the battlemaster. Our core lets a player without a client sign up from
  everywhere on the map, or nobody would play against a real player (`HandleBattlemasterJoinArena`).
- **Follow AzerothCore:** merge, no rebase, so no force push. Read `doc/changelog/master.md` of the core first: it says
  what breaks. Our changes to the walking maps are in `src/common/Navigation/TileRepairs`, so that the conflicts stay
  small.
