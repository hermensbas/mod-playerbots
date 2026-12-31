/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "WhereAction.h"

#include <array>
#include <cmath>

#include "Corpse.h"
#include "DBCStores.h"
#include "Event.h"
#include "Group.h"
#include "Playerbots.h"

char const* WhereAction::GetDirection(Position const& from, Position const& to)
{
    constexpr std::array DIRECTIONS = {"north", "northwest", "west", "southwest",
                                       "south", "southeast", "east", "northeast"};
    float const angle = Position::NormalizeOrientation(from.GetAngle(&to));
    return DIRECTIONS[std::size_t(std::lround(angle / (M_PI / 4))) % DIRECTIONS.size()];
}

bool WhereAction::Execute(Event event)
{
    Player* owner = event.getOwner() ? event.getOwner() : GetMaster();
    if (!owner)
    {
        return false;
    }

    AreaTableEntry const* area = sAreaTableStore.LookupEntry(bot->GetAreaId());
    AreaTableEntry const* zone = sAreaTableStore.LookupEntry(bot->GetZoneId());
    std::string text = "I am in ";
    if (area && area != zone)
    {
        text += PlayerbotAI::GetLocalizedAreaName(area) + ", ";
    }

    text += zone ? PlayerbotAI::GetLocalizedAreaName(zone) : "a place without a name";
    if (owner->GetMapId() == bot->GetMapId())
    {
        text += Acore::StringFormat(", {:.0f} yards to the {} of you", owner->GetExactDist2d(bot),
                                    GetDirection(*owner, *bot));
    }

    if (Corpse const* corpse = bot->GetCorpse(); corpse && !bot->IsAlive())
    {
        text += Acore::StringFormat(". I am dead, and my corpse is {:.0f} yards away", bot->GetExactDist2d(corpse));
    }
    else if (Unit const* victim = bot->GetVictim(); victim && bot->IsInCombat())
    {
        text += ". I fight " + victim->GetName();
    }
    else if (bot->IsInFlight())
    {
        text += ". I sit on a flying beast";
    }
    else if (!botAI->HasGameClientMaster())
    {
        text += ". " + botAI->rpgInfo.ToString();
    }

    // From cmangos: its group, and whether it is stuck.
    Group const* group = bot->GetGroup();
    Player* leader = botAI->GetGroupLeader();
    if (group && leader == bot)
    {
        text += Acore::StringFormat(". I lead a group of {}", group->GetMembersCount());
    }
    else if (group && leader && leader != owner)
    {
        text += ". I follow " + leader->GetName();
    }

    constexpr uint32 STUCK_TIME = MINUTE;
    if (botAI->rpgInfo.IsTraveling() && AI_VALUE2(uint32, "time since last change", "current position") > STUCK_TIME)
    {
        text += ". I am stuck";
    }

    bot->Whisper(text, LANG_UNIVERSAL, owner);
    return true;
}
