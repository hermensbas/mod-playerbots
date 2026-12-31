/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SpellTargetsValue.h"

#include <algorithm>

#include "Group.h"
#include "Playerbots.h"

bool SpellTargetsValue::HasOrder(PlayerbotAI* botAI, std::string const& name)
{
    AiObjectContext* context = botAI->GetAiObjectContext();
    GuidVector const members = AI_VALUE(GuidVector, name);
    Group const* group = members.empty() ? nullptr : botAI->GetBot()->GetGroup();
    return group && std::ranges::any_of(members, [group](ObjectGuid guid) { return group->IsMember(guid); });
}

std::vector<Player*> SpellTargetsValue::GetNear(PlayerbotAI* botAI, std::string const& name)
{
    Player* bot = botAI->GetBot();
    AiObjectContext* context = botAI->GetAiObjectContext();
    GuidVector const members = AI_VALUE(GuidVector, name);
    Group const* group = members.empty() ? nullptr : bot->GetGroup();
    std::vector<Player*> found;
    if (!group)
    {
        return found;
    }

    for (ObjectGuid const guid : members)
    {
        if (Player* member = group->IsMember(guid) ? ObjectAccessor::GetPlayer(*bot, guid) : nullptr;
            member && bot->IsWithinDistInMap(member, sPlayerbotAIConfig.SpellDistance))
        {
            found.push_back(member);
        }
    }

    return found;
}
