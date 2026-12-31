/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SkillAction.h"

#include "DBCStores.h"
#include "Event.h"
#include "Playerbots.h"
#include "SpellMgr.h"

bool SkillAction::Execute(Event event)
{
    constexpr std::string_view UNLEARN = "unlearn ";
    std::string name = event.getParam();
    bool const isToUnlearn = name.starts_with(UNLEARN);
    if (isToUnlearn)
    {
        name = name.substr(UNLEARN.size());
    }

    bool isFound = false;
    for (SkillLineEntry const* skill : sSkillLineStore)
    {
        if (!bot->HasSkill(skill->id) || (!name.empty() && !StringContainsStringI(skill->name[LOCALE_enUS], name)))
        {
            continue;
        }

        isFound = true;
        std::string const link = ChatHelper::FormatSkill(skill->id);
        if (!isToUnlearn)
        {
            botAI->TellMasterNoFacing(Acore::StringFormat("{} {}/{}", link, bot->GetPureSkillValue(skill->id),
                                                          bot->GetPureMaxSkillValue(skill->id)));
            continue;
        }

        // The professions of a random bot are its own.
        if (sPlayerbotAIConfig.IsInRandomAccountList(bot->GetSession()->GetAccountId()) ||
            !IsPrimaryProfessionSkill(skill->id))
        {
            botAI->TellError("I cannot forget " + link);
            return false;
        }

        bot->SetSkill(skill->id, 0, 0, 0);
        botAI->TellMaster("I forgot " + link);
        return true;
    }

    if (!isFound)
    {
        botAI->TellError("I do not have this skill");
    }

    return isFound;
}
