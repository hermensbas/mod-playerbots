/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgGoGrind.h"
#include "NewRpgHelpers.h"
#include "NewRpgInfo.h"
#include "PlayerbotAI.h"

bool NewRpgGoGrindAction::Execute(Event /*event*/)
{
    if (SearchQuestGiverAndAcceptOrReward())
    {
        return true;
    }
    if (auto* data = std::get_if<NewRpgInfo::GoGrind>(&botAI->rpgInfo.data))
    {
        return MoveFarTo(data->pos, /*countRetry*/ true, /*isBeside*/ true);
    }

    return false;
}
