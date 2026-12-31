/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "FishValues.h"
#include "Bag.h"
#include "Map.h"
#include "NewRpgInfo.h"
#include "Playerbots.h"
#include "RandomPlayerbotMgr.h"
#include "Spell.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace
{
constexpr float SPOT_RANGE = 1.0f;
constexpr float SPOT_HEIGHT_RANGE = 3.0f;
constexpr float WATER_DEPTH_MIN = 0.75f;
// The time of a weapon change in a fight.
constexpr uint32 WEAPON_TRY_WAIT = 1500;
constexpr uint32 WEAPON_TRIES_FAILED_WAIT = MINUTE * IN_MILLISECONDS;

constexpr uint32 FAILED_SPOT_WAIT = MINUTE * IN_MILLISECONDS;

/// With an order to attack, or when only its player is attacked, the bot is not in combat yet, but it needs its
/// weapons.
bool IsFighting(PlayerbotAI* botAI)
{
    Player const* bot = botAI->GetBot();
    if (bot->IsInCombat() || botAI->GetState() == BOT_STATE_COMBAT)
    {
        return true;
    }

    Player const* player = botAI->GetMaster();
    return player && player != bot && player->IsInWorld() && player->FindMap() == bot->FindMap() &&
           player->IsInCombat() && bot->GetExactDist(player) <= sPlayerbotAIConfig.SightDistance;
}
}  // namespace

bool FishingHelpers::IsFishingPole(Item const* item)
{
    return item && item->GetTemplate()->Class == ITEM_CLASS_WEAPON &&
           item->GetTemplate()->SubClass == ITEM_SUBCLASS_WEAPON_FISHING_POLE;
}

bool FishingHelpers::HasPoleInHand(Player const* player)
{
    return IsFishingPole(player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND));
}

Item* FishingHelpers::FindFishingPole(Player* bot)
{
    if (Item* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND); IsFishingPole(item))
    {
        return item;
    }

    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
    {
        if (Item* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot); IsFishingPole(item))
        {
            return item;
        }
    }

    for (uint8 bagSlot = INVENTORY_SLOT_BAG_START; bagSlot < INVENTORY_SLOT_BAG_END; ++bagSlot)
    {
        if (Bag* bag = bot->GetBagByPos(bagSlot))
        {
            for (uint32 slot = 0; slot < bag->GetBagSize(); ++slot)
            {
                if (Item* item = bag->GetItemByPos(slot); IsFishingPole(item))
                {
                    return item;
                }
            }
        }
    }

    return nullptr;
}

Item* FishingHelpers::GetFishingPole(Player* bot)
{
    Item* pole = FindFishingPole(bot);
    if (!pole && sRandomPlayerbotMgr.IsRandomBot(bot) && bot->GetFreeInventorySpace() &&
        bot->StoreNewItemInBestSlots(FISHING_POLE, 1))
    {
        pole = FindFishingPole(bot);
    }

    return pole;
}

bool FishingHelpers::IsFishing(Player const* player)
{
    // All ranks. A bot casts the first one.
    constexpr std::array<uint32, 6> fishingSpells = {FISHING_SPELL, 7731, 7732, 18248, 33095, 51294};
    Spell const* spell = player->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    return spell && std::ranges::find(fishingSpells, spell->GetSpellInfo()->Id) != fishingSpells.end();
}

bool FishingHelpers::IsAtSpot(Player const* bot, WorldPosition const& spot)
{
    return bot->GetMapId() == spot.GetMapId() && bot->GetExactDist2d(&spot) <= SPOT_RANGE &&
           std::fabs(bot->GetPositionZ() - spot.GetPositionZ()) <= SPOT_HEIGHT_RANGE;
}

bool FishingHelpers::HasWaterInFront(Player const* bot, WorldPosition const& spot)
{
    constexpr std::array<float, 4> distances = {11.0f, 14.0f, 17.0f, 19.5f};
    constexpr uint32 distancesWithWater = 3;

    Map* map = bot->GetMap();
    float const height = bot->GetCollisionHeight();
    uint32 found = 0;
    for (float const distance : distances)
    {
        float const x = spot.GetPositionX() + distance * std::cos(spot.GetOrientation());
        float const y = spot.GetPositionY() + distance * std::sin(spot.GetOrientation());
        float const z = spot.GetPositionZ();
        LiquidData const liquid = map->GetLiquidData(bot->GetPhaseMask(), x, y, z, height, {});
        if (liquid.Status == LIQUID_MAP_NO_WATER || (liquid.Flags & (MAP_LIQUID_TYPE_MAGMA | MAP_LIQUID_TYPE_SLIME)))
        {
            continue;
        }

        float const ground = map->GetHeight(bot->GetPhaseMask(), x, y, z + height, true);
        if (liquid.Level >= ground + WATER_DEPTH_MIN &&
            map->isInLineOfSight(spot.GetPositionX(), spot.GetPositionY(), z + height, x, y, liquid.Level,
                                 bot->GetPhaseMask(), LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
        {
            ++found;
        }
    }

    return found >= distancesWithWater;
}

WorldPosition FishSpotValue::Calculate()
{
    if (auto const* fish = std::get_if<NewRpgInfo::GoFish>(&botAI->rpgInfo.data);
        fish && fish->lastReach && botAI->HasStrategy("rpg", BOT_STATE_NON_COMBAT))
    {
        return bot->GetMapId() == fish->pos.GetMapId() &&
                       bot->GetExactDist2d(&fish->pos) <= FishingHelpers::FISHING_RANGE
                   ? fish->pos
                   : WorldPosition();
    }

    Player* player = botAI->GetMaster();
    if (!player || player == bot)
    {
        return {};
    }

    WorldPosition const spot = AI_VALUE(WorldPosition, "fish spot with player");
    if (!spot || !botAI->HasStrategy("fish", BOT_STATE_NON_COMBAT))
    {
        return {};
    }

    bool const isPlayerThere = player->IsInWorld() && player->IsAlive() && player->FindMap() == bot->FindMap() &&
                               player->GetMapId() == spot.GetMapId() &&
                               player->GetExactDist2d(&spot) <= FishingHelpers::FISHING_RANGE;
    return isPlayerThere && FishingHelpers::HasPoleInHand(player) ? spot : WorldPosition();
}

bool CanJoinFishingValue::Calculate()
{
    Player* player = botAI->GetMaster();
    if (!sPlayerbotAIConfig.EnableFishingWithMaster || !player || player == bot || !player->IsInWorld() ||
        player->FindMap() != bot->FindMap() || !FishingHelpers::IsFishing(player) || player->GetTransport())
    {
        return false;
    }

    if (!bot->IsAlive() || IsFighting(botAI) || !bot->GetSkillValue(SKILL_FISHING) || bot->GetTransport() ||
        bot->GetExactDist(player) > FishingHelpers::FISHING_RANGE)
    {
        return false;
    }

    uint32 const lastFailed = AI_VALUE(uint32, "fish spot failed");
    if (lastFailed && GetMSTimeDiffToNow(lastFailed) < FAILED_SPOT_WAIT)
    {
        return false;
    }

    WorldPosition const spot = AI_VALUE(WorldPosition, "fish spot");
    return !spot || player->GetExactDist2d(&spot) > FishingHelpers::NEXT_TO_PLAYER_RANGE;
}

// From cmangos.
bool CanFishValue::Calculate()
{
    return AI_VALUE(WorldPosition, "fish spot") && bot->IsAlive() && !IsFighting(botAI) &&
           bot->GetSkillValue(SKILL_FISHING) && FishingHelpers::FindFishingPole(bot);
}

// From cmangos. The bot leaves its line when it has to fight or to follow.
bool CanOpenFishingBobberValue::Calculate()
{
    return FishingHelpers::IsFishing(bot) && !IsFighting(botAI) && AI_VALUE(WorldPosition, "fish spot");
}

// From cmangos. In a fight the bot also needs its weapons.
bool DoneFishingValue::Calculate()
{
    FishingWeapons const& weapons = AI_VALUE(FishingWeapons&, "fishing weapons");
    if (!FishingHelpers::HasPoleInHand(bot) && !weapons.offHand)
    {
        return false;
    }

    if (weapons.tries && GetMSTimeDiffToNow(weapons.lastTry) <
                             (weapons.tries % FishingWeapons::MAX_TRIES ? WEAPON_TRY_WAIT : WEAPON_TRIES_FAILED_WAIT))
    {
        return false;
    }

    return IsFighting(botAI) || !AI_VALUE(WorldPosition, "fish spot");
}
