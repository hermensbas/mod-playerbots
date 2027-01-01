/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgInfo.h"
#include "GuildOrderMgr.h"
#include "Timer.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <unordered_map>
#include <type_traits>

void NewRpgInfo::ChangeToGoGrind(WorldPosition pos)
{
    startT = getMSTime();
    ClearTravel();
    data = GoGrind{pos};
}

void NewRpgInfo::ChangeToGoInnOrVillage(WorldPosition pos, bool toQuestGiver, bool toVendor)
{
    startT = getMSTime();
    ClearTravel();
    data = GoInnOrVillage{pos, toQuestGiver, toVendor};
}

void NewRpgInfo::ChangeToDoWanderNpc(bool afterTrip, WorldPosition giverPos, WorldPosition vendorPos)
{
    startT = getMSTime();
    ClearTravel();
    DoWanderNpc wander;
    wander.afterTrip = afterTrip;
    wander.giverPos = giverPos;
    wander.vendorPos = vendorPos;
    wander.hasErrand = vendorPos != WorldPosition();
    data = wander;
}

void NewRpgInfo::ChangeToOneVisit(ObjectGuid guid)
{
    ChangeToDoWanderNpc(/*afterTrip*/ true);
    auto& wander = std::get<DoWanderNpc>(data);
    wander.npcOrGo = guid;
    wander.isOneVisit = true;
}

void NewRpgInfo::ChangeToDoGrindNear(WorldPosition pos)
{
    startT = getMSTime();
    ClearTravel();
    data = DoGrindNear{pos};
}

bool NewRpgInfo::HasNothingToDo()
{
    if (auto const* doWanderNpc = std::get_if<DoWanderNpc>(&data))
    {
        return !doWanderNpc->afterTrip;
    }

    // A grind target does not count in cmangos either. With GO_GRIND the bot went to a good place, and stays there.
    return std::holds_alternative<Idle>(data) || std::holds_alternative<DoRest>(data) ||
           (std::holds_alternative<DoGrindNear>(data) && activity != RPG_GO_GRIND);
}

bool NewRpgInfo::IsAtPlace() const
{
    if (IsTraveling())
    {
        return false;
    }

    auto const isThere = [](auto const& state)
    {
        using State = std::decay_t<decltype(state)>;
        if constexpr (std::is_same_v<State, DoWanderNpc> || std::is_same_v<State, GoCity> ||
                      std::is_same_v<State, GoFish> || std::is_same_v<State, DoGuildOrder>)
        {
            return state.lastReach != 0;
        }
        else
        {
            return std::is_same_v<State, GuildMeeting> || std::is_same_v<State, DoRest>;
        }
    };
    return std::visit(isThere, data);
}

float NewRpgInfo::GetTravelLeft(WorldPosition from)
{
    if (routeTown == WorldPosition())
    {
        return from.distance(moveFarPos);
    }

    return from.distance(routeTown) + routeTown.distance(moveFarPos);
}

void NewRpgInfo::ChangeToDoQuest(uint32 questId)
{
    startT = getMSTime();
    ClearTravel();
    DoQuest do_quest;
    do_quest.questId = questId;
    data = do_quest;
}

void NewRpgInfo::ChangeToGoTravelFlight(uint32 flightMasterEntry, WorldPosition flightMasterPos,
                                        std::vector<uint32> path)
{
    startT = getMSTime();
    ClearTravel();
    GoTravelFlight flight;
    flight.flightMasterEntry = flightMasterEntry;
    flight.flightMasterPos = flightMasterPos;
    flight.path = std::move(path);
    flight.inFlight = false;
    data = flight;
}

void NewRpgInfo::ChangeToGoOutdoorPvp(ObjectGuid::LowType capturePointSpawnId)
{
    startT = getMSTime();
    ClearTravel();
    GoOutdoorPvp pvp;
    pvp.capturePointSpawnId = capturePointSpawnId;
    data = pvp;
}

void NewRpgInfo::ChangeToDoGather(std::unordered_set<uint32> entries)
{
    startT = getMSTime();
    ClearTravel();
    DoGather gather;
    gather.isForGuild = !entries.empty();
    gather.entries = std::move(entries);
    data = std::move(gather);
}

void NewRpgInfo::ChangeToGatherTrip(DoGather trip)
{
    startT = getMSTime();
    ClearTravel();
    data = std::move(trip);
}

void NewRpgInfo::ChangeToGoExplore(GoExplore trip)
{
    startT = getMSTime();
    ClearTravel();
    data = trip;
}

void NewRpgInfo::ChangeToGuildMeeting(WorldPosition pos)
{
    startT = getMSTime();
    ClearTravel();
    data = GuildMeeting{pos};
    lastMeetingTrip = startT;
}

void NewRpgInfo::ChangeToGuildOrder(DoGuildOrder order)
{
    startT = getMSTime();
    ClearTravel();
    data = std::move(order);
}

void NewRpgInfo::ChangeToGoCity(std::vector<CityStop> stops, bool isErrand)
{
    startT = getMSTime();
    ClearTravel();
    GoCity city;
    city.stops = std::move(stops);
    city.isErrand = isErrand;
    data = std::move(city);
}

void NewRpgInfo::ChangeToGoFish(WorldPosition pos)
{
    startT = getMSTime();
    ClearTravel();
    data = GoFish{pos};
}

void NewRpgInfo::ChangeToDoRest()
{
    startT = getMSTime();
    ClearTravel();
    data = DoRest{};
}

void NewRpgInfo::ChangeToIdle()
{
    Reset();
}

void NewRpgInfo::Reset()
{
    data = Idle{};
    startT = getMSTime();
    isOrder = false;
    worksForGuild = false;
    staysNearPlayer = false;
    questToFetch = 0;
    ClearTravel();
}

NewRpgStatus NewRpgInfo::StatusFromString(std::string const& text)
{
    static std::unordered_map<std::string, NewRpgStatus> const names = {{"idle", RPG_IDLE},
                                                                        {"dorest", RPG_DO_REST},
                                                                        {"dogrindnear", RPG_DO_GRIND_NEAR},
                                                                        {"dowandernpc", RPG_DO_WANDER_NPC},
                                                                        {"gogrind", RPG_GO_GRIND},
                                                                        {"goinnorvillage", RPG_GO_INN_OR_VILLAGE},
                                                                        {"doquest", RPG_DO_QUEST},
                                                                        {"gotravelflight", RPG_GO_TRAVEL_FLIGHT},
                                                                        {"gooutdoorpvp", RPG_GO_OUTDOOR_PVP},
                                                                        {"dogather", RPG_DO_GATHER},
                                                                        {"gocity", RPG_GO_CITY},
                                                                        {"gofish", RPG_GO_FISH},
                                                                        {"goexplore", RPG_GO_EXPLORE}};

    // "do quest", and as in the settings "DoQuest".
    std::string name;
    for (char const letter : text)
    {
        if (letter != ' ')
        {
            name += char(std::tolower(static_cast<unsigned char>(letter)));
        }
    }

    auto const itr = names.find(name);
    return itr != names.end() ? itr->second : RPG_STATUS_END;
}

void NewRpgInfo::AddPause(uint32 time)
{
    auto const add = [time](uint32& start)
    {
        // A time in the pause itself, for example after a random teleport, would end up in the future.
        if (start)
        {
            start += std::min(time, GetMSTimeDiffToNow(start));
        }
    };

    for (uint32* start : {&travelStart, &questGiverSince, &questLootSince})
    {
        add(*start);
    }

    // A visit to a city goes on: at 10% active bots, its 15 minutes would be two hours, and the cities fill up.
    if (auto const* city = std::get_if<GoCity>(&data); city && city->minStay)
    {
        return;
    }

    add(startT);
    add(activityStart);
    std::visit(
        [&add](auto& status)
        {
            if constexpr (requires { status.lastReach; })
            {
                add(status.lastReach);
            }

            if constexpr (requires { status.lastReachPOI; })
            {
                add(status.lastReachPOI);
            }
        },
        data);
}

NewRpgStatus NewRpgInfo::GetStatus()
{
    return std::visit(
        [](auto&& arg) -> NewRpgStatus
        {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, Idle>)
            {
                return RPG_IDLE;
            }
            if constexpr (std::is_same_v<T, GoGrind>)
            {
                return RPG_GO_GRIND;
            }
            if constexpr (std::is_same_v<T, GoInnOrVillage>)
            {
                return RPG_GO_INN_OR_VILLAGE;
            }
            if constexpr (std::is_same_v<T, DoWanderNpc>)
            {
                return RPG_DO_WANDER_NPC;
            }
            if constexpr (std::is_same_v<T, DoGrindNear>)
            {
                return RPG_DO_GRIND_NEAR;
            }
            if constexpr (std::is_same_v<T, DoRest>)
            {
                return RPG_DO_REST;
            }
            if constexpr (std::is_same_v<T, DoQuest>)
            {
                return RPG_DO_QUEST;
            }
            if constexpr (std::is_same_v<T, GoTravelFlight>)
            {
                return RPG_GO_TRAVEL_FLIGHT;
            }
            if constexpr (std::is_same_v<T, GoOutdoorPvp>)
            {
                return RPG_GO_OUTDOOR_PVP;
            }
            if constexpr (std::is_same_v<T, DoGather>)
            {
                return RPG_DO_GATHER;
            }
            if constexpr (std::is_same_v<T, GoCity>)
            {
                return RPG_GO_CITY;
            }
            if constexpr (std::is_same_v<T, GoFish>)
            {
                return RPG_GO_FISH;
            }
            if constexpr (std::is_same_v<T, GuildMeeting>)
            {
                return RPG_GUILD_MEETING;
            }
            if constexpr (std::is_same_v<T, DoGuildOrder>)
            {
                return RPG_GUILD_ORDER;
            }
            if constexpr (std::is_same_v<T, GoExplore>)
            {
                return RPG_GO_EXPLORE;
            }
            return RPG_IDLE;
        },
        data);
}

bool NewRpgInfo::HasTime()
{
    auto const* city = std::get_if<GoCity>(&data);
    auto const* wander = std::get_if<DoWanderNpc>(&data);
    return (wander && !wander->hasErrand) || GetStatus() == RPG_DO_REST || (city && city->lastReach);
}

bool NewRpgInfo::IsOnErrand() const
{
    auto const* camp = std::get_if<GoInnOrVillage>(&data);
    auto const* city = std::get_if<GoCity>(&data);
    return (camp && camp->toVendor) || (city && city->isErrand);
}

NewRpgInfo::StopKind NewRpgInfo::GetStopKind()
{
    if (auto const* wander = std::get_if<DoWanderNpc>(&data))
    {
        return wander->kind;
    }

    auto const* city = std::get_if<GoCity>(&data);
    return city && city->lastReach && !city->stops.empty() ? city->stops.back().kind : StopKind::Visit;
}

bool NewRpgInfo::IsTimeToCraft()
{
    // In a city and at an inn the lottery decides (RpgStatusProbWeight.GoCity.Craft and .GoInnOrVillage.Craft).
    bool const hasLottery = GetStatus() == RPG_GO_CITY || activity == RPG_GO_INN_OR_VILLAGE;
    return HasTime() && (!hasLottery || GetStopKind() == StopKind::Craft);
}

bool NewRpgInfo::IsHangingAround()
{
    return GetStatus() == RPG_DO_REST || GetStopKind() == StopKind::Idle;
}

bool NewRpgInfo::IsStayingInCity()
{
    auto const* city = std::get_if<GoCity>(&data);
    return city && city->lastReach && GetMSTimeDiffToNow(city->lastReach) < city->stay;
}

std::string NewRpgInfo::ToString()
{
    std::stringstream out;
    out << "Status: ";
    std::visit(
        [&out, this](auto&& arg)
        {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, GoGrind>)
            {
                out << "GO_GRIND";
                out << "\nGrindPos: " << arg.pos.GetMapId() << " " << arg.pos.GetPositionX() << " "
                    << arg.pos.GetPositionY() << " " << arg.pos.GetPositionZ();
                out << "\nlastGoGrind: " << startT;
            }
            else if constexpr (std::is_same_v<T, GoInnOrVillage>)
            {
                out << "GO_INN_OR_VILLAGE";
                out << "\nCampPos: " << arg.pos.GetMapId() << " " << arg.pos.GetPositionX() << " "
                    << arg.pos.GetPositionY() << " " << arg.pos.GetPositionZ();
                out << "\nlastGoInnOrVillage: " << startT;
            }
            else if constexpr (std::is_same_v<T, DoWanderNpc>)
            {
                out << "DO_WANDER_NPC";
                out << "\nnpcOrGo: entry " << arg.npcOrGo.GetEntry() << " (guid " << arg.npcOrGo.GetCounter() << ")";
                out << "\nlastDoWanderNpc: " << startT;
                out << "\nlastReachNpcOrGo: " << arg.lastReach;
            }
            else if constexpr (std::is_same_v<T, DoGrindNear>)
            {
                out << "DO_GRIND_NEAR";
                out << "\nlastDoGrindNear: " << startT;
            }
            else if constexpr (std::is_same_v<T, Idle>)
            {
                out << "IDLE";
            }
            else if constexpr (std::is_same_v<T, DoRest>)
            {
                out << "DO_REST";
                out << "\nlastDoRest: " << startT;
            }
            else if constexpr (std::is_same_v<T, DoQuest>)
            {
                out << "DO_QUEST";
                out << "\nquestId: " << arg.questId;
                out << "\nobjectiveIdx: " << arg.objectiveIdx;
                out << "\npoiPos: " << arg.pos.GetMapId() << " " << arg.pos.GetPositionX() << " "
                    << arg.pos.GetPositionY() << " " << arg.pos.GetPositionZ();
                out << "\nlastReachPOI: " << (arg.lastReachPOI ? GetMSTimeDiffToNow(arg.lastReachPOI) : 0);
            }
            else if constexpr (std::is_same_v<T, GoTravelFlight>)
            {
                out << "GO_TRAVEL_FLIGHT";
                out << "\nflightMasterEntry: " << arg.flightMasterEntry;
                out << "\nfromNode: " << arg.path[0];
                out << "\ntoNode: " << arg.path[arg.path.size() - 1];
                out << "\ninFlight: " << arg.inFlight;
            }
            else if constexpr (std::is_same_v<T, GoOutdoorPvp>)
            {
                out << "GO_OUTDOOR_PVP";
                if (!arg.capturePointSpawnId)
                {
                    out << "\nNo capture point assigned.";
                }
                else
                {
                    out << "\ncapturePointSpawnId: " << arg.capturePointSpawnId;
                }
            }
            else if constexpr (std::is_same_v<T, DoGather>)
            {
                out << "DO_GATHER";
                out << "\nnodeSpawnId: " << arg.nodeSpawnId;
                out << "\nnodePos: " << arg.nodePos.GetMapId() << " " << arg.nodePos.GetPositionX() << " "
                    << arg.nodePos.GetPositionY() << " " << arg.nodePos.GetPositionZ();
                out << "\nvisited: " << arg.visited.size();
                out << "\nkinds of herbs and veins: " << arg.entries.size() << ", of creatures: " << arg.prey.size();
                out << "\nlastReach: " << (arg.lastReach ? GetMSTimeDiffToNow(arg.lastReach) : 0);
            }
            else if constexpr (std::is_same_v<T, GoCity>)
            {
                out << "GO_CITY";
                out << "\nstops left: " << arg.stops.size();
                if (!arg.stops.empty())
                {
                    WorldPosition const& next = arg.stops.back().pos;
                    out << "\nnext: " << next.GetMapId() << " " << next.GetPositionX() << " " << next.GetPositionY()
                        << " " << next.GetPositionZ();
                }
            }
            else if constexpr (std::is_same_v<T, GoFish>)
            {
                out << "GO_FISH";
                out << "\nFishPos: " << arg.pos.GetMapId() << " " << arg.pos.GetPositionX() << " "
                    << arg.pos.GetPositionY() << " " << arg.pos.GetPositionZ();
                out << "\nlastReach: " << (arg.lastReach ? GetMSTimeDiffToNow(arg.lastReach) : 0);
            }
            else if constexpr (std::is_same_v<T, GoExplore>)
            {
                out << "GO_EXPLORE";
                out << "\narea: " << arg.areaId << ", found on this trip: " << arg.found;
                out << "\nplace: " << arg.pos.GetMapId() << " " << arg.pos.GetPositionX() << " "
                    << arg.pos.GetPositionY() << " " << arg.pos.GetPositionZ();
            }
            else if constexpr (std::is_same_v<T, GuildMeeting>)
            {
                out << "GUILD_MEETING";
                out << "\nplace: " << arg.pos.GetMapId() << " " << arg.pos.GetPositionX() << " "
                    << arg.pos.GetPositionY() << " " << arg.pos.GetPositionZ();
            }
            else if constexpr (std::is_same_v<T, DoGuildOrder>)
            {
                out << "GUILD_ORDER";
                out << "\nitem: " << arg.order->itemId << ", amount: " << arg.order->amount
                    << ", quest: " << arg.order->questId;
                out << "\nplace: " << arg.pos.GetMapId() << " " << arg.pos.GetPositionX() << " "
                    << arg.pos.GetPositionY() << " " << arg.pos.GetPositionZ();
                out << "\nlastReach: " << (arg.lastReach ? GetMSTimeDiffToNow(arg.lastReach) : 0);
            }
            else
            {
                out << "UNKNOWN";
            }
        },
        data);
    return out.str();
}
