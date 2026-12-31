/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "FishAction.h"
#include "BotEventCounter.h"
#include "Event.h"
#include "FishValues.h"
#include "GameTime.h"
#include "ItemPackets.h"
#include "Map.h"
#include "NewRpgHelpers.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "Spell.h"
#include <algorithm>
#include <cmath>

using namespace FishingHelpers;

namespace
{
// A bot that does not come nearer to its place for this time gives up.
constexpr uint32 FAILED_MOVES_TIME = 10 * IN_MILLISECONDS;
constexpr float NEARER = 0.5f;
// The fastest catch takes 9 seconds, so a new cast within this time means that the last one failed.
constexpr uint32 FAILED_CAST_TIME = 5 * IN_MILLISECONDS;
constexpr uint32 FAILED_CASTS_MAX = 3;
constexpr float FACING_TOLERANCE = 0.1f;
constexpr uint32 TURN_TIME = 100;
constexpr uint32 LOOT_TIME = 3 * IN_MILLISECONDS;
// While it waits for the bobber, the bot looks up now and then, for an order of its player.
constexpr uint32 BOBBER_WAIT_MAX = 2 * IN_MILLISECONDS;
// As in cmangos, after 1 of 11 catches a bot goes to another place.
constexpr uint32 OTHER_SPOT_CHANCE = 10;

constexpr float SPACE_BETWEEN_FISHERS = 2.0f;
constexpr float SPOT_TAKEN_RANGE = 1.5f;
constexpr int32 SPOTS_ON_A_SIDE = 7;
constexpr float SPOT_HEIGHT_DIFFERENCE_MAX = 2.5f;
constexpr float WADE_DEPTH_MAX = 0.8f;
constexpr uint32 TELL_AGAIN_TIME = 5 * MINUTE * IN_MILLISECONDS;

/// Puts a weapon in this hand, as a client does.
void EquipWeapon(Player* bot, Item* item, uint8 slot)
{
    WorldPacket packet(CMSG_AUTOEQUIP_ITEM_SLOT, 9);
    packet << item->GetGUID() << slot;
    WorldPackets::Item::AutoEquipItemSlot equip(std::move(packet));
    equip.Read();
    bot->GetSession()->HandleAutoEquipItemSlotOpcode(equip);
}
}  // namespace

bool MoveToFishAction::isUseful()
{
    return AI_VALUE(bool, "can fish") && !IsFishing(bot) && !IsAtSpot(bot, AI_VALUE(WorldPosition, "fish spot"));
}

bool MoveToFishAction::Execute(Event /*event*/)
{
    WorldPosition const spot = AI_VALUE(WorldPosition, "fish spot");
    float const distance = bot->GetExactDist2d(&spot);
    // After a fight the bot starts again with its way.
    bool const isNewWay = _spot != spot || GetMSTimeDiffToNow(_lastMove) > FAILED_MOVES_TIME;
    _lastMove = getMSTime();
    if (isNewWay || distance < _nearest - NEARER)
    {
        _spot = spot;
        _nearest = distance;
        _nearestTime = getMSTime();
    }
    else if (GetMSTimeDiffToNow(_nearestTime) > FAILED_MOVES_TIME)
    {
        _spot = WorldPosition();
        NewRpgHelpers::LeaveFishSpot(botAI);
        return false;
    }

    return MoveTo(spot.GetMapId(), spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ(), false, false, false,
                  true) ||
           bot->isMoving();
}

bool FishAction::isUseful()
{
    return AI_VALUE(bool, "can fish") && !IsFishing(bot) && IsAtSpot(bot, AI_VALUE(WorldPosition, "fish spot"));
}

bool FishAction::Execute(Event /*event*/)
{
    if (bot->isMoving())
    {
        bot->StopMoving();
        SetDuration(TURN_TIME);
        return true;
    }

    bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
    if (bot->IsInDisallowedMountForm())
    {
        bot->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
    }

    WorldPosition const spot = AI_VALUE(WorldPosition, "fish spot");
    float const orientation = GetCastOrientation(spot);
    if (std::fabs(std::remainder(orientation - bot->GetOrientation(), 2.0f * float(M_PI))) > FACING_TOLERANCE)
    {
        bot->SetOrientation(orientation);
        if (!bot->IsRooted())
        {
            bot->SendMovementFlagUpdate(true);
        }

        SetDuration(TURN_TIME);
        return true;
    }

    if (!HasPoleInHand(bot))
    {
        if (!TakePole())
        {
            NewRpgHelpers::LeaveFishSpot(botAI);
            return false;
        }

        SetDuration(sPlayerbotAIConfig.GlobalCoolDown);
        return true;
    }

    _failedCasts = _lastCast && GetMSTimeDiffToNow(_lastCast) < FAILED_CAST_TIME ? _failedCasts + 1 : 0;
    if (_failedCasts >= FAILED_CASTS_MAX)
    {
        _failedCasts = 0;
        _lastCast = 0;
        LOG_DEBUG("playerbots", "[Fish] {} cannot fish at ({:.0f},{:.0f},{:.0f}) map {}", bot->GetName(),
                  spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ(), spot.GetMapId());
        NewRpgHelpers::LeaveFishSpot(botAI);
        return false;
    }

    _lastCast = getMSTime();
    if (auto* fish = std::get_if<NewRpgInfo::GoFish>(&botAI->rpgInfo.data))
    {
        fish->lastCast = _lastCast;
    }

    bool const didCast = botAI->CastSpell(FISHING_SPELL, bot);
    SetDuration(sPlayerbotAIConfig.GlobalCoolDown);
    return didCast;
}

// From our first fishing code. The bobber has to land within 4 yards of a school, and then the catch always succeeds.
float FishAction::GetCastOrientation(WorldPosition const& spot)
{
    // The range of the spell.
    constexpr float CAST_RANGE_MIN = 10.0f;
    constexpr float CAST_RANGE_MAX = 20.0f;

    GameObject* nearest = nullptr;
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest game objects no los"))
    {
        GameObject* school = botAI->GetGameObject(guid);
        if (!school || school->GetGoType() != GAMEOBJECT_TYPE_FISHINGHOLE || !school->isSpawned())
        {
            continue;
        }

        float const distance = bot->GetExactDist2d(school);
        if (distance >= CAST_RANGE_MIN && distance <= CAST_RANGE_MAX && bot->IsWithinLOSInMap(school) &&
            (!nearest || distance < bot->GetExactDist2d(nearest)))
        {
            nearest = school;
        }
    }

    return nearest ? bot->GetAngle(nearest) : spot.GetOrientation();
}

bool FishAction::TakePole()
{
    Item* pole = FindFishingPole(bot);
    if (!pole)
    {
        return false;
    }

    Item* mainHand = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
    Item* offHand = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
    ObjectGuid const mainHandGuid = mainHand ? mainHand->GetGUID() : ObjectGuid::Empty;
    ObjectGuid const offHandGuid = offHand ? offHand->GetGUID() : ObjectGuid::Empty;

    EquipWeapon(bot, pole, EQUIPMENT_SLOT_MAINHAND);
    if (!HasPoleInHand(bot))
    {
        return false;
    }

    FishingWeapons& weapons = AI_VALUE(FishingWeapons&, "fishing weapons");
    weapons = {mainHandGuid, offHandGuid ? offHandGuid : weapons.offHand};
    return true;
}

bool UseFishingBobberAction::Execute(Event /*event*/)
{
    // The core clears the spell of the bobber when the bot opens it.
    GameObject* bobber = bot->GetGameObject(FISHING_SPELL);
    if (!bobber)
    {
        return false;
    }

    if (bobber->getLootState() != GO_READY)
    {
        time_t const readyTime = bobber->GetRespawnTime() - FISHING_BOBBER_READY_TIME;
        time_t const now = GameTime::GetGameTime().count();
        uint32 const wait = readyTime > now ? uint32(readyTime - now) * IN_MILLISECONDS + 500 : IN_MILLISECONDS;
        SetDuration(std::min(wait, BOBBER_WAIT_MAX));
        return true;
    }

    WorldPacket* packet = new WorldPacket(CMSG_GAMEOBJ_USE, 8);
    *packet << bobber->GetGUID();
    bot->GetSession()->QueuePacket(packet);
    sBotEventCounter.Add(bot, BotEvent::FISH_CAUGHT);
    LOG_DEBUG("playerbots", "[Fish] {} (level {}, skill {}) opens its bobber in area {}", bot->GetName(),
              bot->GetLevel(), bot->GetSkillValue(SKILL_FISHING), bot->GetAreaId());

    SetDuration(LOOT_TIME);
    if (!urand(0, OTHER_SPOT_CHANCE))
    {
        NewRpgHelpers::ChooseOtherFishSpot(botAI);
    }

    return true;
}

bool PutAwayFishingPoleAction::Execute(Event /*event*/)
{
    FishingWeapons& weapons = AI_VALUE(FishingWeapons&, "fishing weapons");
    weapons.lastTry = getMSTime();
    ++weapons.tries;
    SET_AI_VALUE(WorldPosition, "fish spot with player", WorldPosition());

    // The core does not change weapons while the line is in the water.
    if (IsFishing(bot))
    {
        bot->InterruptSpell(CURRENT_CHANNELED_SPELL);
    }

    if (HasPoleInHand(bot))
    {
        // After a restart of the server the bot does not know its weapons any more.
        if (Item* mainHand = weapons.mainHand ? bot->GetItemByGuid(weapons.mainHand) : nullptr)
        {
            EquipWeapon(bot, mainHand, EQUIPMENT_SLOT_MAINHAND);
        }
        else
        {
            botAI->DoSpecificAction("equip upgrades packet action", Event(), true);
        }

        if (HasPoleInHand(bot))
        {
            return false;
        }
    }

    weapons.mainHand.Clear();
    if (Item* offHand = weapons.offHand ? bot->GetItemByGuid(weapons.offHand) : nullptr;
        offHand && !offHand->IsEquipped())
    {
        EquipWeapon(bot, offHand, EQUIPMENT_SLOT_OFFHAND);
        // In a fight this has to wait for the time of the first change.
        if (!offHand->IsEquipped() && weapons.tries < FishingWeapons::MAX_TRIES)
        {
            return true;
        }
    }

    weapons = {};
    return true;
}

bool JoinFishingAction::Execute(Event /*event*/)
{
    Player* player = botAI->GetMaster();
    if (!player || !AI_VALUE(bool, "can join fishing"))
    {
        return false;
    }

    if (!GetFishingPole(bot))
    {
        if (!_lastTold || GetMSTimeDiffToNow(_lastTold) > TELL_AGAIN_TIME)
        {
            _lastTold = getMSTime();
            botAI->TellMasterNoFacing(PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "no_fishing_pole_error", "I don't have a Fishing Pole", {}));
        }

        return false;
    }

    // The pole needs both hands, and the core refuses it when there is no room for the shield.
    if (!HasPoleInHand(bot) && bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND) &&
        !bot->GetFreeInventorySpace())
    {
        return false;
    }

    WorldPosition const spot = FindSpotNextTo(player);
    if (!spot)
    {
        return false;
    }

    SET_AI_VALUE(WorldPosition, "fish spot with player", spot);
    return true;
}

// To the left and the right of the player, in the same direction, so that the bots stand in a line at the water.
WorldPosition JoinFishingAction::FindSpotNextTo(Player* player)
{
    Map* map = bot->GetMap();
    float const orientation = player->GetOrientation();
    float const forwardX = std::cos(orientation);
    float const forwardY = std::sin(orientation);

    for (int32 place = 1; place <= SPOTS_ON_A_SIDE; ++place)
    {
        for (float const side : {place * SPACE_BETWEEN_FISHERS, -place * SPACE_BETWEEN_FISHERS})
        {
            for (float const forward : {0.0f, -2.0f, 2.0f, -4.0f})
            {
                float const x = player->GetPositionX() + forward * forwardX - side * forwardY;
                float const y = player->GetPositionY() + forward * forwardY + side * forwardX;
                float const z = map->GetHeight(bot->GetPhaseMask(), x, y,
                                               player->GetPositionZ() + SPOT_HEIGHT_DIFFERENCE_MAX, true);
                if (std::fabs(z - player->GetPositionZ()) > SPOT_HEIGHT_DIFFERENCE_MAX)
                {
                    continue;
                }

                WorldPosition const spot(player->GetMapId(), x, y, z, orientation);
                LiquidData const liquid =
                    map->GetLiquidData(bot->GetPhaseMask(), x, y, z, bot->GetCollisionHeight(), {});
                if ((liquid.Status != LIQUID_MAP_NO_WATER && liquid.Level > z + WADE_DEPTH_MAX) || IsSpotTaken(spot) ||
                    !player->IsWithinLOS(x, y, z + bot->GetCollisionHeight()) || !HasWaterInFront(bot, spot))
                {
                    continue;
                }

                return spot;
            }
        }
    }

    // From our first fishing code: there is no room next to the player, for example on a pier. Then the bot fishes from
    // where it stands, as much as it can in the direction of the player.
    if (bot->GetExactDist2d(player) >= NEXT_TO_PLAYER_RANGE)
    {
        return {};
    }

    constexpr int32 DIRECTIONS = 16;
    for (int32 i = 0; i < DIRECTIONS; ++i)
    {
        float const turn = (i % 2 ? 1 : -1) * ((i + 1) / 2) * 2.0f * float(M_PI) / DIRECTIONS;
        WorldPosition const spot(bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
                                 Position::NormalizeOrientation(orientation + turn));
        if (HasWaterInFront(bot, spot))
        {
            return spot;
        }
    }

    return {};
}

bool JoinFishingAction::IsSpotTaken(WorldPosition const& spot)
{
    Group* group = bot->GetGroup();
    if (!group)
    {
        return false;
    }

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!member || member == bot || !member->IsInWorld() || member->FindMap() != bot->FindMap())
        {
            continue;
        }

        PlayerbotAI* memberAI = GET_PLAYERBOT_AI(member);
        WorldPosition const memberSpot =
            memberAI ? memberAI->GetAiObjectContext()->GetValue<WorldPosition>("fish spot")->Get() : WorldPosition();
        if (memberSpot ? memberSpot.GetExactDist2d(&spot) < SPOT_TAKEN_RANGE
                       : !memberAI && member->GetExactDist2d(&spot) < SPOT_TAKEN_RANGE)
        {
            return true;
        }
    }

    return false;
}
