/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgGoExplore.h"

#include "BotEventCounter.h"
#include "NewRpgHelpers.h"
#include "NewRpgInfo.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"
#include "Timer.h"

// It takes and hands in no quests on the way: these would only make its log longer, far from the others.
bool NewRpgGoExploreAction::Execute(Event /*event*/)
{
    constexpr float ARRIVAL_RANGE = 10.0f;
    // The core looks at the area of a player from time to time.
    constexpr uint32 DISCOVER_TIME = 10 * IN_MILLISECONDS;
    constexpr uint32 AREAS_PER_TRIP = 5;
    NewRpgInfo& info = botAI->rpgInfo;
    auto* data = std::get_if<NewRpgInfo::GoExplore>(&info.data);
    if (!data)
    {
        return false;
    }

    // It can be in the area before it is at the place.
    if (NewRpgHelpers::IsAreaExplored(bot, data->areaId))
    {
        sBotEventCounter.Add(bot, BotEvent::AREA_DISCOVERED);
        uint32 const found = data->found + 1;
        if (found >= AREAS_PER_TRIP || !StartExploring(WorldPosition(data->start), data->range, found))
        {
            info.ChangeToIdle();
        }

        return true;
    }

    if (bot->GetMapId() != data->pos.GetMapId() || bot->GetExactDist2d(data->pos) > ARRIVAL_RANGE)
    {
        data->lastReach = 0;
        return MoveFarTo(data->pos);
    }

    if (!data->lastReach)
    {
        data->lastReach = getMSTime();
        info.startT += info.EndTravel();
    }

    if (GetMSTimeDiffToNow(data->lastReach) < DISCOVER_TIME)
    {
        return false;
    }

    // The place is in another area after all.
    info.ChangeToIdle();
    return true;
}
