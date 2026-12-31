/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AoeHealValues.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"

uint8 AoeHealValue::Calculate()
{
    float maxHealth = 0;
    if (qualifier == "low")
    {
        maxHealth = sPlayerbotAIConfig.LowHealth;
    }
    else if (qualifier == "medium")
    {
        maxHealth = sPlayerbotAIConfig.MediumHealth;
    }
    else if (qualifier == "critical")
    {
        maxHealth = sPlayerbotAIConfig.CriticalHealth;
    }
    else if (qualifier == "almost full")
    {
        maxHealth = sPlayerbotAIConfig.AlmostFullHealth;
    }

    return CountHurt(botAI, maxHealth, sPlayerbotAIConfig.SightDistance);
}

uint8 AoeHealValue::CountHurt(PlayerbotAI* botAI, float maxHealth, float range, bool isOwnSubgroupOnly)
{
    Player* bot = botAI->GetBot();
    Group* group = bot->GetGroup();
    if (!group)
    {
        return 0;
    }

    uint8 count = 0;
    Group::MemberSlotList const& groupSlot = group->GetMemberSlots();
    for (Group::member_citerator itr = groupSlot.begin(); itr != groupSlot.end(); itr++)
    {
        Player* player = ObjectAccessor::FindPlayer(itr->guid);
        if (!botAI->IsSafe(player) || !player->IsAlive())
        {
            continue;
        }

        if (player->GetDistance(bot) >= range || (isOwnSubgroupOnly && !bot->IsInSameGroupWith(player)))
        {
            continue;
        }

        float percent = (static_cast<float>(player->GetHealth()) / player->GetMaxHealth()) * 100;
        if (percent <= maxHealth)
        {
            ++count;
        }
    }

    return count;
}
