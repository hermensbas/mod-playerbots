/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GroupLeaderValue.h"
#include "Playerbots.h"

Unit* GroupLeaderValue::Calculate()
{
    // "follow target"
    Player* followed = botAI->GetFollowTarget();
    return followed && followed != botAI->GetMaster() ? followed : botAI->GetGroupLeader();
}
