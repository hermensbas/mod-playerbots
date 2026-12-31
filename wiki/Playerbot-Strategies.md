# All strategies

A strategy is a way to behave that you can switch on and off for a bot. Bots choose the right ones by their talents, so most of the time you need none of these.

| Write | It does |
|---|---|
| `co ?` `nc ?` | Shows what is on: in a fight, and outside of a fight |
| `co +aoe` | On |
| `co -aoe` | Off |
| `co ~aoe` | Off when it is on, and on when it is off |
| `co +aoe,-threat` | Several at once |
| `co !` `nc !` | Back to normal |

`de` works in the same way, for a dead bot. The bot remembers what you change with `co` and `nc`.

- In a battleground a change counts only there. After it the bot has its old ones again.
- With another build (`talents`) it begins with the strategies of that build.

**On this page:** [In a fight](#in-a-fight-co) · [Outside of a fight](#outside-of-a-fight-nc) · [For one class](#for-one-class) · [Dungeons and raids](#dungeons-and-raids) · [Debug](#debug) · [Your own order of spells](#your-own-order-of-spells)

## In a fight (`co`)

**Whom it attacks**

| Strategy | What it does |
|---|---|
| `dps assist` | All attack the same enemy |
| `dps aoe` | Each attacks the enemy with the most health, for spells that hit many |
| `tank assist` | A tank takes enemies away from others |
| `focus` | Only one enemy, no spells that hit others |
| `mark rti` | Puts icons above enemies |
| `tell target` | Tells you its new enemy |
| `pull` `pull back` | A tank pulls from far, and comes back |
| `wait for attack` | Waits first. The command `wait for attack time 5` = 5 seconds |

Only one of the first three is on.

**What it uses**

| Strategy | What it does |
|---|---|
| `aoe` | Spells that hit many. Not next to an enemy that somebody put to sleep. In a raid it does not look for that |
| `cc` | Keeps enemies out of the fight |
| `boost` | Its strongest spells with a long cooldown, such as Heroism, Icy Veins and Adrenaline Rush. On by itself. `co -boost` = it saves them. Mage, shaman, druid, rogue, priest and warlock |
| `self heal` | A class that can heal does it for itself, when no healer of the group is near. On by itself for damage dealers in a group |
| `cure` | Takes poison, curses and so on away |
| `healer dps` | A healer also does damage |
| `offheal` | Druid (`cat`) and Paladin: does damage, and heals when it is needed |
| `save mana` | A healer saves mana |
| `threat` | Takes care not to get the enemy |
| `cast time` | No long spells on an enemy that is almost dead |
| `potions` `racials` `explosives` | Potions and bandages, the abilities of its race and its trinkets, and bombs |

**Where it stands**

| Strategy | What it does |
|---|---|
| `behind` | Behind the target |
| `tank face` | A tank turns the enemy away from the group |
| `avoid aoe` | Leaves dangerous ground. In dungeons and raids, healers and ranged bots also step away from an enemy that casts something like Fire Nova |
| `formation` | Keeps the distance of `disperse set` |
| `move from group` | Goes away from the group |
| `kite` | Runs away from an enemy that attacks it |
| `flee` | Runs when it cannot win. In a group a caster runs to its tank |
| `adds` | Goes back when more enemies could join |
| `survive` | Saves itself. On for bots that are alone |
| `passive` | Does nothing in a fight |

## Outside of a fight (`nc`)

**With you**

| Strategy | What it does |
|---|---|
| `wander` `follow` `stay` `guard` `runaway` | As the [commands](Playerbot-Commands.md#4-move). Only one of them is on |
| `return` | Comes back to the place where it was |
| `mount` | Rides when you ride |
| `food` | Eats and drinks |
| `loot` `gather` | Takes loot. Takes herbs and ore |
| `reveal` | Says which herb or ore is near, and shows it on the small map |
| `quest` or `accept all quests` | Hands in quests with you. The second one also takes every quest of an NPC |
| `buff` `cure` | Buffs you, and takes poison and so on away |
| `sit` | Sits down |
| `silent` | Tells you nothing |

**On its own**

| Strategy | What it does |
|---|---|
| `rpg` | Lives its own life: quests, cities, flights. `rpg jump` jumps on the way |
| `grind` | Looks for enemies |
| `aggressive` | Attacks every enemy near it |
| `attack tagged` | Also attacks what somebody else attacked first |
| `pvp` | Attacks enemy players |
| `avoid mobs` | Walks around enemies |
| `collision` | Does not stand inside others |
| `move random` | Walks around |
| `fish` | Fishes |
| `maintenance` | Its professions, its bags, and old quests |
| `group` `guild` `lfg` | Makes groups, works for its guild, uses the dungeon finder |
| `emote` `start duel` | Emotes and greetings. Asks for a duel |
| `call for help` | Says and shows it when its health or mana is low. Random bots, with `RandomBotTalk = 1` |
| `ai chat` | Talks with a language model, see `LLM` in `playerbots.conf` |
| `worldbuff` | Has the buffs of a raid |

Leave these on, a bot needs them: `nc` `default` `chat` `dead` `duel` `react` `ready check` `force rebuff` `rtsc` `focus heal targets`. In a battleground the bot takes the right one itself: `bg` `battleground` `warsong` `arathi` `alterac` `eye` `isle` `arena`. Your own bots have `follow` there: they stay next to you.

## For one class

From each group in brackets only one is on. The build is for `co`.

| Class | Build | More |
|---|---|---|
| Death knight | (`blood` `frost` `unholy`) | `frost aoe` `unholy aoe` |
| Druid | (`balance` `bear` `cat` `resto`) | `feral charge`, `tranquility`, `blanketing` (heals before the damage comes) |
| Hunter | (`bm` `mm` `surv`) | `trap weave`, `pet`. Aspects (`nc`): (`bdps` `bspeed` `rnature`) |
| Mage | (`arcane` `fire` `frostfire` `frost`) | `firestarter` (goes near for Flamestrike). Armor (`nc`): (`bdps` `bmana`) |
| Paladin | (`holy` `prot` `ret`) | Auras: (`barmor` `baoe` `bcast` `bspeed` `rfire` `rfrost` `rshadow`). Blessings (`nc`): (`bmight` `bwisdom` `bkings` `bsanc`). `bthreat`: Righteous Fury |
| Priest | (`disc` `holy` `holy heal` `holy dps` `shadow`) | `shadow aoe`, `shadow debuff`. `rshadow`: Shadow Protection (`nc`) |
| Rogue | (`assassin` `combat` `subtlety`) | `stealth` |
| Shaman | (`ele` `enh` `resto`) | Totems, see below |
| Warlock | (`affli` `demo` `destro`) | `meta melee`, `tank`. The rest is below |
| Warrior | (`arms` `fury` `prot`) | |

| | |
|---|---|
| **Totems** (`co`) | Earth: (`strength of earth` `stoneskin` `tremor` `earthbind`). Fire: (`searing` `magma` `flametongue` `wrath` `frost resistance`). Water: (`healing stream` `mana spring` `cleansing` `fire resistance`). Air: (`windfury` `wrath of air` `grounding` `nature resistance`) |
| **Curses** (`co`) | (`curse of agony` `curse of doom` `curse of elements` `curse of exhaustion` `curse of tongues` `curse of weakness`) |
| **Demons** (`nc`) | (`imp` `voidwalker` `succubus` `felhunter` `felguard`) |
| **Stones** (`nc`) | (`firestone` `spellstone`). Soulstone on: (`ss master` `ss self` `ss tank` `ss healer`) |

## Dungeons and raids

A bot switches the right one on when it goes in, and off when it leaves. You need these only to try something. What bots do there: [the raid guide](Playerbot-Raid-Strategy-Guide.md).

| | |
|---|---|
| Classic | `moltencore` `onyxia` `bwl` `zulgurub` `aq20` `aq40` `maraudon` |
| The Burning Crusade | `karazhan` `gruulslair` `magtheridon` `ssc` `tempestkeep` `hyjal` `blacktemple` `zulaman` `sunwell`, and `tbc-` with `ac` `mech` `mgt` `ramp` `seth` `ub` |
| Wrath | `naxx` `wotlk-os` `wotlk-eoe` `voa` `ulduar` `icc` `rs`, and `wotlk-` with `an` `cos` `dtk` `fos` `gd` `hol` `hos` `nex` `occ` `ok` `pos` `toc` `uk` `up` `vh` |

## Debug

`debug`, `debug move`, `debug spell`, `debug quest`, `debug rpg` and `debug llm` tell you what a bot does and why, see [What does this bot do, and why?](Playerbot-Commands.md#17-debug-what-does-this-bot-do-and-why)

## Your own order of spells

For experts. You write your own list, and the bot follows it.

| Command | What it does |
|---|---|
| `cs ?` | Shows your lists |
| `cs <name> ?` | Shows one list |
| `cs <name> <number> <command>` | Writes a line: when, what, and how important. For example `cs mine 1 low health>flash heal!30`. Without a command, it deletes the line |
| `co +custom::<name>` | Switches the list on |
