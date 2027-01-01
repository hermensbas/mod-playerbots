/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgGuild.h"

#include "GatherNodeMgr.h"
#include "GuildOrderMgr.h"
#include "GuildOrderValues.h"
#include "ItemSourceMgr.h"
#include "NewRpgAction.h"
#include "NewRpgHelpers.h"
#include "NewRpgInfo.h"
#include "ObjectAccessor.h"
#include "Playerbots.h"
#include "Timer.h"

namespace
{
/// Has the bot this profession, with at least this skill?
bool HasSkillFor(PlayerbotAI* botAI, uint32 skillId, uint32 value)
{
    return botAI->HasSkill(SkillType(skillId)) && botAI->GetBot()->GetSkillValue(skillId) >= value;
}
}  // namespace

// In cmangos a trip that began before goes on, and a bot can be late. Here the meeting comes first.
bool NewRpgStatusUpdateAction::GoToGuildMeeting()
{
    // The way there can fail.
    constexpr uint32 RETRY_TIME = 5 * MINUTE * IN_MILLISECONDS;
    NewRpgInfo& info = botAI->rpgInfo;
    GuildPlanPtr const plan = sGuildOrderMgr.GetPlan(bot->GetGuildId());
    if (!plan || !plan->isMeeting || NewRpgHelpers::HasOrder(botAI) || info.only != RPG_STATUS_END ||
        info.GetStatus() == RPG_GUILD_MEETING || !bot->IsAlive() || bot->IsInCombat() || bot->GetTransport() ||
        bot->GetMap()->Instanceable() ||
        (info.lastMeetingTrip && GetMSTimeDiffToNow(info.lastMeetingTrip) < RETRY_TIME))
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[Guild] {} goes to the meeting", bot->GetName());
    info.ChangeToGuildMeeting(plan->meetingPlace);
    return true;
}

bool NewRpgStatusUpdateAction::IsGuildMeetingOver()
{
    auto const* meeting = std::get_if<NewRpgInfo::GuildMeeting>(&botAI->rpgInfo.data);
    GuildPlanPtr const plan = sGuildOrderMgr.GetPlan(bot->GetGuildId());
    return !meeting || !plan || !plan->isMeeting || plan->meetingPlace != meeting->pos;
}

bool NewRpgStatusUpdateAction::PutGuildFirst()
{
    NewRpgInfo& info = botAI->rpgInfo;
    // Not in cmangos: with broken gear, or sick after a resurrection, it first looks after itself.
    if (info.worksForGuild || info.GetStatus() == RPG_GUILD_MEETING || NewRpgHelpers::HasOrder(botAI) ||
        info.only != RPG_STATUS_END || !bot->IsAlive() || bot->IsInCombat() || bot->GetTransport() ||
        bot->GetMap()->Instanceable() || !AI_VALUE(bool, "can fight equal"))
    {
        return false;
    }

    GuildOrderPtr const order = AI_VALUE(GuildOrderPtr, "guild order");
    NewRpgStatus const before = info.GetStatus();
    if (!order || !GoForGuildOrder(*order))
    {
        return false;
    }

    info.worksForGuild = true;
    info.staysNearPlayer = false;
    LOG_DEBUG("playerbots", "[Guild] {} leaves status {} for the work of its guild", bot->GetName(), uint32(before));
    return true;
}

bool NewRpgStatusUpdateAction::GoForGuildOrder(GuildOrder const& order)
{
    // Without a place for the order the bot does something else.
    constexpr uint32 PAUSE = MINUTE * IN_MILLISECONDS;
    constexpr uint8 FULL_BAGS = 80;
    NewRpgInfo& info = botAI->rpgInfo;
    if (info.lastGuildOrder && GetMSTimeDiffToNow(info.lastGuildOrder) < PAUSE)
    {
        return false;
    }

    info.lastGuildOrder = getMSTime();
    if (GoToReagentVendor())
    {
        return true;
    }

    if (GuildOrderHelpers::IsDone(bot, order) || AI_VALUE(uint8, "bag space") > FULL_BAGS)
    {
        return false;
    }

    switch (order.type)
    {
        case GuildOrderType::Farm:
        {
            // As in cmangos: first with a gathering skill, and else from the creatures that have it.
            std::vector<uint32> nodes;
            std::vector<uint32> corpses;
            std::vector<uint32> prey;
            for (DropSource const& source : sItemSourceMgr.GetDrops(order.itemId))
            {
                if (source.entry < 0)
                {
                    uint32 skillId = 0;
                    uint32 value = 0;
                    if (GatherNodeMgr::GetGatherSkill(sObjectMgr->GetGameObjectTemplate(-source.entry), skillId,
                                                      value) &&
                        HasSkillFor(botAI, skillId, value))
                    {
                        nodes.push_back(-source.entry);
                    }
                }
                else if (!CanHunt(source.entry))
                {
                    continue;
                }
                else if (!source.skillId)
                {
                    prey.push_back(source.entry);
                }
                else if (HasSkillFor(botAI, source.skillId,
                                     GatherNodeMgr::GetNeededLootSkill(sObjectMgr->GetCreatureTemplate(source.entry))))
                {
                    corpses.push_back(source.entry);
                }
            }

            return GoToGuildPlace(nodes, /*isCreature*/ false, /*isPrey*/ false) ||
                   GoToGuildPlace(corpses, /*isCreature*/ true, /*isPrey*/ true) ||
                   GoToGuildPlace(prey, /*isCreature*/ true, /*isPrey*/ true);
        }
        case GuildOrderType::Kill:
        {
            std::vector<uint32> prey;
            for (uint32 const entry : order.creatures)
            {
                if (CanHunt(entry))
                {
                    prey.push_back(entry);
                }
            }

            return GoToGuildPlace(prey, /*isCreature*/ true, /*isPrey*/ true);
        }
        case GuildOrderType::Explore:
        {
            std::vector<QuestPlace> const places = GetPlacesForBot(order.places);
            if (places.empty())
            {
                return false;
            }

            NewRpgInfo::DoGuildOrder data;
            data.order = AI_VALUE(GuildOrderPtr, "guild order");
            if (!data.order)  // The leader took it away just now.
            {
                return false;
            }

            data.pos = PickQuestPlace(places).pos;
            info.ChangeToGuildOrder(std::move(data));
            return true;
        }
        case GuildOrderType::AuctionHouse:
        {
            std::vector<NewRpgInfo::CityStop> stops = SelectCityStops({TravelMgr::CityPlaceType::Auctioneer});
            if (stops.empty())
            {
                return false;
            }

            info.ChangeToGoCity(std::move(stops));
            return true;
        }
        case GuildOrderType::QuestReward:
        {
            Quest const* quest = sObjectMgr->GetQuestTemplate(order.questId);
            if (!quest)
            {
                return false;
            }

            if (bot->GetQuestStatus(order.questId) != QUEST_STATUS_NONE)
            {
                if (GetQuestPlaces(order.questId).empty())
                {
                    return false;
                }

                info.ChangeToDoQuest(order.questId);
                return true;
            }

            std::vector<uint32> creatures;
            for (auto const& [entry, questId] : *sObjectMgr->GetCreatureQuestRelationMap())
            {
                if (questId == order.questId)
                {
                    creatures.push_back(entry);
                }
            }

            std::vector<uint32> objects;
            for (auto const& [entry, questId] : *sObjectMgr->GetGOQuestRelationMap())
            {
                if (questId == order.questId)
                {
                    objects.push_back(entry);
                }
            }

            return GoToGuildPlace(creatures, /*isCreature*/ true, /*isPrey*/ false) ||
                   GoToGuildPlace(objects, /*isCreature*/ false, /*isPrey*/ false);
        }
        default:
            return false;
    }
}

bool NewRpgStatusUpdateAction::GoToGuildPlace(std::vector<uint32> const& entries, bool isCreature, bool isPrey)
{
    std::vector<QuestPlace> places;
    for (bool const otherMaps : {false, true})
    {
        if (places.empty())
        {
            for (uint32 const entry : entries)
            {
                AddQuestPlace(places, isCreature ? int32(entry) : -int32(entry), 0, isPrey, otherMaps);
            }
        }
    }

    if (places.empty())
    {
        return false;
    }

    NewRpgInfo::DoGuildOrder data;
    data.order = AI_VALUE(GuildOrderPtr, "guild order");
    if (!data.order)
    {
        return false;
    }

    data.pos = PickQuestPlace(places).pos;
    if (isPrey)
    {
        data.prey.insert(entries.begin(), entries.end());
    }
    else if (!data.order->questId)
    {
        data.nodes.insert(entries.begin(), entries.end());
    }

    LOG_DEBUG("playerbots",
              "[Guild] {} (level {}) goes {:.0f} yards for the guild: order type {}, item {}, quest {}, "
              "{} kinds of places",
              bot->GetName(), bot->GetLevel(), GetDistanceTo(data.pos), uint32(data.order->type), data.order->itemId,
              data.order->questId, entries.size());
    botAI->rpgInfo.ChangeToGuildOrder(std::move(data));
    return true;
}

// cmangos "should travel named::reagent vendor": the vials and threads for what the bot can make for the guild.
bool NewRpgStatusUpdateAction::GoToReagentVendor()
{
    // It can be too expensive.
    constexpr uint32 PAUSE = 10 * MINUTE * IN_MILLISECONDS;
    constexpr uint32 MIN_MONEY = 10 * SILVER;
    NewRpgInfo& info = botAI->rpgInfo;
    if (bot->GetMoney() < MIN_MONEY || (info.lastReagentTrip && GetMSTimeDiffToNow(info.lastReagentTrip) < PAUSE))
    {
        return false;
    }

    std::vector<uint32> const missing = AI_VALUE(std::vector<uint32>, "missing reagents");
    WorldPosition const vendor = missing.empty() ? WorldPosition() : SelectVendorOf(missing);
    if (vendor == WorldPosition())
    {
        return false;
    }

    info.lastReagentTrip = getMSTime();
    info.ChangeToGoInnOrVillage(vendor, /*toQuestGiver*/ false, /*toVendor*/ true);
    return true;
}

bool NewRpgGuildMeetingAction::Execute(Event /*event*/)
{
    constexpr float ARRIVAL_RANGE = 20.0f;
    constexpr float WALK_RANGE = 15.0f;
    constexpr float WALK_STEP = 8.0f;
    NewRpgInfo& info = botAI->rpgInfo;
    auto const* data = std::get_if<NewRpgInfo::GuildMeeting>(&info.data);
    if (!data)
    {
        return false;
    }

    if (bot->GetMapId() != data->pos.GetMapId() || bot->GetExactDist2d(data->pos) > ARRIVAL_RANGE)
    {
        return MoveFarTo(data->pos, /*countRetry*/ true, /*isBeside*/ true);
    }

    info.EndTravel();
    // It is here on purpose: that is not stuck. Else it uses its hearthstone after 15 minutes.
    RESET_AI_VALUE(WorldPosition, "current position");
    RESET_AI_VALUE(uint32, "progress");
    return RoamNear(data->pos, WALK_RANGE, WALK_STEP);
}

bool NewRpgGuildOrderAction::Execute(Event /*event*/)
{
    constexpr float ARRIVAL_RANGE = 10.0f;
    constexpr float WALK_RANGE = 60.0f;
    constexpr float WALK_STEP = 30.0f;
    NewRpgInfo& info = botAI->rpgInfo;
    auto* data = std::get_if<NewRpgInfo::DoGuildOrder>(&info.data);
    if (!data)
    {
        return false;
    }

    if (!data->lastReach)
    {
        if (bot->GetMapId() != data->pos.GetMapId() || bot->GetExactDist2d(data->pos) > ARRIVAL_RANGE)
        {
            return MoveFarTo(data->pos);
        }

        data->lastReach = getMSTime();
        // The time on the way does not count for the work.
        info.startT += info.EndTravel();
        if (!data->nodes.empty())
        {
            std::unordered_set<uint32> nodes = data->nodes;
            info.ChangeToDoGather(std::move(nodes));
        }

        return true;
    }

    if (GuildOrderHelpers::IsDone(bot, *data->order))
    {
        info.ChangeToIdle();
        return true;
    }

    if (data->order->questId)
    {
        return GoToQuestGiver(data->order->questId);
    }

    return RoamNear(data->pos, WALK_RANGE, WALK_STEP);
}

bool NewRpgGuildOrderAction::GoToQuestGiver(uint32 questId)
{
    GuidVector givers = AI_VALUE(GuidVector, "nearest npcs");
    GuidVector const objects = AI_VALUE(GuidVector, "nearest game objects");
    givers.insert(givers.end(), objects.begin(), objects.end());
    for (ObjectGuid const& guid : givers)
    {
        WorldObject* giver = ObjectAccessor::GetWorldObject(*bot, guid);
        if (giver && giver->hasQuest(questId))
        {
            return !bot->CanInteractWithQuestGiver(giver) && MoveWorldObjectTo(guid);
        }
    }

    // It is dead or walks around: something else first.
    botAI->rpgInfo.lastGuildOrder = getMSTime();
    botAI->rpgInfo.ChangeToIdle();
    return true;
}
