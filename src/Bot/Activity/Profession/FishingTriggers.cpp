/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "FishingTriggers.h"
#include "Playerbots.h"

bool CanJoinFishingTrigger::IsActive()
{
    return AI_VALUE(bool, "can join fishing");
}

bool CanFishTrigger::IsActive()
{
    return AI_VALUE(bool, "can fish");
}

bool CanOpenFishingBobberTrigger::IsActive()
{
    return AI_VALUE(bool, "can open fishing bobber");
}

bool DoneFishingTrigger::IsActive()
{
    return AI_VALUE(bool, "done fishing");
}
