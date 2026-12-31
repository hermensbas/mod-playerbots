# Is the add-on in step with the module?

```bash
python3 tools/multibot/compare.py
```

It compares `add-ons/multibot` with the commands and strategies of the module. No server and no game are needed.

| It says | What to do |
|---|---|
| `no such command`, `has no strategy` | The name changed or is gone. Change it in the add-on: a bot ignores a name that it does not know, and tells nobody |
| Commands and strategies without a button | Only for information. Most of them need no button. See something new that players want? Add it |
| `OK` | Every command of the add-on exists |

It cannot see a changed answer of a bot, or a changed word after a command. For those: [how to keep the add-on up to
date](../../.agents/docs/systems/multibot.md#keep-it-up-to-date).
