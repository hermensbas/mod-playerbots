# Overview

How our bots work, in one picture of the folders: what is where, and what it is for.

```text
src/
├─ bootstrap/                   BORN. Makes a bot and brings it into the world
│  ├─ generator/                gives it a name and a face, then talents, spells, gear and food for its level
│  └─ login/                    logs bots in and out, and keeps the bots of one player together
│
├─ heartbeat/                   ALIVE. Each update of the server is one beat: "bot, it is your turn"
│  └─ population/               keeps the world filled: how many bots, of which level, and where
│
├─ bot/                         THINKS. What a bot does with its turn
│  │
│  ├─ base/                     the machine. It knows nothing about the game, it only knows how to choose
│  │  ├─ engine/                asks all triggers "is it time?", and runs the most important action
│  │  ├─ strategy/              a set of rules that you switch on or off: "when this, do that"
│  │  ├─ trigger/               WHEN: "my health is low"
│  │  ├─ action/                WHAT: "eat something"
│  │  ├─ value/                 a FACT, remembered for a moment: "my health is 30%"
│  │  ├─ context/               the phone book: finds the code that belongs to the name "eat"
│  │  └─ sense/                 eyes and ears: who is near, how far, am I behind it
│  │
│  ├─ pathgenerator/            FINDS THE WAY, over the map of all ground where somebody can walk
│  │  ├─ bot/                   for a bot, now: fast, because thousands of them ask all the time
│  │  └─ travelnode/            for everybody, one time: slow and exact, along the roads, as a human walks
│  │
│  ├─ behaviour/                what EVERY bot can do
│  │  ├─ movement/              how to get somewhere, never why
│  │  │  ├─ follow/             follow a player, stay, guard, stand in formation
│  │  │  ├─ path/               jump, swim, flee, get unstuck
│  │  │  └─ travel/             long journeys: mounts, flight masters, ships, portals
│  │  ├─ combat/                everything about a fight
│  │  │  ├─ target/             whom to attack, whom to leave alone
│  │  │  ├─ attack/             pull, wait for the tank, attack or stay passive
│  │  │  ├─ spell/              heal, buff, cure, and which spells to skip
│  │  │  ├─ survival/           eat, drink, use potions, die and come back
│  │  │  ├─ pet/                tame a pet and give it orders
│  │  │  └─ pvp/                duels, arenas, enemy players
│  │  ├─ item/                  everything about things
│  │  │  ├─ inventory/          what is in the bags, and what is it worth to me
│  │  │  ├─ equipment/          wear what is better, glyphs, poisons and oils
│  │  │  ├─ loot/               take what lies there, roll for it, open locks
│  │  │  └─ trade/              vendors, repairs, mail, bank and auction house
│  │  ├─ activity/              what a bot does with its day
│  │  │  ├─ rpg/                chooses: quests, fight, explore, fish, rest at an inn
│  │  │  ├─ quest/              accept it, do it, hand it in
│  │  │  └─ profession/         learn, gather, craft, fish
│  │  ├─ social/                other people
│  │  │  ├─ order/              the commands of a player, and who may give them
│  │  │  ├─ chat/               talk, greet, emotes, and the AI chat when you switch it on
│  │  │  ├─ group/              invite, join, leave, dungeon finder
│  │  │  └─ guild/              guilds of bots, their bank and their work
│  │  └─ debug/                 look inside a bot: what does it think now
│  │
│  ├─ class/                    what only YOUR CLASS can do
│  │  ├─ deathknight/           diseases, runes and its ghoul
│  │  │  └─ strategy/           blood (tank), frost, unholy
│  │  ├─ druid/                 changes its body: bear, cat, owl, tree
│  │  │  └─ strategy/           balance, bear (tank), cat, restoration (healer)
│  │  ├─ hunter/                shoots, sets traps and has a pet
│  │  │  └─ strategy/           beast mastery, marksmanship, survival
│  │  ├─ mage/                  spells from far away, food and water for the group
│  │  │  └─ strategy/           arcane, fire, frostfire, frost
│  │  ├─ paladin/               blessings, shared out between all paladins of the group
│  │  │  └─ strategy/           holy (healer), protection (tank), retribution
│  │  ├─ priest/                shields, heals and shadow
│  │  │  └─ strategy/           discipline (healer), holy (healer), shadow
│  │  ├─ rogue/                 hides, saves combo points, uses poisons
│  │  │  └─ strategy/           assassination, combat, subtlety
│  │  ├─ shaman/                totems and shocks
│  │  │  └─ strategy/           elemental, enhancement, restoration (healer)
│  │  ├─ warlock/               curses and a demon
│  │  │  └─ strategy/           affliction, demonology, destruction
│  │  └─ warrior/               stances and rage
│  │     └─ strategy/           arms, fury, protection (tank)
│  │
│  └─ instance/                 what only counts in ONE PLACE
│     ├─ battleground/          flags, bases and towers
│     ├─ dungeon/               one folder for each dungeon: what is special about its bosses
│     │  ├─ ahnkahet/           Ahn'kahet: The Old Kingdom
│     │  ├─ auchenaicrypts/     Auchenai Crypts
│     │  ├─ azjolnerub/         Azjol-Nerub
│     │  ├─ cullingofstratholme/  The Culling of Stratholme
│     │  ├─ draktharonkeep/     Drak'Tharon Keep
│     │  ├─ forgeofsouls/       The Forge of Souls
│     │  ├─ gundrak/            Gundrak
│     │  ├─ hallsoflightning/   Halls of Lightning
│     │  ├─ hallsofstone/       Halls of Stone
│     │  ├─ hellfireramparts/   Hellfire Ramparts
│     │  ├─ magistersterrace/   Magisters' Terrace
│     │  ├─ maraudon/           Maraudon
│     │  ├─ mechanar/           The Mechanar
│     │  ├─ nexus/              The Nexus
│     │  ├─ oculus/             The Oculus
│     │  ├─ pitofsaron/         Pit of Saron
│     │  ├─ sethekkhalls/       Sethekk Halls
│     │  ├─ trialofthechampion/ Trial of the Champion
│     │  ├─ underbog/           The Underbog
│     │  ├─ utgardekeep/        Utgarde Keep
│     │  ├─ utgardepinnacle/    Utgarde Pinnacle
│     │  └─ violethold/         The Violet Hold
│     └─ raid/                  one folder for each raid. action/: one file per boss, util/: its helpers
│        ├─ blacktemple/        Black Temple
│        ├─ blackwinglair/      Blackwing Lair
│        ├─ eyeofeternity/      The Eye of Eternity
│        ├─ gruulslair/         Gruul's Lair
│        ├─ hyjalsummit/        Hyjal Summit
│        │  └─ util/
│        ├─ icecrowncitadel/    Icecrown Citadel
│        │  └─ action/
│        ├─ karazhan/           Karazhan
│        ├─ magtheridonslair/   Magtheridon's Lair
│        │  └─ util/
│        ├─ moltencore/         Molten Core
│        ├─ naxxramas/          Naxxramas
│        │  └─ action/
│        ├─ obsidiansanctum/    The Obsidian Sanctum
│        ├─ onyxiaslair/        Onyxia's Lair
│        ├─ rubysanctum/        The Ruby Sanctum
│        │  └─ action/
│        ├─ ruinsofahnqiraj/    Ruins of Ahn'Qiraj
│        ├─ serpentshrinecavern/  Serpentshrine Cavern
│        │  └─ util/
│        ├─ sunwellplateau/     Sunwell Plateau
│        │  ├─ action/
│        │  └─ util/
│        ├─ tempestkeep/        Tempest Keep
│        │  └─ util/
│        ├─ templeofahnqiraj/   Temple of Ahn'Qiraj
│        │  └─ util/
│        ├─ ulduar/             Ulduar
│        │  └─ util/
│        ├─ vaultofarchavon/    Vault of Archavon
│        ├─ zulaman/            Zul'Aman
│        └─ zulgurub/           Zul'Gurub
│
├─ command/                     the .playerbots commands of a player or an administrator
│  └─ perfmon/                  measures how long everything takes
├─ hook/                        the door to AzerothCore: here the server calls us
│  └─ worldthread/              brings work to the world thread
├─ repository/                  reads from the database and writes to it
├─ common/                      small tools that know nothing about bots: texts, time, JSON
└─ PlayerbotAIConfig            reads playerbots.conf, at the start and on a reload
```

**Go on:** [back to the first page](README.md) · [the map of the code, for developers](.agents/docs/architecture.md)
