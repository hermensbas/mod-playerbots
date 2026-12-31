#!/usr/bin/env python3
"""Compares the add-on in add-ons/multibot with the module: do both know the same commands and strategies?

- An error: the add-on sends a command, or a strategy for a class, that the module does not have. A bot ignores it.
- For information: the chat commands and strategies that have no button.

It only reads. It needs nothing but Python, no server and no game.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ADDON = ROOT / "add-ons" / "multibot"
REGISTRY = ROOT / "src" / "core" / "bot" / "brain" / "registry"

# PlayerbotAI understands these words itself, they are in no registry.
BUILT_IN = {"reset"}

# creators["aoe"] = &WarriorStrategyFactoryInternal::aoe;
CREATOR = re.compile(r'creators\["([^"]+)"\]\s*=\s*&(\w+)::')
TEXT = r'"([^"]+)"'

# Where the add-on sends a command: the functions of core/Chat.lua and core/Bots.lua, and the controls of a bar.
SENDERS = [
    re.compile(r'\b(?:tell|toGroup|toTargetOrGroup|tellGroup|toEachBot|forTarget)\((?:\w+ \.\. )?' + TEXT),
    re.compile(r'\bwhisper\([^,()]+, ' + TEXT),
    re.compile(r'\border\([^()]+, [\w.]+, ' + TEXT + r'\)'),
    re.compile(r'\baddOrder\(.+, ' + TEXT + r'\)$', re.M),
    re.compile(r'\bword = ' + TEXT),
]


def read_registry(files, kind=""):
    """The names that these files register, in the factories whose name contains "kind"."""
    names = set()
    for file in files:
        names |= {name for name, factory in CREATOR.findall(file.read_text(encoding="utf-8")) if kind in factory}
    if not names:
        sys.exit(f"Nothing found in {[str(file) for file in files]}. Did the files move?")
    return names


def read_addon_commands():
    """Each command that the add-on sends, and the file that does it."""
    commands = {}
    for file in sorted(ADDON.glob("core/*.lua")) + sorted(ADDON.glob("ui/*.lua")):
        code = re.sub(r"--.*", "", file.read_text(encoding="utf-8"))
        for sender in SENDERS:
            for command in filter(None, map(str.strip, sender.findall(code))):
                commands.setdefault(command, file.name)
    return commands


def find_strategies(code):
    """The strategies in a piece of ui/Strategies.lua: of toggle(icon, tip, "co", name, ...) and of { name, icon, tip }."""
    names = set()
    for arguments in re.findall(r'\btoggle\([^()]*?"(?:co|nc)", ([^()]*)\)', code):
        names |= set(re.findall(TEXT, arguments))
    return names | set(re.findall(r'\{ ' + TEXT + r', "', code))


def read_addon_strategies():
    """{ class: its strategies }, and those of every class under "all"."""
    code = re.sub(r"--.*", "", (ADDON / "ui" / "Strategies.lua").read_text(encoding="utf-8"))

    # What more classes have is in functions: local function aoe() return toggle(...) end
    helpers = dict(re.findall(r"^local function (\w+)\(.*?\)(.*?end)$", code, re.M | re.S))
    result = {"all": find_strategies(code[code.index("MultiBot.commonStrategies"):])}

    for name, block in re.findall(r"^    (\w+) = \{\n(.*?)^    \}", code, re.M | re.S):
        result[name] = find_strategies(block)
        for helper, body in helpers.items():
            for arguments in re.findall(rf"\b{helper}\(([^()]*)\)", block):
                result[name] |= find_strategies(body)
                if "..." in body or helper == "tank":
                    result[name] |= set(re.findall(TEXT, arguments))
    return result


def find_names(command, names):
    """The names that a command begins with: "co +aoe,?" begins with "co"."""
    return {name for name in names if command == name or command.startswith(name + " ")}


def is_known(command, triggers, actions):
    """"do feed pet" is the action "feed pet". Everything else is a chat command."""
    if command.startswith("do "):
        return command[3:] in actions
    return bool(find_names(command, triggers | BUILT_IN))


def main():
    """Prints the differences. The exit code is 1 when there is an error."""
    classes = {folder.name: list(folder.glob("*AiObjectContext.cpp")) for folder in (ROOT / "src" / "core" / "class").iterdir()}
    triggers = read_registry([REGISTRY / "ChatTriggerContext.h"])
    actions = read_registry([*REGISTRY.glob("*ActionContext.h"), *sum(classes.values(), [])])
    common = read_registry([REGISTRY / "StrategyContext.h"])

    commands = read_addon_commands()
    errors = [f"{file}: no such command: {command}" for command, file in commands.items()
              if not is_known(command, triggers, actions)]

    strategies = read_addon_strategies()
    for name, wanted in strategies.items():
        known = common if name == "all" else common | read_registry(classes[name.lower()], "Strateg")
        errors += [f"Strategies.lua: {name} has no strategy: {strategy}" for strategy in sorted(wanted - known)]

    used = set().union(*(find_names(command, triggers) for command in commands))
    print("Commands without a button:", ", ".join(sorted(triggers - used)))
    print("\nStrategies of every class without a button:", ", ".join(sorted(common - strategies["all"])))
    print("\n" + "\n".join(errors or [f"OK: the module knows all {len(commands)} commands of the add-on."]))
    sys.exit(bool(errors))


if __name__ == "__main__":
    main()
