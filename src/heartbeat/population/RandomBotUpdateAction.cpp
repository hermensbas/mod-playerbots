/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "RandomBotUpdateAction.h"
#include "Event.h"
#include "Playerbots.h"

bool RandomBotUpdateAction::Execute(Event event)
{
    // ProcessBot belongs to the manager, and that one works in the world thread.
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return true;
    }

    if (!sRandomPlayerbotMgr.IsRandomBot(bot))
    {
        return false;
    }

    if (bot->GetGroup() && botAI->GetGroupLeader())
    {
        PlayerbotAI* groupLeaderBotAI = GET_PLAYERBOT_AI(botAI->GetGroupLeader());
        if (!groupLeaderBotAI || IsSelfBot(botAI->GetGroupLeader()))
        {
            return true;
        }
    }

    if (botAI->HasPlayerNearby())
    {
        return true;
    }

    return sRandomPlayerbotMgr.ProcessBot(bot);
}

bool RandomBotUpdateAction::isUseful()
{
    return AI_VALUE(bool, "random bot update");
}
