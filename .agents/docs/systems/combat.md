# Fights, classes and specs

This part must be perfect, and it may be complex ([design.md](../design.md)). A player who knows the class sees a wrong
spell at once.

## The parts

| Part | Where |
|---|---|
| One class: spells, triggers, strategies for each spec | `src/bot/class/<class>/` |
| Which strategies a bot starts with, by its talents | `AiFactory::AddDefaultCombatStrategies`, `GetPlayerSpecTab` |
| Talents and glyphs of a bot | `PlayerbotFactory`, and the premade specs in `conf/playerbots.conf.dist` |
| Casting, range, coming closer | `PlayerbotAI::CanCastSpell`, `GetSpellReach`, `GenericSpellActions`, `ReachTargetActions` |
| The target, threat, who heals whom | `src/bot/behaviour/combat/target/`, `src/bot/behaviour/combat/spell/PartyMemberToHeal` |
| One dungeon or raid | `src/bot/instance/`. Do not change these without the word of the maintainer |

## What hurts on the ground, and around an enemy

`AvoidAoeAction` leaves it, with the strategy `avoid aoe`:

| What | Where |
|---|---|
| An area on the ground, a trap, an invisible helper | `AreaDebuffValue`, `AvoidGameObjectWithDamage`, `AvoidUnitWithDamageAura` |
| The cast of an enemy that hits everybody around it, such as Fire Nova | `RingCastValue`. Only healers and ranged bots, only a spell that takes a good part of their health, only when they get out in time. `Playerbots.AvoidRingSpells` |

- **At a boss of a dungeon or raid with a script the script decides** (`HasInstanceScript`): this rule stays out. It has
  a higher relevance (90) than most of the scripts (60), so it would win.
- On its way out a bot starts no spell that takes time (`AvoidAoeMultiplier`). One that finds no way out goes on.

## Rules

- **True to the build.** A rule must make sense for that spec in Wrath: what a good player of it does. Numbers from a
  damage meter only show whether a rule works.
- **cmangos leads how a class behaves, mod-playerbots its optimization for Wrath:** which spells, in which order, for
  each spec. A spell that cmangos uses and Wrath has belongs in ours, also when none of our builds has it.
- **Each spell has its own range,** talents included. Never one distance for a whole class.
- **A bot stops only on the walk that it made for a spell** (`LastMovement::castTarget`). A general stop lets it stand
  in a fire.
- **The order comes from relevance** ([ai-engine](../ai-engine.md)), not from a list of ifs in one action.
- **A rule for one class stays with that class.** `src/bot/behaviour/combat/` changes all ten classes.
- **Damage, tank and healer each need their own look.** A change that is good for one can be wrong for the others.

- **A healer heals first.** A trigger for something else that takes a turn (a totem, a dispel, a step back) asks
  `MustHealFirst`.
- **A buff for the whole group asks `HighestBuffTrigger`.** Under a stronger one of the same kind the core refuses it
  only after the cast, and the bot casts it again and again: Battle Shout and Blessing of Might, Horn of Winter and a
  totem.
- **An enemy that somebody put to sleep stays asleep.** A trigger for an attack that hits many asks `IsSleeperNear`, not
  in raids. Roots and fear do not count: they do not end by each hit.

## Prove it

Test each spec that you touched, on the level where it learns the spell and on level 80: alone, in a group, and against
several enemies. Count how often the rule fires. A rule that never fires is not finished.
