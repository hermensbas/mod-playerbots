# Addons

Addons run in your game client. You need none of them: every bot also listens to [commands](Playerbot-Commands.md) in the chat.

## MultiBot: buttons for your bots

It comes with the bots, in the folder [`add-ons/multibot`](../add-ons/multibot/README.md). Every button writes the command for you.

1. Copy that folder to `Interface\AddOns` in the folder of your game, and name it `MultiBot`.
2. Start the game. At the character screen, *AddOns* shows MultiBot.
3. In the game: hold the mouse on a button to read what it does.

**How the clicks work**

```
 the menu is closed                       the menu is open

                                             [ Guard  ]
                                             [ Stay   ] <- Right-Click: this one above the button
    [ Stay   ] <- Left-Click: they stay      [ Follow ]
        |                                        |
    ( Orders ) <- Left-Click: the menu       ( Orders ) <- Left-Click: closes it
```

- **Left-Click on a round button** opens its menu. **Left-Click on a square button** does something.
- **Right-Click in the menu** keeps that thing above the button. From then on one Left-Click is enough.

**What you can do with it**

| Button | What |
|---|---|
| Raid icons | Puts a skull, a moon and so on on your target, and tells the group what to do with it. Right-Click on an icon: write your own order |
| Attack, flee, orders, formation, summon | For everybody, or only for tanks, healers ... |
| Scroll | Your bots. Left-Click on a bot: logs it in, or opens its own buttons. Right-Click: logs it out |
| Group, equipment, loot, quests | Drink, repair, who takes what, take and share quests |
| New bots | Makes a bot of a class |
| Question mark | For a game master: shows what the server and the bots do, and why |
| Gear | Raid planner, stats, options. Drag it with the right mouse button to move the bar |

The language, the size and more: in the options of the game, *Interface*, *AddOns*, *MultiBot*. Everything else is in
[its own page](../add-ons/multibot/README.md).

**A newer version?** Close the game, delete the old folder, and copy the new one. Do it each time you update the server.

**You had another MultiBot?** Delete its folder first. The original is by [Macx-Lio](https://github.com/Macx-Lio/MultiBot). Ours is made
from it, for the commands of our bots.

**The server needs nothing extra.** Do not take an addon that asks for another server module, such as "MultiBot Chatless": our server does not have it.

## Other addons

| Addon | What it does |
|---|---|
| [Playerbot Manager](https://github.com/Lichborne-AC/PlayerbotManager) | Shows the gear of your bots and who is in your raid. By Jared |
| [CompactRaidFrame](https://gitlab.com/Tsoukie/compactraidframe-3.3.5) | Small frames for all members of a raid |
| [DBM](https://github.com/Zidras/DBM-Warmane) | Warnings and timers for bosses |
