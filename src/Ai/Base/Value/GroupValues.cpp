/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GroupValues.h"
#include "Playerbots.h"
#include "ServerFacade.h"

GuidVector GroupMembersValue::Calculate()
{
    GuidVector members;

    Group* group = bot->GetGroup();
    if (group)
    {
        for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
        {
            members.push_back(ref->GetSource()->GetGUID());
        }
    }
    else
        members.push_back(bot->GetGUID());

    return members;
}

bool IsFollowingPartyValue::Calculate()
{
    if (botAI->GetGroupLeader() == bot)
        return true;

    if (botAI->HasFollowStrategy())
        return true;

    return false;
};

bool IsNearLeaderValue::Calculate()
{
    Player* groupLeader = botAI->GetGroupLeader();

    if (!groupLeader)
        return false;

    if (groupLeader == bot)
        return true;

    return ServerFacade::instance().GetDistance2d(bot, botAI->GetGroupLeader()) < sPlayerbotAIConfig.SightDistance;
}

bool BoolANDValue::Calculate()
{
    std::vector<std::string> values = split(getQualifier(), ',');

    for (auto value : values)
    {
        if (!AI_VALUE(bool, value))
            return false;
    }

    return true;
}

uint32 GroupBoolCountValue::Calculate()
{
    uint32 count = 0;

    for (ObjectGuid guid : AI_VALUE(GuidVector, "group members"))
    {
        Player* player = ObjectAccessor::FindPlayer(guid);

        if (!botAI->IsSafe(player) || !GET_PLAYERBOT_AI(player))
            continue;

        if (PAI_VALUE2(bool, "and", getQualifier()))
            ++count;
    }

    return count;
};

bool GroupBoolANDValue::Calculate()
{
    for (ObjectGuid guid : AI_VALUE(GuidVector, "group members"))
    {
        Player* player = ObjectAccessor::FindPlayer(guid);

        if (!botAI->IsSafe(player) || !GET_PLAYERBOT_AI(player))
            continue;

        if (!PAI_VALUE2(bool, "and", getQualifier()))
            return false;
    }

    return true;
};

bool GroupBoolORValue::Calculate()
{
    for (ObjectGuid guid : AI_VALUE(GuidVector, "group members"))
    {
        Player* player = ObjectAccessor::FindPlayer(guid);

        if (!botAI->IsSafe(player) || !GET_PLAYERBOT_AI(player))
            continue;

        if (PAI_VALUE2(bool, "and", getQualifier()))
            return true;
    }

    return false;
};

bool GroupReadyValue::Calculate()
{
    bool inDungeon = !WorldPosition(bot).isOverworld();

    for (ObjectGuid guid : AI_VALUE(GuidVector, "group members"))
    {
        Player* member = ObjectAccessor::FindPlayer(guid);

        if (!member)
            continue;

        if (inDungeon)  // In dungeons all following members need to be alive before continueing.
        {
            PlayerbotAI* memberAi = GET_PLAYERBOT_AI(member);

            // A ghost is outside, on another map. It comes back.
            bool const isFollowing = !memberAi || !botAI->IsSafe(member) ||
                                     memberAi->HasFollowStrategy();

            if (!member->IsAlive() && isFollowing)
                return false;
        }

        // We only wait for members that are in range otherwise we might be waiting for bots stuck in dead loops
        // forever.
        if (botAI->GetGroupLeader() &&
            ServerFacade::instance().GetDistance2d(member, botAI->GetGroupLeader()) > sPlayerbotAIConfig.SightDistance)
            continue;

        if (!botAI->IsSafe(member) || member->IsInCombat())
            continue;

        if (member->GetHealthPct() < sPlayerbotAIConfig.AlmostFullHealth &&
            (AI_VALUE(uint8, "attacker count") || AI_VALUE(Unit*, "enemy player target") ||
             AI_VALUE(Unit*, "dps target")))
            return false;

        if (!member->GetPower(POWER_MANA))
            continue;

        float mana = (static_cast<float>(member->GetPower(POWER_MANA)) / member->GetMaxPower(POWER_MANA)) * 100;

        if (mana < sPlayerbotAIConfig.MediumMana)
            return false;
    }

    return true;
};
