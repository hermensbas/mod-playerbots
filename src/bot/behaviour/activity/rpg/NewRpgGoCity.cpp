/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgGoCity.h"
#include "AiChat.h"
#include "BankAction.h"
#include "GuildCreateActions.h"
#include "GuildOrderMgr.h"
#include "NewRpgHelpers.h"
#include "NewRpgInfo.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"
#include "Random.h"
#include "RandomPlayerbotMgr.h"
#include "Timer.h"

namespace
{
constexpr float CITY_STOP_RANGE = 3.0f;
constexpr float CITY_STOP_HEIGHT_RANGE = 5.0f;
// After this many moves without a way the bot goes to the next place.
constexpr uint32 CITY_STOP_MOVE_FAILS = 3;
// A fight or a teleport took the bot away from its place.
constexpr float CITY_STOP_LEFT_RANGE = 15.0f;
constexpr float CITY_NPC_RANGE = 6.0f;

/// So that not all bots do the same in a town: one walks around nearly all the time, others change their place often,
/// and a few stand at one for a long time. The bot takes one of these for the whole visit.
struct CityPace
{
    // In percent
    uint32 chance;
    // Seconds at each place
    uint32 minStay;
    uint32 maxStay;
};
constexpr CityPace CITY_PACES[] = {
    {10, 3, 15}, {30, 15, MINUTE}, {30, 15, 3 * MINUTE}, {20, 30, 8 * MINUTE}, {10, MINUTE, 20 * MINUTE}};

/// The sounds that the client plays for a player who does it (SoundEntries.dbc).
struct CityStopSounds
{
    uint32 open{0};
    uint32 use{0};
    uint32 close{0};
};

/// The sounds of a visit there: to open, during it, and to close.
CityStopSounds GetSounds(TravelMgr::CityPlaceType type)
{
    switch (type)
    {
        case TravelMgr::CityPlaceType::Auctioneer:
            return {5274, 120, 5275};  // The window, and coins
        case TravelMgr::CityPlaceType::Bank:
            return {862, 1200, 863};  // Bags
        case TravelMgr::CityPlaceType::GuildVault:
            return {12188, 12206, 12189};
        default:
            return {};
    }
}
}  // namespace

void NewRpgGoCityAction::StartStay(NewRpgInfo::GoCity& data)
{
    // Not all of them, or a full auction house rattles all the time.
    constexpr int32 SOUND_CHANCE = 50;
    if (!data.maxStay)
    {
        uint32 lot = urand(1, 100);
        CityPace const* pace = std::begin(CITY_PACES);
        for (; lot > pace->chance; ++pace)
        {
            lot -= pace->chance;
        }

        data.minStay = pace->minStay * IN_MILLISECONDS;
        data.maxStay = pace->maxStay * IN_MILLISECONDS;
        LOG_DEBUG("playerbots", "[New RPG] {} stays up to {} seconds at each place in the city", bot->GetName(),
                  pace->maxStay);
    }

    data.lastReach = getMSTime();
    data.stay = urand(data.minStay, data.maxStay);
    data.nextEmote = 0;
    data.hasSounds = data.stops.back().kind == NewRpgInfo::StopKind::Visit && roll_chance_i(SOUND_CHANCE) &&
                     GetSounds(data.stops.back().type).open;
    if (data.hasSounds)
    {
        bot->PlayDistanceSound(GetSounds(data.stops.back().type).open);
    }
}

void NewRpgGoCityAction::LookBusy(NewRpgInfo::GoCity& data, uint32 timeAtStop)
{
    constexpr int32 SOUND_CHANCE = 25;
    if (timeAtStop < data.nextEmote)
    {
        return;
    }

    // It stands here on purpose: that is not stuck.
    RESET_AI_VALUE(WorldPosition, "current position");
    RESET_AI_VALUE(uint32, "progress");

    switch (data.stops.back().kind)
    {
        case NewRpgInfo::StopKind::Idle:
            PlayEmoteWhileIdle();
            break;
        case NewRpgInfo::StopKind::Craft:
            // "can craft" does the rest, without its pause of ten minutes or more.
            botAI->rpgInfo.craftStart = 0;
            data.nextEmote = timeAtStop + NewRpgInfo::CRAFT_TIME + urand(1 * MINUTE, 3 * MINUTE) * IN_MILLISECONDS;
            return;
        default:
            PlayEmoteAt(FindNpcAtStop());
            if (data.hasSounds && timeAtStop && roll_chance_i(SOUND_CHANCE))
            {
                bot->PlayDistanceSound(GetSounds(data.stops.back().type).use);
            }
            break;
    }

    // Nobody talks to a banker for 20 minutes without a pause.
    bool const isLong = timeAtStop > MINUTE * IN_MILLISECONDS;
    data.nextEmote = timeAtStop + (isLong ? urand(20, 90) : urand(5, 15)) * IN_MILLISECONDS;
}

bool NewRpgGoCityAction::Execute(Event /*event*/)
{
    if (SearchQuestGiverAndAcceptOrReward())
    {
        return true;
    }

    NewRpgInfo& info = botAI->rpgInfo;
    auto* data = std::get_if<NewRpgInfo::GoCity>(&info.data);
    if (!data)
    {
        return false;
    }

    if (data->stops.empty())
    {
        info.ChangeToIdle();
        return true;
    }

    WorldPosition const stop = data->stops.back().pos;
    using Kind = NewRpgInfo::StopKind;
    Kind const kind = data->stops.back().kind;
    bool const isThere = bot->GetMapId() == stop.GetMapId() && bot->GetExactDist2d(stop) <= CITY_STOP_RANGE &&
                         std::fabs(bot->GetPositionZ() - stop.GetPositionZ()) <= CITY_STOP_HEIGHT_RANGE;
    // Nothing to make, or no profession: the next stop. Beside a forge the bot only knows it when it is there.
    bool const isWorkplace = data->stops.back().type == TravelMgr::CityPlaceType::Workplace;
    if (kind == Kind::Craft && !data->lastReach && (!isWorkplace || isThere) &&
        !NewRpgHelpers::HasSomethingToMake(botAI))
    {
        data->stops.pop_back();
        return true;
    }

    if (!data->lastReach)
    {
        if (!isThere)
        {
            if (MoveFarTo(stop))
            {
                return true;
            }

            // Some auctioneers and trainers stand on a floor without a link to the rest of the navmesh.
            if (info.moveFarRetry < CITY_STOP_MOVE_FAILS || data->stops.size() == 1)
            {
                return false;
            }

            data->stops.pop_back();
            info.moveFarRetry = 0;
            return true;
        }

        StartStay(*data);
        // Time enough to make something.
        if (kind == Kind::Craft)
        {
            data->stay = std::max(data->stay, NewRpgInfo::CRAFT_TIME + 15 * IN_MILLISECONDS);
        }

        // The time on the way does not count for the visit.
        info.startT += info.EndTravel();
        if (bot->isMoving())
        {
            bot->StopMoving();
        }

        bot->SetFacingTo(stop.GetOrientation());
        if (kind == Kind::Idle)
        {
            SitDownAtTimes();
        }

        if (kind != Kind::Visit)
        {
            return true;
        }

        TakeMail();
        // At a trainer it learns what it can pay (cmangos).
        Creature* npc = FindNpcAtStop();
        if (npc && data->stops.back().type == TravelMgr::CityPlaceType::Other)
        {
            DoBusinessWith(npc);
        }

        if (npc && AiChat::IsUsedBy(botAI))
        {
            botAI->GetAiChat().StartTalk(npc);
        }

        // "turn in petition" and "buy tabard" of the strategy do the rest.
        TravelMgr::CityPlaceType const type = data->stops.back().type;
        // The bank of a player's character is not for the bot, also when the player sends it to a city.
        bool const usesBank = sRandomPlayerbotMgr.IsRandomBot(bot) && !botAI->HasGameClientMaster();
        if (type == TravelMgr::CityPlaceType::GuildVault)
        {
            if (usesBank)
            {
                botAI->RunInWorldThread([](Player* bot) { sGuildOrderMgr.VisitBank(bot); });
            }
        }
        else if (type == TravelMgr::CityPlaceType::Bank)
        {
            if (usesBank)
            {
                BankAction(botAI).Visit();
            }
        }
        else if (type == TravelMgr::CityPlaceType::GuildMaster && BuyPetitionAction::canBuyPetition(bot))
        {
            botAI->DoSpecificAction("buy petition", Event(), true);
        }
        else if (type == TravelMgr::CityPlaceType::Auctioneer)
        {
            botAI->DoSpecificAction("auction sell", Event(), true);
            botAI->DoSpecificAction("auction buy", Event(), true);
        }

        return true;
    }

    uint32 const timeAtStop = GetMSTimeDiffToNow(data->lastReach);
    if (timeAtStop < data->stay)
    {
        if (bot->GetMapId() != stop.GetMapId() || bot->GetExactDist2d(stop) > CITY_STOP_LEFT_RANGE)
        {
            data->lastReach = 0;
            return true;
        }

        LookBusy(*data, timeAtStop);
        return false;
    }

    if (kind == Kind::Idle)
    {
        EndHangingAround();
    }

    if (data->hasSounds)
    {
        CityStopSounds const sounds = GetSounds(data->stops.back().type);
        bot->PlayDistanceSound(sounds.use);
        bot->PlayDistanceSound(sounds.close);
    }

    data->stops.pop_back();
    data->lastReach = 0;
    return true;
}

// The one that the bot came for: a banker, an auctioneer, a trainer and so on, or nullptr at a mailbox.
Creature* NewRpgGoCityAction::FindNpcAtStop()
{
    constexpr uint32 services = UNIT_NPC_FLAG_BANKER | UNIT_NPC_FLAG_AUCTIONEER | UNIT_NPC_FLAG_TRAINER |
                                UNIT_NPC_FLAG_INNKEEPER | UNIT_NPC_FLAG_BATTLEMASTER | UNIT_NPC_FLAG_STABLEMASTER;

    Creature* npc = nullptr;
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest npcs"))
    {
        Creature* creature = botAI->GetCreature(guid);
        if (creature && creature->HasNpcFlag(NPCFlags(services)) && bot->GetDistance(creature) < CITY_NPC_RANGE &&
            (!npc || bot->GetDistance(creature) < bot->GetDistance(npc)))
        {
            npc = creature;
        }
    }

    return npc;
}
