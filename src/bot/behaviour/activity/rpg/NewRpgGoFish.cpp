/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgGoFish.h"
#include "FishValues.h"
#include "NewRpgHelpers.h"
#include "NewRpgInfo.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"
#include "Timer.h"

namespace
{
constexpr float FISH_ARRIVE_RANGE = 10.0f;
constexpr float FISH_SPOT_TAKEN_RANGE = 2.0f;
// A bot that did not cast its line for this time goes to another place.
constexpr uint32 FISH_IDLE_TIME = MINUTE * IN_MILLISECONDS;
}  // namespace

bool NewRpgGoFishAction::Execute(Event /*event*/)
{
    NewRpgInfo& info = botAI->rpgInfo;
    auto* data = std::get_if<NewRpgInfo::GoFish>(&info.data);
    if (!data)
    {
        return false;
    }

    if (bot->GetMapId() != data->pos.GetMapId() || AI_VALUE(uint8, "bag space") > 80 ||
        !FishingHelpers::FindFishingPole(bot))
    {
        info.ChangeToIdle();
        return true;
    }

    float const distance = bot->GetExactDist2d(&data->pos);
    if (data->lastReach && distance <= FishingHelpers::FISHING_RANGE)
    {
        // This action has its turn only when the strategy "fish" has nothing to do.
        if (GetMSTimeDiffToNow(data->lastCast) < FISH_IDLE_TIME)
        {
            return false;
        }

        if (!NewRpgHelpers::ChooseOtherFishSpot(botAI))
        {
            info.ChangeToIdle();
        }

        return true;
    }

    data->lastReach = 0;
    if (distance > FISH_ARRIVE_RANGE)
    {
        return MoveFarTo(data->pos);
    }

    if (IsSpotTaken(data->pos) && NewRpgHelpers::ChooseOtherFishSpot(botAI))
    {
        return true;
    }

    data->lastReach = getMSTime();
    data->lastCast = data->lastReach;
    // The time on the way does not count for the visit.
    info.startT += info.EndTravel();
    return true;
}

bool NewRpgGoFishAction::IsSpotTaken(WorldPosition const& spot)
{
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest friendly players"))
    {
        if (Player const* player = ObjectAccessor::FindPlayer(guid);
            player && player != bot && player->GetExactDist2d(&spot) < FISH_SPOT_TAKEN_RANGE)
        {
            return true;
        }
    }

    return false;
}
