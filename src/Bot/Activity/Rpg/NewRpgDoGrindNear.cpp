/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgDoGrindNear.h"
#include "NewRpgInfo.h"
#include "PlayerbotAI.h"
#include <algorithm>

bool NewRpgDoGrindNearAction::Execute(Event /*event*/)
{
    if (SearchQuestGiverAndAcceptOrReward())
        return true;

    auto* data = std::get_if<NewRpgInfo::DoGrindNear>(&botAI->rpgInfo.data);
    if (!data)
        return false;

    constexpr float WANDER_RANGE = 100.0f;
    constexpr float WANDER_STEP = 50.0f;
    // Beside its player it does not go farther than it may.
    float const range = botAI->rpgInfo.staysNearPlayer ? std::min(WANDER_RANGE, botAI->GetRange("wandermax") / 2.0f)
                                                       : WANDER_RANGE;
    return RoamNear(data->pos, range, std::min(WANDER_STEP, range));
}
