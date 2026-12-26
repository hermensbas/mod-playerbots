/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgGoCity.h"
#include "NewRpgHelpers.h"
#include "NewRpgInfo.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"
#include "Random.h"
#include "Timer.h"

namespace
{
constexpr float CITY_STOP_RANGE = 3.0f;
constexpr float CITY_STOP_HEIGHT_RANGE = 5.0f;
// After this many moves without a way the bot goes to the next place.
constexpr uint32 CITY_STOP_MOVE_FAILS = 3;
constexpr uint32 CITY_STOP_TIME_MIN = 15 * IN_MILLISECONDS;
constexpr uint32 CITY_STOP_TIME_MAX = 60 * IN_MILLISECONDS;
constexpr uint32 CITY_EMOTE_TIME_MIN = 5 * IN_MILLISECONDS;
constexpr uint32 CITY_EMOTE_TIME_MAX = 15 * IN_MILLISECONDS;
constexpr float CITY_NPC_RANGE = 6.0f;
}  // namespace

// The bot looks busy with the banker, the auctioneer or the mailbox in front of it (cmangos RpgEmoteAction).
void NewRpgGoCityAction::PlayEmoteAtStop()
{
    constexpr uint32 emotes[] = {EMOTE_ONESHOT_TALK, EMOTE_ONESHOT_TALK, EMOTE_ONESHOT_QUESTION,
                                 EMOTE_ONESHOT_EXCLAMATION, EMOTE_ONESHOT_YES, EMOTE_ONESHOT_NO};
    constexpr uint32 services = UNIT_NPC_FLAG_BANKER | UNIT_NPC_FLAG_AUCTIONEER | UNIT_NPC_FLAG_TRAINER |
                                UNIT_NPC_FLAG_INNKEEPER | UNIT_NPC_FLAG_BATTLEMASTER | UNIT_NPC_FLAG_STABLEMASTER;

    Creature* npc = nullptr;
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest npcs"))
    {
        Creature* creature = botAI->GetCreature(guid);
        if (creature && creature->HasNpcFlag(NPCFlags(services)) && bot->GetDistance(creature) < CITY_NPC_RANGE &&
            (!npc || bot->GetDistance(creature) < bot->GetDistance(npc)))
            npc = creature;
    }

    if (!npc)
    {
        bot->HandleEmoteCommand(EMOTE_ONESHOT_USE_STANDING);
        return;
    }

    bot->HandleEmoteCommand(emotes[urand(0, std::size(emotes) - 1)]);
    if (roll_chance_i(50))
        npc->HandleEmoteCommand(EMOTE_ONESHOT_TALK);
}

bool NewRpgGoCityAction::Execute(Event /*event*/)
{
    if (SearchQuestGiverAndAcceptOrReward())
        return true;

    NewRpgInfo& info = botAI->rpgInfo;
    auto* data = std::get_if<NewRpgInfo::GoCity>(&info.data);
    if (!data)
        return false;

    if (data->stops.empty())
    {
        info.ChangeToIdle();
        return true;
    }

    WorldPosition const stop = data->stops.back().pos;
    WorldPosition const place = data->stops.back().place;
    if (!data->lastReach)
    {
        bool const isThere = bot->GetMapId() == stop.GetMapId() && bot->GetExactDist2d(stop) <= CITY_STOP_RANGE &&
                             std::fabs(bot->GetPositionZ() - stop.GetPositionZ()) <= CITY_STOP_HEIGHT_RANGE;
        if (!isThere)
        {
            if (MoveFarTo(stop))
                return true;

            // Some auctioneers and trainers stand on a floor without a link to the rest of the navmesh.
            if (info.moveFarRetry < CITY_STOP_MOVE_FAILS || data->stops.size() == 1)
                return MoveRandomNear(10.0f);

            NewRpgHelpers::CountPlaceNotReached(bot, place);
            data->stops.pop_back();
            info.moveFarRetry = 0;
            return true;
        }

        NewRpgHelpers::CountPlaceReached(bot, place);
        data->lastReach = getMSTime();
        data->stay = urand(CITY_STOP_TIME_MIN, CITY_STOP_TIME_MAX);
        // The time on the way does not count for the visit.
        info.startT += info.EndTravel();
        if (bot->isMoving())
            bot->StopMoving();

        bot->SetFacingTo(stop.GetOrientation());
        // From cmangos RpgGetMailAction.
        if (bot->GetMailSize() && botAI->DoSpecificAction("mail", Event("rpg action", "take"), true))
            botAI->DoSpecificAction("equip upgrades packet action", Event(), true);

        return true;
    }

    uint32 const timeAtStop = GetMSTimeDiffToNow(data->lastReach);
    if (timeAtStop < data->stay)
    {
        if (timeAtStop >= data->nextEmote)
        {
            PlayEmoteAtStop();
            data->nextEmote = timeAtStop + urand(CITY_EMOTE_TIME_MIN, CITY_EMOTE_TIME_MAX);
        }

        return false;
    }

    data->stops.pop_back();
    data->lastReach = 0;
    data->nextEmote = 0;
    return true;
}
