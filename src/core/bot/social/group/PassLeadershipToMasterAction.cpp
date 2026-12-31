/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "PassLeadershipToMasterAction.h"
#include "Event.h"
#include "ObjectAccessor.h"
#include "Playerbots.h"

bool PassLeadershipToMasterAction::Execute(Event /*event*/)
{
    if (Player* master = GetMaster())
    {
        if (master && master != bot && bot->GetGroup() && bot->GetGroup()->IsMember(master->GetGUID()))
        {
            // cmangos: the group is shared with players on other maps.
            botAI->RunInWorldThread(
                [leaderGuid = master->GetGUID()](Player* bot)
                {
                    Group* group = bot->GetGroup();
                    if (!group || !group->IsMember(leaderGuid) || !ObjectAccessor::FindPlayer(leaderGuid))
                    {
                        return;
                    }

                    group->ChangeLeader(leaderGuid);
                    group->SendUpdate();
                });

            if (!message.empty())
            {
                botAI->TellMasterNoFacing(message);
            }

            if (sRandomPlayerbotMgr.IsRandomBot(bot))
            {
                botAI->ResetStrategies();
                botAI->Reset();
            }

            return true;
        }
    }

    return false;
}

bool PassLeadershipToMasterAction::isUseful()
{
    return botAI->IsAltBot() && bot->GetGroup() && bot->GetGroup()->IsLeader(bot->GetGUID());
}

bool GiveLeaderAction::isUseful()
{
    return (IsRealPlayer(botAI->GetMaster()) || IsSelfBot(botAI->GetMaster())) && bot->GetGroup() &&
           bot->GetGroup()->IsLeader(bot->GetGUID());
}
