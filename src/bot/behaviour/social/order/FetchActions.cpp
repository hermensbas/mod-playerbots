/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "FetchActions.h"

#include <algorithm>
#include <cmath>
#include <map>

#include "Event.h"
#include "FetchOrderValue.h"
#include "LootObjectStack.h"
#include "Playerbots.h"
#include "Timer.h"

namespace
{
/// The object in the link, or nullptr. Tells it when the bot does not see it.
GameObject* FindObject(PlayerbotAI* botAI, std::string const& text)
{
    // "get ready" is not for the bot.
    GuidVector const guids = ChatHelper::parseGameobjects(text);
    if (guids.empty())
    {
        return nullptr;
    }

    for (ObjectGuid const& guid : guids)
    {
        if (GameObject* object = botAI->GetGameObject(guid);
            object && botAI->GetBot()->IsWithinDistInMap(object, sPlayerbotAIConfig.SightDistance))
        {
            return object;
        }
    }

    botAI->TellError("I cannot see that object from here. \"survey\" tells what I can collect");
    return nullptr;
}
}  // namespace

bool SurveyAction::Execute(Event /*event*/)
{
    // Of each kind the nearest one
    std::map<uint32, GameObject*> objects;
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest game objects no los"))
    {
        GameObject* object = botAI->GetGameObject(guid);
        if (!object || !LootObject(bot, guid).IsLootPossible(bot, /*isByOrder*/ true))
        {
            continue;
        }

        GameObject*& nearest = objects[object->GetEntry()];
        if (!nearest || bot->GetDistance(object) < bot->GetDistance(nearest))
        {
            nearest = object;
        }
    }

    if (objects.empty())
    {
        botAI->TellMaster("I see nothing to collect here");
        return true;
    }

    std::string text = "I can collect: ";
    for (auto const& [entry, object] : objects)
    {
        text += chat->FormatGameobject(object);
    }

    botAI->TellMasterNoFacing(text);
    return true;
}

bool FindObjectAction::Execute(Event event)
{
    GameObject* object = FindObject(botAI, event.getParam());
    if (!object)
    {
        return false;
    }

    float const angle = object->GetAngle(bot);
    float const distance = std::min(INTERACTION_DISTANCE * 0.5f, bot->GetDistance(object));
    float const x = object->GetPositionX() + std::cos(angle) * distance;
    float const y = object->GetPositionY() + std::sin(angle) * distance;
    float z = object->GetPositionZ();
    bot->UpdateAllowedPositionZ(x, y, z);

    botAI->Reset();
    botAI->rpgInfo.ChangeToIdle();
    botAI->ChangeStrategy("+stay,-follow,-wander,-guard,-passive,-fetch", BOT_STATE_NON_COMBAT);
    botAI->ChangeStrategy("+stay,-follow,-wander,-guard,-passive", BOT_STATE_COMBAT);
    SetReturnPosition(x, y, z);
    SetStayPosition(x, y, z);
    botAI->TellMaster("I go to " + chat->FormatGameobject(object) + " and wait there. Say follow to call me back");
    return true;
}

bool GetObjectAction::Execute(Event event)
{
    GameObject* object = FindObject(botAI, event.getParam());
    if (!object)
    {
        return false;
    }

    LootObject loot(bot, object->GetGUID());
    if (loot.IsEmpty() || !loot.IsLootPossible(bot, /*isByOrder*/ true))
    {
        char const* reason = "there is nothing in it that I can take";
        if (loot.skillId != SKILL_NONE && !botAI->HasSkill(SkillType(loot.skillId)))
        {
            reason = "I do not have the skill for it";
        }
        else if (loot.skillId != SKILL_NONE && loot.reqSkillValue > uint32(bot->GetSkillValue(loot.skillId)))
        {
            reason = "my skill is too low";
        }
        else if (loot.reqItem && !bot->HasItemCount(loot.reqItem))
        {
            reason = "I do not have the key";
        }

        botAI->TellError("I cannot get " + chat->FormatGameobject(object) + ": " + reason);
        return false;
    }

    FetchOrder order = AI_VALUE(FetchOrder, "fetch order");
    if (!botAI->HasStrategy("fetch", BOT_STATE_NON_COMBAT))
    {
        order.lastStrategy.clear();
        for (char const* const name : {"follow", "stay", "guard", "wander"})
        {
            if (order.lastStrategy.empty() && botAI->HasStrategy(name, BOT_STATE_NON_COMBAT))
            {
                order.lastStrategy = name;
            }
        }
    }

    order.object = object->GetGUID();
    order.since = getMSTime();
    order.isOpened = false;
    SET_AI_VALUE(FetchOrder, "fetch order", order);
    botAI->ChangeStrategy("+fetch,-follow,-stay,-guard,-wander", BOT_STATE_NON_COMBAT);
    botAI->TellMaster("I get " + chat->FormatGameobject(object) + " and come back");
    return true;
}

bool FetchObjectAction::isUseful()
{
    return !bot->IsNonMeleeSpellCast(true) && !bot->IsInCombat();
}

bool FetchObjectAction::Execute(Event event)
{
    constexpr uint32 MAX_TIME = 90 * IN_MILLISECONDS;
    FetchOrder order = AI_VALUE(FetchOrder, "fetch order");
    // Another order of the player.
    for (char const* const name : {"follow", "stay", "guard", "wander"})
    {
        if (botAI->HasStrategy(name, BOT_STATE_NON_COMBAT))
        {
            botAI->ChangeStrategy("-fetch", BOT_STATE_NON_COMBAT);
            return false;
        }
    }

    // The loot window is open: "store loot" takes what is in it.
    if (order.object && bot->GetLootGUID() == order.object)
    {
        order.isOpened = true;
        SET_AI_VALUE(FetchOrder, "fetch order", order);
        return false;
    }

    GameObject const* object = order.object ? botAI->GetGameObject(order.object) : nullptr;
    LootObject loot(bot, order.object);
    bool const isTooLate = GetMSTimeDiffToNow(order.since) > MAX_TIME;
    if (!object || order.isOpened || isTooLate || !loot.IsLootPossible(bot))
    {
        if (object && isTooLate)
        {
            botAI->TellError("I could not get " + chat->FormatGameobject(botAI->GetGameObject(order.object)));
        }

        ComeBack();
        return true;
    }

    SET_AI_VALUE(LootObject, "loot target", loot);
    return botAI->DoSpecificAction(object->IsAtInteractDistance(bot) ? "open loot" : "move to loot", event, true);
}

void FetchObjectAction::ComeBack()
{
    std::string const lastStrategy = AI_VALUE(FetchOrder, "fetch order").lastStrategy;
    SET_AI_VALUE(FetchOrder, "fetch order", FetchOrder());
    botAI->ChangeStrategy(lastStrategy.empty() ? "-fetch" : "-fetch,+" + lastStrategy, BOT_STATE_NON_COMBAT);
}
