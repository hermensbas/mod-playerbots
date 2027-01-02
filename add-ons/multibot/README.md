# MultiBot

Buttons for your bots, so that you do not have to type their [commands](../../wiki/Playerbot-Commands.md). An add-on for the
game client 3.3.5a. It needs nothing else: no other add-on, and nothing extra on the server.

## Install

1. Copy this folder to `Interface\AddOns` in the folder of your game, and name it `MultiBot`.
2. Start the game. At the character screen, *AddOns* shows MultiBot.

**Update:** close the game, delete the old folder, and copy the new one. `/reload` does not find new files, and then buttons are
missing. **From another MultiBot:** the same. Your windows are then back at their first place.

## Use

**It works the same everywhere:** Left-Click on a round button opens its menu, and Left-Click on a square one does something.
Above each round button is one slot with the thing that you use most. The menu opens at the same place, and Right-Click in the
menu puts something else in the slot.

```
 the menu is closed                       the menu is open

                                             [ Guard  ]
                                             [ Stay   ] <- Right-Click: this one in the slot
    [ Stay   ] <- Left-Click: they stay      [ Follow ]
        |                                        |
    ( Orders ) <- Left-Click: the menu       ( Orders ) <- Left-Click: closes it
```

| Where | Left-Click | Right-Click |
|---|---|---|
| Round button | Opens or closes the menu | The same |
| In a menu | Does it now | Puts it in the slot and closes the menu |
| Slot above the button | Does it | Opens the menu |

In the menu, a yellow check mark shows what is in the slot. Your choices are saved for each character. The raid icons, the
list of your bots and the gear have no slot. In the bar of a bot there is no room for slots, so there the round button
itself becomes your choice, for that bot only: Left-Click does it, and Right-Click opens the menu. Right-Click on the same thing
in the menu a second time takes it back.

- **Lit is on, gray is off.** Left-Click changes it. Orders such as *Stay* get a border when you choose them.
- **Hold the mouse on a button** to read what it does.
- **Move the bar:** hold the right mouse button on its last button, the gear, and drag. Other windows: at their picture.

### The bar, from left to right

| Button | What |
|---|---|
| Raid icons | Left-Click on an icon puts it on your target, and sends its text to your group. **Right-Click on an icon in the menu: write your own text**, such as an [order for the bots](../../wiki/Playerbot-Commands.md#5-fight). A `;` is between two orders |
| Attack, flee | Everybody, or one role |
| Orders | Follow, stay, guard, and more |
| Formation | How they walk with you |
| Summon | They come to you |
| Scroll | Your bots, see below |
| Group | What they do now: drink, revive, buffs |
| Equipment | Repair, sell, better items |
| Loot | What they take, and how they roll |
| Quests | Yours, and those of the bots |
| New bots | A new bot of a class, and new equipment for it |
| Question mark | Developer, see below |
| Gear | Raid planner, places on the ground, automatic release, stats, quest rewards, options |

### Your bots

Left-Click on the scroll shows the list. Left-Click on a bot logs it in, or opens and closes its own bar. Right-Click logs
it out. In the bar of a bot, the strategies of its class are to the left. To the right is how it fights, its own way (quests,
fishing ...), questions, and its bags, spells, talents and builds.

Something is not right? Left-Click on the clock above the list: the add-on asks all bots again.

### Developer

For a game master who wants to see what happens. *Debug* and *Force RPG* are for the targeted bot, or for your whole group.

**Not in a group?** When the server plays your own character (`.playerbots bot self`, only for an admin), all orders go to
your character then.

| Column | What |
|---|---|
| Show | Server info, the random bots, the zones, the auction house, distance, location |
| Travel | The travel nodes and their links, as lights in the world |
| Debug | The bot tells what it does and why: *Debug: move*, *Debug: spell* ... One click is on, the next one is off. The lowest button is off for all |
| Force RPG | From now on only this: *Force RPG: goFish*. The names are those of the [settings](../../conf/playerbots.conf.dist). Another click ends it, and the lowest button too. The light shows what is on |

### Options

In the options of the game: *Interface*, *AddOns*, *MultiBot*. Or type `/mbopt`. There are the language, the size of the bar and
how fast the add-on sends. The button at the minimap, or `/mb`, shows or hides everything.

### What it sends by itself

Almost nothing. The add-on asks a bot only when you open something that shows it: the bar of the bot, the question mark, the
spells, the raid planner. The lights are right about a second later.

- When you log in, or when your group changes, it asks the server which bots you have. Nobody sees that.
- *Auto-Release* and *Auto-Stats* work without a click. They are off until you switch them on, in the options or in the menu of
  the gear.

## Add a language

1. Copy `locales/enUS.lua` to a file with the name of your language, such as `itIT.lua`.
2. Change `enUS` in the first line to that name, and `English` below it. Translate the texts. Keep the words in capitals, such as `NAME`.
3. Add the file to `MultiBot.toc`, next to the other languages.

There is no code to change. A text that you leave out stays English.

## Is it up to date?

The add-on and the bots belong together. **You update the server? Copy this folder again too.** A bot does not say anything when it
does not know a command, so an old add-on has buttons that do nothing.

You changed a command of the bots yourself? This tells you what the add-on does not know yet:

```bash
python3 tools/multibot/compare.py
```

The code is explained in [MultiBot for developers](../../.agents/docs/systems/multibot.md).

## Thanks

[Macx-Lio](https://github.com/Macx-Lio/MultiBot) made this add-on. [Wishmaster117](https://github.com/Wishmaster117) for maintaining the project.
