/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "OrderActions.h"

#include "CharacterCache.h"
#include "CombatOrderValue.h"
#include "Event.h"
#include "AttackersValue.h"
#include "Group.h"
#include "Playerbots.h"

Player* OrderAction::FindMember(std::string name)
{
    Group* group = bot->GetGroup();
    ObjectGuid const guid = normalizePlayerName(name) ? sCharacterCache->GetCharacterGuidByName(name) : ObjectGuid();
    Player* player =
        guid && guid != bot->GetGUID() && group && group->IsMember(guid) ? ObjectAccessor::FindPlayer(guid) : nullptr;
    if (!player)
    {
        botAI->TellError(name + " is not in my group");
    }

    return player;
}

bool FollowTargetAction::Execute(Event event)
{
    std::string const name = event.getParam();
    if (name.empty() || name == "none")
    {
        SET_AI_VALUE(ObjectGuid, "follow target", ObjectGuid::Empty);
        botAI->TellMaster("I follow you");
        return true;
    }

    Player const* player = FindMember(name);
    if (!player)
    {
        return false;
    }

    SET_AI_VALUE(ObjectGuid, "follow target", player->GetGUID());
    if (!botAI->HasFollowStrategy())
    {
        botAI->ChangeStrategy("+follow,-stay,-guard", BOT_STATE_NON_COMBAT);
    }

    botAI->TellMaster("I follow " + player->GetName());
    return true;
}

bool CombatOrderAction::Execute(Event event)
{
    std::string const text = event.getParam();
    std::string const what = text.substr(0, text.find(' '));
    if (what == "none")
    {
        SET_AI_VALUE(CombatOrder, "combat order", CombatOrder());
        botAI->TellMaster("I choose my enemies on my own");
        return true;
    }

    if ((what != "assist" && what != "protect") || what == text)
    {
        botAI->TellError("Say: order assist <name>, order protect <name> or order none");
        return false;
    }

    Player const* player = FindMember(text.substr(what.size() + 1));
    if (!player)
    {
        return false;
    }

    bool const isToProtect = what == "protect";
    SET_AI_VALUE(CombatOrder, "combat order", (CombatOrder{player->GetGUID(), isToProtect}));
    // Without one of these it would not look for a target.
    if (!botAI->HasStrategy("tank assist", BOT_STATE_COMBAT) && !botAI->HasStrategy("dps assist", BOT_STATE_COMBAT) &&
        !PlayerbotAI::IsHeal(bot))
    {
        botAI->ChangeStrategy("+dps assist", BOT_STATE_COMBAT);
    }

    botAI->TellMaster((isToProtect ? "I protect " : "I assist ") + player->GetName());
    return true;
}
