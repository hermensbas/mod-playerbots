/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "DistanceValue.h"
#include "Formations.h"
#include "LootObjectStack.h"
#include "NewRpgHelpers.h"
#include "Playerbots.h"
#include "PositionValue.h"
#include "ServerFacade.h"

// Farther than any range.
constexpr float ON_ANOTHER_MAP = 100000.0f;

float DistanceValue::Calculate()
{
    if (qualifier == "loot target")
    {
        LootObject loot = AI_VALUE(LootObject, qualifier);
        if (loot.IsEmpty())
            return 0.0f;

        WorldObject* obj = loot.GetWorldObject(bot);
        if (!obj || !obj->IsInWorld())
            return 0.0f;

        return ServerFacade::instance().GetDistance2d(botAI->GetBot(), obj);
    }

    if (qualifier.find("position_") == 0)
    {
        std::string const position = qualifier.substr(9);
        PositionInfo pos = context->GetValue<PositionMap&>("position")->Get()[position];
        if (!pos.isSet())
            return 0.0f;

        if (botAI->GetBot()->GetMapId() != pos.mapId)
            return 0.0f;

        return ServerFacade::instance().GetDistance2d(botAI->GetBot(), pos.x, pos.y);
    }

    Unit* target = nullptr;
    if (qualifier == "last long move")
    {
        WorldPosition target = AI_VALUE(WorldPosition, qualifier);
        return target.distance(botAI->GetBot());
    }
    else if (qualifier == "home bind")
    {
        WorldPosition target = AI_VALUE(WorldPosition, qualifier);
        return target.distance(botAI->GetBot());
    }
    else if (qualifier == "current target")
    {
        Unit* target = AI_VALUE(Unit*, qualifier);
        if (!target || !target->IsInWorld())
            return 0.0f;

        return bot->GetDistance2d(target);
    }
    else
    {
        target = AI_VALUE(Unit*, qualifier);
        if (target && target == GetMaster() && target != bot)
        {
            if (target->FindMap() != bot->FindMap())
                return ON_ANOTHER_MAP;

            Formation* formation = AI_VALUE(Formation*, "formation");
            WorldLocation loc = formation->GetLocation();
            // Without a place in the formation it was the distance to the middle of the map.
            if (!Formation::IsNullLocation(loc))
                return ServerFacade::instance().GetDistance2d(botAI->GetBot(), loc.GetPositionX(), loc.GetPositionY());
        }
    }

    if (!target || !target->IsInWorld())
        return 0.0f;

    if (target == botAI->GetBot())
        return 0.0f;

    return ServerFacade::instance().GetDistance2d(botAI->GetBot(), target);
}

float FollowDistanceValue::Calculate()
{
    Player* leader = botAI->GetMaster() ? botAI->GetMaster() : botAI->GetGroupLeader();
    if (!leader || leader == bot)
        return 0.0f;

    // It is busy with something of its own: the player sent it somewhere, or it is not in the group of the player.
    if (botAI->rpgInfo.GetStatus() != RPG_IDLE && !NewRpgHelpers::IsLed(botAI))
        return 0.0f;

    // Also from a ship or a lift to the shore: the bot has to come at once.
    if (!botAI->IsSafe(leader) || leader->GetTransport() != bot->GetTransport())
        return ON_ANOTHER_MAP;

    WorldLocation const place = AI_VALUE(Formation*, "formation")->GetLocation();
    return Formation::IsNullLocation(place) ? bot->GetExactDist(leader) : bot->GetExactDist(&place);
}

bool InsideTargetValue::Calculate()
{
    Unit* target = AI_VALUE(Unit*, qualifier);
    if (!target || !target->IsInWorld() || target == botAI->GetBot())
        return false;

    float dist = ServerFacade::instance().GetDistance2d(botAI->GetBot(), target->GetPositionX(), target->GetPositionY());
    return ServerFacade::instance().IsDistanceLessThan(dist, target->GetCombatReach());
}
