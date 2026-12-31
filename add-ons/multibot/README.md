# MultiBot

Buttons for your bots, so that you do not have to type their [commands](../../wiki/Playerbot-Commands.md). An add-on for the
game client 3.3.5a. It needs nothing else: no other add-on, and nothing extra on the server.

## Install

1. Copy this folder to `Interface\AddOns` in the folder of your game, and name it `MultiBot`.
2. Start the game. At the character screen, *AddOns* shows MultiBot.

**Update:** delete the old folder first, and then copy the new one. **From another MultiBot:** the same. Your windows are
then back at their first place.

## Use

| Where | What |
|---|---|
| Button at the minimap, or `/mb` | Shows or hides everything. Right-Click, or `/mbopt`: the options |
| Scroll in the bar | Your bots. Left-Click logs one in, or opens and closes its own bar. Right-Click logs it out |
| Bar of a bot | To the left the strategies of its class. To the right how it fights, its own way (quests, fishing ...), questions, and its bags, spells, talents and builds |
| Left part of the bar | Attack, raid icons, stay, follow, guard, flee, formation, pets, and new bots |
| Right part of the bar | Quests, orders for the group, equipment, loot and rolls, and commands for a game master |
| Gear in the bar | Raid planner, places on the ground, automatic release, stats, quest rewards, options |

- **A lit button is on.** Hold the mouse on a button to read what it does.
- Drag a window with the right mouse button.
- Something is not right? Right-Click on the scroll: the add-on asks all bots again.

## Add a language

1. Copy `Locales/enUS.lua` to a file with the name of your language, such as `itIT.lua`.
2. Change `enUS` in the first line to that name, and translate the texts. Keep the words in capitals, such as `NAME`.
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

[Macx-Lio](https://github.com/Macx-Lio/MultiBot) made this add-on. [Wishmaster117](https://github.com/Wishmaster117) made it much
larger, and zeb139, St0ny, dillyns, Trimitor, EddyMRA and Dustin Hendrickson helped. This is our version of it, for the
commands of this module.

The licence of this folder is the [GPL 3.0](LICENSE), as for the original.
