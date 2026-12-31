/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgMultipliers.h"
#include "NewRpgHelpers.h"
#include "Playerbots.h"

namespace
{
/// The thresholds are those of the triggers that start to eat and drink (UseFoodStrategy, NewRpgStrategy). With the
/// food cheat a bot can always drink, and it does below HighMana, as in cmangos.
bool NeedsRest(PlayerbotAI* botAI, Player* bot)
{
    // Under water the bot must be able to come up for air, and in the air to land.
    if (bot->IsInCombat() || bot->IsInFlight() || bot->isSwimming() || bot->IsUnderWater() || botAI->IsAirborne())
    {
        return false;
    }

    uint32 const minMana =
        botAI->HasCheat(BotCheatMask::food) ? sPlayerbotAIConfig.HighMana : sPlayerbotAIConfig.MediumMana;
    if (NewRpgHelpers::IsWeak(bot, minMana))
    {
        return true;
    }

    // From cmangos ("can move around"): it also waits for the members of its group.
    AiObjectContext* context = botAI->GetAiObjectContext();
    return bot->GetGroup() && !AI_VALUE(bool, "group ready");
}
}  // namespace

float NewRpgRestMultiplier::GetValue(Action* action)
{
    if (!action)
    {
        return 1.0f;
    }

    if (!bot->IsInCombat() && (NewRpgHelpers::IsWeakSwimmer(bot) || NewRpgHelpers::IsWeakDiver(botAI)))
    {
        return action->getName() == "attack anything" ? 0.0f : 1.0f;
    }

    // From cmangos ("can move around"): no walk while a trade is open. The bot of a player keeps up with the player: it
    // mounts with a small wound too.
    if (!bot->GetTradeData() && (NewRpgHelpers::IsLedByPlayer(botAI) || !NeedsRest(botAI, bot)))
    {
        return 1.0f;
    }

    // The status update does not move the bot, and it ends a status that takes too long.
    std::string const name = action->getName();
    // The mount can wait too: a bot does not eat on it.
    bool const waits = name == "attack anything" || name == "check mount state" || name == "fish" ||
                       name == "move to fish" || (name.starts_with("new rpg ") && name != "new rpg status update");
    return waits ? 0.0f : 1.0f;
}

float NewRpgQuestGiverMultiplier::GetValue(Action* action)
{
    if (!action || action->getName() != "attack anything")
    {
        return 1.0f;
    }

    switch (botAI->rpgInfo.GetStatus())
    {
        case RPG_GO_GRIND:
        case RPG_GO_INN_OR_VILLAGE:
        case RPG_GO_CITY:
        case RPG_DO_GRIND_NEAR:
        case RPG_DO_WANDER_NPC:
        case RPG_DO_QUEST:
            break;
        default:
            return 1.0f;  // this status's action never visits a giver
    }

    // The giver visit runs first in the status action (3.0), below "attack anything" (4.0). Raising the status
    // actions would also put their movement above grinding, and a multiplier above 1 cannot reorder the queue:
    // the engine orders by base relevance and applies multipliers after the pop. So grinding is dropped for the
    // tick instead. SearchQuestGiverAndAcceptOrReward gives up on a giver after a minute, which empties the value.
    return AI_VALUE(ObjectGuid, "new rpg quest giver").IsEmpty() ? 1.0f : 0.0f;
}
