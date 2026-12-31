/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "LeaveGroupAction.h"
#include "Event.h"
#include "Group.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"

bool LeaveGroupAction::Execute(Event event)
{
    // cmangos: the groups are shared with players on other maps.
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return true;
    }

    Player* player = event.getOwner();
    if (player && (player == botAI->GetMaster() || player == bot))
    {
        return Leave();
    }

    return false;
}

bool PartyCommandAction::Execute(Event event)
{
    // cmangos: the groups are shared with players on other maps.
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return true;
    }

    WorldPacket& p = event.getPacket();
    p.rpos(0);
    uint32 operation;
    std::string member;

    p >> operation >> member;

    if (operation != PARTY_OP_LEAVE)
    {
        return false;
    }
    // Only leave if master has left the party, and randombot cannot set new master.
    Player* master = GetMaster();
    if (master && member == master->GetName())
    {
        if (sRandomPlayerbotMgr.IsRandomBot(bot))
        {
            Player* newMaster = botAI->FindNewMaster();
            if (newMaster || bot->InBattleground())
            {
                botAI->SetMaster(newMaster);
                return false;
            }
        }
        return Leave();
    }
    return false;
}

bool UninviteAction::Execute(Event event)
{
    // cmangos: the groups are shared with players on other maps.
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return true;
    }

    WorldPacket& p = event.getPacket();
    if (p.GetOpcode() == CMSG_GROUP_UNINVITE)
    {
        p.rpos(0);
        std::string memberName;
        p >> memberName;

        // player not found
        if (!normalizePlayerName(memberName))
        {
            return false;
        }

        if (bot->GetName() == memberName)
        {
            return Leave();
        }
    }

    if (p.GetOpcode() == CMSG_GROUP_UNINVITE_GUID)
    {
        p.rpos(0);
        ObjectGuid guid;
        p >> guid;

        if (bot->GetGUID() == guid)
        {
            return Leave();
        }
    }

    return false;
}

bool LeaveGroupAction::Leave()
{
    if (!botAI)
    {
        return false;
    }

    Player* master = botAI->GetMaster();
    if (master)
    {
        botAI->TellMaster(PlayerbotTextMgr::instance().GetBotTextOrDefault("goodbye", "Goodbye!", {}),
                          PLAYERBOT_SECURITY_TALK);
    }

    botAI->LeaveOrDisbandGroup();
    return true;
}

bool LeaveFarAwayAction::Execute(Event event)
{
    // cmangos: the groups are shared with players on other maps.
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return true;
    }

    // allow bot to leave party when they want
    return Leave();
}

// As in cmangos. Only for groups of random bots: a group with a player in it is for the player to end.
bool LeaveFarAwayAction::isUseful()
{
    // Without experience, loot or progress in a quest for this long, the group is of no use.
    constexpr uint32 USELESS_TIME = 15 * MINUTE;
    constexpr uint32 MAX_DEATHS = 4;

    if (bot->InBattleground())
    {
        return false;
    }

    if (bot->InBattlegroundQueue())
    {
        return false;
    }

    // The dungeon finder ends its groups itself.
    Group const* group = bot->GetGroup();
    if (!group || group->isLFGGroup())
    {
        return false;
    }

    Player* groupLeader = botAI->GetGroupLeader();
    if (!groupLeader || !GET_PLAYERBOT_AI(groupLeader) || IsSelfBot(groupLeader) || botAI->HasGameClientMaster() ||
        !sRandomPlayerbotMgr.IsRandomBot(bot) || PlayerbotAI::HasPlayer(group))
    {
        return false;
    }

    if (!sPlayerbotAIConfig.RandomBotGroupNearby)
    {
        return true;
    }

    if (botAI->GetGrouperType() == GrouperType::SOLO)
    {
        return true;
    }

    if (AI_VALUE(uint32, "death count") > MAX_DEATHS)
    {
        return true;
    }

    if (bot->GetGuildId() == groupLeader->GetGuildId())
    {
        if (bot->GetLevel() > groupLeader->GetLevel() + 5)
        {
            if (AI_VALUE(bool, "should get money"))
            {
                return false;
            }
        }
    }

    if (abs(int32(groupLeader->GetLevel() - bot->GetLevel())) > 4)
    {
        return true;
    }

    return AI_VALUE2(uint32, "time since last change", "progress") > USELESS_TIME;
}
