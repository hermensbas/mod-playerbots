/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgAction.h"
#include "ChatHelper.h"
#include "NewRpgHelpers.h"
#include "NewRpgInfo.h"
#include "NewRpgStrategy.h"
#include "Object.h"
#include "ObjectDefines.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "QuestDef.h"
#include "SharedDefines.h"
#include "Timer.h"
#include "TravelMgr.h"

namespace
{
// A trip that ran out of time brought the bot nearer when this part of the distance is left, or less.
constexpr float TRAVEL_NEARER_RATIO = 0.9f;
// The chance in percent that such a bot goes on to the same destination (cmangos RefreshTravelTargetAction).
constexpr int32 TRAVEL_EXTENSION_CHANCE = 90;
}  // namespace

void TellRpgStatusAction::WhisperStatusChange(Player* owner, std::string const& statusName)
{
    std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault(
        RPG_STATUS_CHANGED_KEY, RPG_STATUS_CHANGED_DEFAULT,
        {{"%status", statusName}});
    bot->Whisper(msg, LANG_UNIVERSAL, owner);
}

bool TellRpgStatusAction::Execute(Event event)
{
    Player* owner = event.getOwner();
    if (!owner)
        return false;

    std::string const text = event.getParam();
    if (text.empty())
    {
        std::string out = botAI->rpgInfo.ToString();
        bot->Whisper(out.c_str(), LANG_UNIVERSAL, owner);
        return true;
    }

    Player* master = botAI->GetMaster();
    bool isMaster = master && master->GetGUID() == owner->GetGUID();
    bool isGM = owner->GetSession() && owner->GetSession()->GetSecurity() >= SEC_GAMEMASTER;
    if (!isMaster && !isGM)
    {
        std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault(
            "rpg_debug_permission_error",
            "Only your master or a GM can change my rpg status.", {});
        bot->Whisper(msg, LANG_UNIVERSAL, owner);
        return false;
    }

    std::string name = text;
    uint32 questId = 0;
    static std::string const doQuestPrefix = "do quest ";
    size_t doQuestPos = text.find(doQuestPrefix);
    if (doQuestPos != std::string::npos)
    {
        name = "do quest";
        std::string idStr = text.substr(doQuestPos + doQuestPrefix.length());
        try
        {
            questId = static_cast<uint32>(std::stoul(idStr));
        }
        catch (std::exception const&)
        {
            questId = 0;
        }
    }

    NewRpgStatus status = NewRpgInfo::StatusFromString(name);
    NewRpgInfo& info = botAI->rpgInfo;

    if (status == RPG_IDLE)
    {
        info.ChangeToIdle();
        WhisperStatusChange(owner, "IDLE");
        return true;
    }
    else if (status == RPG_REST)
    {
        info.ChangeToRest();
        bot->SetStandState(UNIT_STAND_STATE_SIT);
        WhisperStatusChange(owner, "REST");
        return true;
    }
    else if (status == RPG_WANDER_RANDOM)
    {
        info.ChangeToWanderRandom();
        WhisperStatusChange(owner, "WANDER_RANDOM");
        return true;
    }
    else if (status == RPG_WANDER_NPC)
    {
        info.ChangeToWanderNpc();
        WhisperStatusChange(owner, "WANDER_NPC");
        return true;
    }
    else if (status == RPG_GO_GRIND)
    {
        WorldPosition pos = SelectRandomGrindPos(bot);
        if (pos == WorldPosition())
        {
            std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "rpg_no_grind_pos_error", "No grind position available.", {});
            bot->Whisper(msg, LANG_UNIVERSAL, owner);
            return false;
        }
        info.ChangeToGoGrind(pos);
        WhisperStatusChange(owner, "GO_GRIND");
        return true;
    }
    else if (status == RPG_GO_CAMP)
    {
        WorldPosition pos = SelectRandomCampPos(bot);
        if (pos == WorldPosition())
        {
            std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "rpg_no_camp_pos_error", "No camp position available.", {});
            bot->Whisper(msg, LANG_UNIVERSAL, owner);
            return false;
        }
        info.ChangeToGoCamp(pos);
        WhisperStatusChange(owner, "GO_CAMP");
        return true;
    }
    else if (status == RPG_TRAVEL_FLIGHT)
    {
        uint32 flightMasterEntry = 0;
        WorldPosition flightMasterPos;
        std::vector<uint32> path;
        if (!SelectRandomFlightTaxiNode(flightMasterEntry, flightMasterPos, path))
        {
            std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "rpg_no_flight_path_error", "No flight path available.", {});
            bot->Whisper(msg, LANG_UNIVERSAL, owner);
            return false;
        }
        info.ChangeToTravelFlight(flightMasterEntry, flightMasterPos, std::move(path));
        WhisperStatusChange(owner, "TRAVEL_FLIGHT");
        return true;
    }
    else if (status == RPG_OUTDOOR_PVP)
    {
        info.ChangeToOutdoorPvp();
        WhisperStatusChange(owner, "OUTDOOR_PVP");
        return true;
    }
    else if (status == RPG_DO_GATHER)
    {
        if (!botAI->HasSkill(SKILL_HERBALISM) && !botAI->HasSkill(SKILL_MINING))
        {
            std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "rpg_gather_no_profession_error", "I have neither Herbalism nor Mining, so I can't gather.", {});
            bot->Whisper(msg, LANG_UNIVERSAL, owner);
            return false;
        }
        info.ChangeToDoGather();
        WhisperStatusChange(owner, "DO_GATHER");
        return true;
    }
    else if (status == RPG_GO_CITY)
    {
        std::vector<NewRpgInfo::CityStop> stops = SelectCityStops();
        if (stops.empty())
        {
            std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "rpg_no_city_error", "No city available.", {});
            bot->Whisper(msg, LANG_UNIVERSAL, owner);
            return false;
        }
        info.ChangeToGoCity(std::move(stops));
        WhisperStatusChange(owner, "GO_CITY");
        return true;
    }
    else if (status == RPG_DO_QUEST)
    {
        if (!questId)
        {
            for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
            {
                uint32 qid = bot->GetQuestSlotQuestId(slot);
                if (!qid)
                    continue;
                std::vector<POIInfo> poi;
                if (GetQuestPOIPosAndObjectiveIdx(qid, poi, true))
                {
                    questId = qid;
                    break;
                }
            }
        }
        if (!questId)
        {
            std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "rpg_no_quest_error", "No quest available; use 'do quest <id>'.", {});
            bot->Whisper(msg, LANG_UNIVERSAL, owner);
            return false;
        }
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        QuestStatus questStatus = bot->GetQuestStatus(questId);
        if (!quest || (questStatus != QUEST_STATUS_INCOMPLETE && questStatus != QUEST_STATUS_COMPLETE))
        {
            std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "rpg_invalid_quest_error", "Invalid quest %quest_id",
                {{"%quest_id", std::to_string(questId)}});
            bot->Whisper(msg, LANG_UNIVERSAL, owner);
            return false;
        }
        info.ChangeToDoQuest(questId, quest);
        WhisperStatusChange(owner, "DO_QUEST " + std::to_string(questId));
        return true;
    }

    std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault(
        "rpg_unknown_status_error",
        "Unknown rpg status. Options: idle, rest, wander random, wander npc, "
        "go grind, go camp, do quest [<id>], travel flight, outdoor pvp, do gather, go city.", {});
    bot->Whisper(msg, LANG_UNIVERSAL, owner);
    return false;
}

bool StartRpgDoQuestAction::Execute(Event event)
{
    Player* owner = event.getOwner();
    if (!owner)
        return false;

    std::string const text = event.getParam();
    PlayerbotChatHandler ch(owner);
    uint32 questId = ch.extractQuestId(text);
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (quest)
    {
        botAI->rpgInfo.ChangeToDoQuest(questId, quest);
        bot->Whisper("Start to do quest " + std::to_string(questId), LANG_UNIVERSAL, owner);
        return true;
    }
    bot->Whisper("Invalid quest " + text, LANG_UNIVERSAL, owner);
    return false;
}

bool NewRpgStatusUpdateAction::HasNoWayOut()
{
    constexpr float PLACE_RADIUS = 50.0f;
    constexpr uint32 PLACE_TIME = 5 * MINUTE * IN_MILLISECONDS;
    constexpr uint32 TRIPS = 4;

    NewRpgInfo& info = botAI->rpgInfo;
    if (info.noPathFrom.GetMapId() != bot->GetMapId() || bot->GetExactDist(&info.noPathFrom) > PLACE_RADIUS ||
        GetMSTimeDiffToNow(info.noPathSince) > PLACE_TIME)
    {
        info.noPathTrips = 0;
        info.noPathFrom = WorldPosition(bot);
        info.noPathSince = getMSTime();
    }

    if (++info.noPathTrips < TRIPS)
        return false;

    info.noPathTrips = 0;
    return true;
}

void NewRpgStatusUpdateAction::BlockDestination(WorldPosition const& destination)
{
    NewRpgHelpers::CountPlaceNotReached(bot, destination);

    NewRpgInfo& info = botAI->rpgInfo;
    if (auto const* doQuest = std::get_if<NewRpgInfo::DoQuest>(&info.data); doQuest && doQuest->questId)
        botAI->BlockQuest(doQuest->questId, QUEST_BLOCK_NO_PATH);
    else if (auto const* goCamp = std::get_if<NewRpgInfo::GoCamp>(&info.data); goCamp && goCamp->toQuestGiver)
        botAI->BlockQuestGiver(goCamp->pos, QUEST_GIVER_BLOCK_NO_PATH);
}

bool NewRpgStatusUpdateAction::IsDoneAtQuestGiver()
{
    NewRpgInfo& info = botAI->rpgInfo;
    auto const* wander = std::get_if<NewRpgInfo::WanderNpc>(&info.data);
    return wander && wander->giverPos != WorldPosition() && info.HasStatusPersisted(questGiverVisitTime) &&
           !info.questGiver && NewRpgHelpers::FindQuestGiver(botAI).IsEmpty();
}

// cmangos drops the travel target when an NPC in sight takes a finished quest. The search for quest givers
// does that already for the NPCs near the bot; this is for a quest taker elsewhere on the map.
bool NewRpgStatusUpdateAction::CanHandInQuest()
{
    if (!sPlayerbotAIConfig.RpgStatusProbWeight[RPG_DO_QUEST])
        return false;

    // Not at the start of the status: the lottery has just chosen it.
    if (!botAI->rpgInfo.HasStatusPersisted(handInCheckInterval) ||
        GetMSTimeDiffToNow(_lastHandInCheck) < handInCheckInterval)
        return false;

    _lastHandInCheck = getMSTime();

    for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 const questId = bot->GetQuestSlotQuestId(slot);
        if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_COMPLETE || botAI->IsQuestBlocked(questId))
            continue;

        std::vector<POIInfo> poiInfo;
        if (GetQuestPOIPosAndObjectiveIdx(questId, poiInfo, true))
            return true;
    }

    return false;
}

bool NewRpgStatusUpdateAction::Execute(Event /*event*/)
{
    NewRpgInfo& info = botAI->rpgInfo;
    NewRpgStatus status = info.GetStatus();

    // During a flight the status does not time out and the lottery does not run: a new status would
    // choose its destination around a position in the air. A bot that logs in during a flight has no status that
    // looks after the flight.
    if (bot->IsInFlight())
    {
        ContinueTaxi();
        return false;
    }

    if (info.IsTravelExpired())
    {
        bool const nearer =
            WorldPosition(bot).distance(info.moveFarPos) < info.travelDistance * TRAVEL_NEARER_RATIO;

        // Fights, rests and deaths on the way take time too, and a route can first lead away from the destination. As in
        // cmangos, the bot goes on to the same destination with a new time limit. cmangos also does that for a bot that
        // stands still and did not come nearer. Here that ends the trip: the bot does not get there.
        bool const hadFight = info.travelFights > 0;
        bool const isOnTheWay = nearer || hadFight || bot->isMoving();
        char const* const doing = bot->IsInCombat()   ? "in combat"
                                  : bot->isMoving()   ? "moving"
                                  : bot->IsRooted()   ? "rooted"
                                  : bot->IsSitState() ? "sitting"
                                                      : "standing";
        if (isOnTheWay && info.travelExtensions < NewRpgInfo::MAX_TRAVEL_EXTENSIONS &&
            roll_chance_i(TRAVEL_EXTENSION_CHANCE))
        {
            uint32 const fights = info.travelFights;
            float const lastDistance = info.travelDistance;
            // The time of a trip does not count for the quest (NewRpgDoQuestAction).
            uint32 const travelTime = info.EndTravel();
            if (status == RPG_DO_QUEST)
                info.startT += travelTime;

            ++info.travelExtensions;
            StartTripTimer(info.moveFarPos);
            LOG_DEBUG("playerbots", "[New RPG] {} goes on with its trip in status {}: {:.0f} yards left, extension {}, "
                      "{:.0f} yards left {} seconds ago, {} fights, {}, last step {} {} {} seconds ago", bot->GetName(),
                      uint32(status), info.travelDistance, info.travelExtensions, lastDistance,
                      travelTime / IN_MILLISECONDS, fights, doing, info.lastMoveStep, info.lastMoveResult,
                      GetMSTimeDiffToNow(info.lastMoveTime) / IN_MILLISECONDS);
            return true;
        }

        // This bot does not get there, for example under a tower: leave that destination alone for some time.
        if (!nearer && (!isOnTheWay || info.travelExtensions >= NewRpgInfo::MAX_TRAVEL_EXTENSIONS))
            BlockDestination(info.moveFarPos);

        LOG_DEBUG("playerbots", "[New RPG] {} ends status {}: the trip takes too long ({}{}), {:.0f} of {:.0f} yards "
                  "left, last step {} {} {} seconds ago, {} at ({:.0f},{:.0f},{:.0f}) map {}, to "
                  "({:.0f},{:.0f},{:.0f}) map {}", bot->GetName(), uint32(status),
                  nearer ? "came nearer" : "not nearer", hadFight ? ", had a fight" : "",
                  WorldPosition(bot).distance(info.moveFarPos),
                  info.travelDistance, info.lastMoveStep, info.lastMoveResult,
                  GetMSTimeDiffToNow(info.lastMoveTime) / IN_MILLISECONDS, doing, bot->GetPositionX(),
                  bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId(), info.moveFarPos.GetPositionX(),
                  info.moveFarPos.GetPositionY(), info.moveFarPos.GetPositionZ(), info.moveFarPos.GetMapId());
        info.ChangeToIdle();
        return true;
    }

    // The retry limit of the cmangos travel target: the navmesh has no path to the destination of
    // this status. End the status so the bot chooses again.
    if (info.moveFarRetry > NewRpgInfo::MOVE_FAR_MAX_RETRY)
    {
        WorldPosition const destination = info.moveFarPos;
        info.moveFarRetry = 0;
        info.moveFarPos = WorldPosition();
        if (status != RPG_IDLE)
        {
            BlockDestination(destination);
            LOG_DEBUG("playerbots", "[New RPG] {} ends status {}: no path to its destination, ({:.0f},{:.0f},{:.0f}) "
                      "map {} to ({:.0f},{:.0f},{:.0f}) map {}, failed at {} {}, {}, flight: {}", bot->GetName(),
                      uint32(status),
                      bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId(),
                      destination.GetPositionX(), destination.GetPositionY(), destination.GetPositionZ(),
                      destination.GetMapId(), info.lastFailedStep, info.lastFailedResult,
                      bot->IsMounted() ? "mounted" : "not mounted", info.lastFailedFlight);
            info.ChangeToIdle();
            // The bot stands on a piece of the navmesh without a link, for example in a tower or on a ledge.
            if (HasNoWayOut())
                botAI->DoSpecificAction("unstuck", Event("move long stuck"), true);

            return true;
        }
    }

    switch (status)
    {
        case RPG_IDLE:
            return RandomChangeStatus({RPG_GO_CAMP, RPG_GO_GRIND, RPG_WANDER_RANDOM, RPG_WANDER_NPC, RPG_DO_QUEST,
                                       RPG_TRAVEL_FLIGHT, RPG_REST, RPG_OUTDOOR_PVP, RPG_DO_GATHER, RPG_GO_CITY});

        case RPG_GO_GRIND:
        {
            auto& data = std::get<NewRpgInfo::GoGrind>(info.data);
            WorldPosition& originalPos = data.pos;
            assert(data.pos != WorldPosition());
            // GO_GRIND -> WANDER_RANDOM. In 2D: the grind spot is a creature spawn, which can be in the
            // air or under water.
            if (bot->GetExactDist2d(originalPos) < 10.0f)
            {
                NewRpgHelpers::CountPlaceReached(bot, originalPos);
                info.ChangeToWanderRandom();
                return true;
            }

            if (!info.IsTraveling() && info.HasStatusPersisted(statusGoTravelDuration))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_GO_CAMP:
        {
            auto& data = std::get<NewRpgInfo::GoCamp>(info.data);
            WorldPosition& originalPos = data.pos;
            assert(data.pos != WorldPosition());
            // GO_CAMP -> WANDER_NPC
            if (bot->GetExactDist(originalPos) < 10.0f)
            {
                info.ChangeToWanderNpc(/*afterTrip*/ true, data.toQuestGiver ? originalPos : WorldPosition());
                return true;
            }

            if (!info.IsTraveling() && info.HasStatusPersisted(statusGoTravelDuration))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_WANDER_RANDOM:
        {
            // WANDER_RANDOM -> IDLE
            if (info.HasStatusPersisted(statusWanderRandomDuration) || CanHandInQuest())
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_WANDER_NPC:
        {
            if (info.HasStatusPersisted(statusWanderNpcDuration) || CanHandInQuest() || IsDoneAtQuestGiver())
            {
                EndQuestGiverVisit();
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_DO_QUEST:
        {
            // DO_QUEST -> IDLE. A trip has its own limit, and its time does not count (NewRpgDoQuestAction).
            if (!info.IsTraveling() && info.HasStatusPersisted(statusDoQuestDuration))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_TRAVEL_FLIGHT:
        {
            // Arrival is handled inside NewRpgTravelFlightAction (it owns
            // take-off and landing); this timeout is the backstop so a
            // bot that never boards or never lands cleanly can't stay
            // wedged in this status. Never fires mid-flight.
            if (!bot->IsInFlight() && info.HasStatusPersisted(statusTravelFlightDuration))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_REST:
        {
            // REST -> IDLE
            if (info.HasStatusPersisted(statusRestDuration))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_OUTDOOR_PVP:
        {
            if (info.HasStatusPersisted(statusOutDoorPvPDuration))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_DO_GATHER:
        {
            // DO_GATHER -> IDLE
            if (info.HasStatusPersisted(statusDoGatherDuration))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_GO_CITY:
        {
            if (!info.IsTraveling() && info.HasStatusPersisted(statusGoCityDuration))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        default:
            break;
    }
    return false;
}
