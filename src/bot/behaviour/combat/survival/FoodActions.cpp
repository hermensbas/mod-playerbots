/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "FoodActions.h"
#include "Event.h"
#include "Playerbots.h"
#include <algorithm>

namespace
{
constexpr uint32 BG_WS_SPELL_WARSONG_FLAG = 23333;
constexpr uint32 BG_WS_SPELL_SILVERWING_FLAG = 23335;
constexpr uint32 BG_EY_NETHERSTORM_FLAG_SPELL = 34976;

// Graccu's Mince Meat Fruitcake: 5% health and mana per second for 20s. Mana regen is continuous,
// but health regen is applied in 2s lumps of 10%, timed by the server's update loop, not the aura.
constexpr uint32 SPELL_GRACCUS_MINCE_MEAT_FRUITCAKE = 25990;
constexpr uint32 RECOVERY_MAX_MS = 20 * IN_MILLISECONDS;
constexpr uint32 REGEN_TICK_MS = 2 * IN_MILLISECONDS;

/// Has the bot all its mana?
bool IsFullMana(Player* bot)
{
    return bot->GetPower(POWER_MANA) >= bot->GetMaxPower(POWER_MANA);
}

/// Rounded up since partial ticks provide no regen value.
uint32 RecoveryTicks(uint32 current, uint32 max)
{
    if (!max || current >= max)
    {
        return 0;
    }

    uint32 const missing = max - current;
    uint32 const ticksPerPool = RECOVERY_MAX_MS / REGEN_TICK_MS;
    return (missing * ticksPerPool + max - 1) / max;
}

/// Larger gap of the two pools, plus a tick because the next health regen tick can be up to 2s away.
/// Capped at the aura's max duration, so the bot never sits longer than a player could.
uint32 FoodCheatRecoveryDurationMs(Player* bot)
{
    uint32 ticks = RecoveryTicks(bot->GetHealth(), bot->GetMaxHealth());

    if (uint32 const maxMana = bot->GetMaxPower(POWER_MANA))
    {
        ticks = std::max(ticks, RecoveryTicks(bot->GetPower(POWER_MANA), maxMana));
    }

    return std::min((ticks + 1) * REGEN_TICK_MS, RECOVERY_MAX_MS);
}

/// The one that the bot follows in its group, or nullptr.
Player* GetFollowed(PlayerbotAI* botAI, Player* bot)
{
    // cmangos EatDrinkMaxDistance.
    constexpr float FOLLOW_RANGE = 1000.0f;
    Player* leader = botAI->GetMaster();
    return leader && leader != bot && bot->GetGroup() && botAI->IsSafe(leader) && botAI->HasFollowStrategy() &&
                   bot->IsWithinDist(leader, FOLLOW_RANGE)
               ? leader
               : nullptr;
}

/// cmangos ShouldDrinkValue and ShouldEatValue: not while the player walks away. The bot sits down when the player
/// stops.
bool IsLeftBehind(PlayerbotAI* botAI, Player* bot)
{
    Player* leader = GetFollowed(botAI, bot);
    return leader && leader->isMoving() &&
           !bot->IsWithinDist(leader, sPlayerbotAIConfig.EatDrinkMinDistance + botAI->GetRange("follow"));
}

/// cmangos DrinkDurationValue and EatDurationValue: a bot that sits behind its player gets up again soon.
uint32 GetTimeToSit(PlayerbotAI* botAI, Player* bot, uint32 duration)
{
    constexpr uint32 BEHIND_DIVISOR = 4;
    Player* leader = GetFollowed(botAI, bot);
    if (!leader)
    {
        return duration;
    }

    float const range =
        botAI->GetRange("follow") + (leader->isMoving() ? 0.0f : sPlayerbotAIConfig.EatDrinkMinDistance);
    bool const isBehind = !bot->IsWithinDist(leader, range) && !leader->HasInArc(static_cast<float>(M_PI), bot);
    return isBehind ? duration / BEHIND_DIVISOR : duration;
}

/// Lets the bot sit and get health and mana without food.
/// @return how long, in milliseconds
uint32 StartFoodCheatRecovery(PlayerbotAI* botAI, Player* bot)
{
    bot->ClearUnitState(UNIT_STATE_CHASE);
    bot->ClearUnitState(UNIT_STATE_FOLLOW);

    if (bot->isMoving())
    {
        bot->StopMoving();
    }

    bot->SetStandState(UNIT_STAND_STATE_SIT);
    bot->CastStop();

    uint32 const durationMs = GetTimeToSit(botAI, bot, FoodCheatRecoveryDurationMs(bot));
    bot->AddAura(SPELL_GRACCUS_MINCE_MEAT_FRUITCAKE, bot);
    return durationMs;
}

/// Can the bot not eat now, because it swims, flies, or is in a form?
bool IsDisallowedFoodState(Player* bot)
{
    // A player cannot sit down while swimming or in the air.
    if (bot->HasUnitState(UNIT_STATE_LOST_CONTROL) || bot->isSwimming() || bot->IsFlying())
    {
        return true;
    }

    // To sit down would end a bandage or Cannibalize.
    if (bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
    {
        return true;
    }

    if (bot->getClass() == CLASS_DRUID)
    {
        ShapeshiftForm form = bot->GetShapeshiftForm();
        return form == FORM_TRAVEL || form == FORM_AQUA || form == FORM_FLIGHT || form == FORM_FLIGHT_EPIC ||
               form == FORM_BEAR || form == FORM_DIREBEAR || form == FORM_CAT;
    }

    return bot->getClass() == CLASS_PRIEST && bot->GetShapeshiftForm() == FORM_SPIRITOFREDEMPTION;
}

/// A bot on its own gets off its mount to eat (cmangos). A bot of a player stays with the player.
bool CanGetOffMount(PlayerbotAI* botAI, Player* bot)
{
    return !bot->IsMounted() || (!bot->IsFlying() && !botAI->HasGameClientMaster());
}
}  // end anonymous namespace

bool DrinkAction::Execute(Event event)
{
    if (IsDisallowedFoodState(bot))
    {
        return false;
    }

    bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
    if (botAI->HasCheat(BotCheatMask::food))
    {
        WaitForMeal(StartFoodCheatRecovery(botAI, bot));
        return true;
    }

    return UseItemAction::Execute(event);
}

bool DrinkAction::isUseful()
{
    if (!bot->GetMaxPower(POWER_MANA))  // no mana pool to refill
    {
        return false;
    }

    if (IsLeftBehind(botAI, bot))
    {
        return false;
    }

    return !IsFullMana(bot) || (botAI->HasCheat(BotCheatMask::food) && !bot->IsFullHealth());
}

bool DrinkAction::isPossible()
{
    if (bot->IsInCombat() || !CanGetOffMount(botAI, bot) || IsDisallowedFoodState(bot))
    {
        return false;
    }

    if (bot->HasAura(BG_WS_SPELL_WARSONG_FLAG) || bot->HasAura(BG_WS_SPELL_SILVERWING_FLAG) ||
        bot->HasAura(BG_EY_NETHERSTORM_FLAG_SPELL))
    {
        return false;
    }

    return botAI->HasCheat(BotCheatMask::food) || UseItemAction::isPossible();
}

bool EatAction::Execute(Event event)
{
    if (IsDisallowedFoodState(bot))
    {
        return false;
    }

    bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
    if (botAI->HasCheat(BotCheatMask::food))
    {
        WaitForMeal(StartFoodCheatRecovery(botAI, bot));
        return true;
    }

    return UseItemAction::Execute(event);
}

bool EatAction::isUseful()
{
    if (IsLeftBehind(botAI, bot))
    {
        return false;
    }

    return !bot->IsFullHealth() || (botAI->HasCheat(BotCheatMask::food) && !IsFullMana(bot));
}

bool EatAction::isPossible()
{
    if (bot->IsInCombat() || !CanGetOffMount(botAI, bot) || IsDisallowedFoodState(bot))
    {
        return false;
    }

    if (bot->HasAura(BG_WS_SPELL_WARSONG_FLAG) || bot->HasAura(BG_WS_SPELL_SILVERWING_FLAG) ||
        bot->HasAura(BG_EY_NETHERSTORM_FLAG_SPELL))
    {
        return false;
    }

    return botAI->HasCheat(BotCheatMask::food) || UseItemAction::isPossible();
}
