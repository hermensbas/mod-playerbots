# MultiBot, the add-on

`add-ons/multibot/` is an add-on for the game client 3.3.5a, in Lua 5.1. The server does not use it. How a player uses it is in
[its readme](../../../add-ons/multibot/README.md).

**It only talks in the chat.** It sends the same commands as a player, and reads the answers of the bots.

## You change a command or an answer?

The add-on knows these. Change it in the same commit:

- the names of chat commands, strategies and builds, in `ui/Strategies.lua`, `ui/BotBar.lua` and `ui/Bar.lua`
- **answers of bots:** `Strategies:`, `=== Inventory ===`, `=== Spells ===`, `Ignored spell list`, `Glyphs:`,
  `My current talent spec is:`, the lines of `talents spec list`, `stats`, `who`, `quests` and `los gos`, `[PVP]`, and
  "Meet me at the graveyard"
- **answers of the server:** `Bot roster:`, `add: Name - ok`, `remove: Name - ok`, `SelfBot is now active.`

These texts stay English on the server, or the add-on must know every language of them.

## Keep it up to date

**The add-on is in step with the module up to `cd754deb6`.** Look only at what came after it:

1. `python3 tools/multibot/compare.py`. Repair every error. It also lists the commands that have no button.
2. Read what changed for players:
   `git log -p <commit above>..HEAD -- wiki/Playerbot-Commands.md wiki/Playerbot-Strategies.md`
3. Read what changed in the commands and their answers:
   `git log --oneline <commit above>..HEAD -- src/bot/behaviour/social/order src/bot/base/context src/command`
   and the actions behind them. Compare each answer in the list above with the code that writes it.
4. New and useful for a player? A line in the list where the player looks for it, and a text in `locales/enUS.lua`.
   Not every command needs a button: debug, the guild bank and commands with many words are better typed.
5. New talents, glyphs or tameable creatures: `data/`. The talents must have the order of
   `PlayerbotAIConfig::ParseTempTalentsOrder`: by row, then by column.
6. Put the new commit at the top of this part, and a new number in `MultiBot.toc`: `## Version`.

**The original** is from [Macx-Lio](https://github.com/Macx-Lio/MultiBot), and has stopped. Another one, "MultiBot-Chatless", needs
an extra module on the server: take ideas from it, never its way to talk with the server. Ours is written again, so a commit
of theirs does not fit any more.

**Test it in the game.** A computer can check the names, but not how it looks: log in, open every window, and look at the
bars of a few classes.

## Where is what

| Folder | What |
|---|---|
| `core/` | Frames, buttons, windows, timers, chat, the bots (`Bots.lua`), and who gets which message (`Events.lua`) |
| `ui/` | One file for each window or part of the bar |
| `data/` | Only tables: talents, glyphs, pets |
| `locales/` | Only texts, one file for each language |

## Rules

- **Only what gives a bot an instruction:** what to do, when, and how to behave. No tools for a game master, except in the menu
  Developer (`ui/Developer.lua`), where the titles have the names of the module: *Debug: move*, *Force RPG: goFish*.
- **KISS.** Every button is always there, at the same place. No button appears only under a condition.
- **Show what the bot says, not what the player clicked.** A bot ignores a strategy that it does not know, and tells nobody.
- **Both mouse buttons open a menu** (`Button:setMenu`). A round button gives no order of its own: every order stands in the
  menu, and the one that the player uses most in the slot above the button. Right-Click on something in a menu puts it there
  (`Button:addSlot`, `Button:allowDefaults`). A slot is never empty: `ui/Bar.lua` has the first choice of each menu. No slot:
  the raid icons, the list of bots and the gear.
- **Round opens a menu, square does something** (`Button:makeRound`, which every `Frame:addMenu` uses). A gold line goes from
  the round button to what stands above it (`Button:addLine`): the slot, or the open menu at the same place. The client cuts
  the picture round itself, so it needs a picture of 64 x 64.
- **Each menu button has a picture of its own,** not one of something in its menu, and not that of another menu button. The
  only exception is the star of the raid icons.
- **Only settings that differ from their default are saved,** so a new default reaches all players (`core/Settings.lua`).
- **Lazy.** Ask a bot only for what the player sees now (`Bot:needStrategies`), or when a window opens. At a login, or when a
  bot joins, only `bot list` to the server. What works without a click is off at first, and stands in the options.
- **Each file in `ui/` is one function,** `MultiBot.whenReady(function() ... end)`: the client reads the saved settings only
  after it has run all files.
- **A new button is a line in a list.** Each class has its list in `ui/Strategies.lua`.
- **A new text** goes in `locales/enUS.lua`, and in the other languages when you can. No text in the code.
- **A window that reads answers** has `read(bot, text)`, and returns true when the text was for this window.
- **Send only with `core/Chat.lua`.** The server mutes a player who sends too many messages at once.
- **Orders that change a bot go only to bots,** never to a real player in the group: `Bots:tellGroup`.
- Only functions that the client 3.3.5a has. Many add-ons on the internet are for newer clients.
- In a fight the client does not let you show, hide or move a button that casts a spell: `MultiBot.afterFight`.
