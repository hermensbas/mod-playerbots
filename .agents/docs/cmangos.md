# Where is it in cmangos?

The [cmangos playerbots](https://github.com/cmangos/playerbots) are the mature reference for the core of the bots:
**if they do it, we do it,** with the rules of Wrath. Look there before you design something, and compare the complete
function, also the ones that it calls.

Only the scripted raids and dungeons, talents and glyphs, class skill optimization for Wrath, the level brackets, the
weights of the activities and the connection to AzerothCore follow mod-playerbots. Which one leads for each part:
[design](design.md#two-references).

Most classes have the same name on both sides, such as `CheckMountStateAction` or `ItemUsageValue`. Search for the name
first. This table is for the others. It gives a direction, it is not a fact: check it in the code of both sides.

| Part | Theirs, in `playerbot/` | Ours, in `src/` |
|---|---|---|
| Engine | `strategy/Engine`, `Trigger`, `Value` ... | `bot/base/` |
| Actions, values | `strategy/actions/`, `strategy/values/` | In `bot/behaviour/`, in the folder of their topic |
| Triggers, strategies | `strategy/triggers/`, `strategy/generic/` | The same |
| One class | `strategy/mage/` ... | `bot/class/mage/` ... |
| Active or paused | `PlayerbotAI::AllowActivity`, `GetPriorityType`, `RandomPlayerbotMgr::ScaleBotActivity` | `heartbeat/BotActivity` |
| **A journey** | `MovementAction::MoveTo2` | `MovementAction::JourneyTo`, in `MovementActionsTravel.cpp` |
| One walk | `MovementAction::MoveTo` | The same, in `MovementActions.cpp` |
| Ships | `MoveOnTransport`, `RideUpdate`, `UseTransport` | `HandleSpecialMovement`, `LeaveTransport` |
| Flying | `MovementAction::FlyDirect` | The same, and `bot/pathgenerator/bot/FlightPath` |
| The path itself | The core: `PathFinder` | `bot/pathgenerator/bot/BotPathGenerator` |
| Positions | `WorldPosition`, `GuidPosition` | Both in `bot/behaviour/movement/travel/TravelMgr.h` |
| Travel nodes | `TravelNode` | `bot/pathgenerator/travelnode/TravelNode` |
| **What a bot does all day** | `ChooseTravelTargetAction`, `TravelStrategy`, `TravelMgr` with its targets | `bot/behaviour/activity/rpg/`: `NewRpgBaseAction::RandomChangeStatus` and an action for each activity |
| At an NPC | `RpgAction`, `RpgSubActions`, `RpgTriggers` | `NewRpgDoWanderNpc`, `NewRpgGoCity`, `NewRpgGoInnOrVillage` |
| Fishing, gathering | `FishAction`, travel targets | `NewRpgGoFish`, `NewRpgDoGather` with `GatherNodeMgr` |
| Guild orders | `GuildValues`, `Guild...Action` | `bot/behaviour/social/guild/GuildOrderMgr`, `NewRpgGuild` |
| Auction house | `ahbot/`, `AhAction` | `bot/behaviour/item/trade/`: `AhBot`, `AuctionBuyAction` |
| Language model | `PlayerbotLLMInterface` | `bot/behaviour/social/chat/LlmClient` |
| Settings | `AiPlayerbot.<Name>`, `sPlayerbotAIConfig.<name>` | `Playerbots.<Name>`, `sPlayerbotAIConfig.<Name>` |
| Database | `PlayerbotDbStore` | `repository/PlayerbotRepository` |

## How far the comparison is

Every commit of cmangos playerbots is read and compared, up to the one in
[workflow](workflow.md#news-in-the-two-projects-that-we-follow). Look only at the newer ones, and tell the developer.

| Not ported yet | Why |
|---|---|
| Groups of random bots: they share quests, walk to a dungeon for better gear, the leader sells for its members | Large, and `RandomBotGroupNearby` is off by default |
| The start area of the death knight: horse, cannon, mine car | Large, for one start area |

The rest is ported, or left out on purpose: mod-playerbots leads there, or it only fits Classic.

## What to watch for

- **They have one code for three versions of the game, and it is optimized for Classic.** Take the part in
  `MANGOSBOT_TWO`: that is Wrath. Code without a switch runs on all three, but often has Classic in mind: check each
  spell, rank, level and number against Wrath.
- **Their core is another one.** The same function can behave differently, such as the search for a path or the check
  for water. Read both.
- **Their bots choose a target and travel to it, ours draw an activity with a weight** ([rpg](systems/rpg.md)). Take
  the rule, not the structure around it.
- **Their bots take the next goal on a journey 150 yards ahead, ours 40.** Why:
  [movement](systems/movement.md#from-the-plan-to-the-step).
- **Different on purpose?** One sentence in a comment: what they do, and why not here.
- **Copied code keeps its authors:** a `Co-authored-by` line for each one ([pull requests](pull-requests.md)).
