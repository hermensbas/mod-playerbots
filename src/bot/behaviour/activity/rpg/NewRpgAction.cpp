/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgAction.h"
#include "AuctionBuyAction.h"
#include "BotEventCounter.h"
#include "Containers.h"
#include "DBCStores.h"
#include "FishValues.h"
#include "GameTime.h"
#include "ChatHelper.h"
#include "GatherNodeMgr.h"
#include "GuildOrderValues.h"
#include "ItemSourceMgr.h"
#include "ItemUsageValue.h"
#include "NewRpgHelpers.h"
#include "NewRpgInfo.h"
#include "NewRpgStrategy.h"
#include "Object.h"
#include "ObjectAccessor.h"
#include "ObjectDefines.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "QuestDef.h"
#include "Random.h"
#include "RandomPlayerbotMgr.h"
#include "SharedDefines.h"
#include "StartDuelAction.h"
#include "Timer.h"
#include "TravelMgr.h"
#include "World.h"
#include <algorithm>
#include <set>
#include <sstream>
#include <string>
#include <utility>

namespace
{
// A trip that ran out of time brought the bot nearer when this part of the distance is left, or less.
constexpr float TRAVEL_NEARER_RATIO = 0.9f;
// The chance in percent that such a bot goes on to the same destination (cmangos RefreshTravelTargetAction).
constexpr int32 TRAVEL_EXTENSION_CHANCE = 90;
// How far a bot with a quest to do goes for an errand that can wait, in yards.
constexpr float RANGE_WITH_QUEST = 1000.0f;

/// The name of an errand for the log.
char const* GetErrandName(NewRpgInfo::Errand errand)
{
    using Errand = NewRpgInfo::Errand;
    switch (errand)
    {
        case Errand::Auction:
            return "a sale at the auction house";
        case Errand::QuestItem:
            return "something for a quest";
        case Errand::ClassTrainer:
            return "class trainer";
        case Errand::RidingTrainer:
            return "riding trainer";
        case Errand::ProfessionTrainer:
            return "profession trainer";
        default:
            return "";
    }
}
}  // namespace

void TellRpgStatusAction::WhisperStatusChange(Player* owner, std::string const& statusName)
{
    if (botAI->rpgInfo.GetStatus() != RPG_IDLE)
    {
        NewRpgHelpers::StartOrder(botAI);
    }

    std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault(
        RPG_STATUS_CHANGED_KEY, RPG_STATUS_CHANGED_DEFAULT, {{"%status", statusName}});
    bot->Whisper(msg, LANG_UNIVERSAL, owner);
}

bool TellRpgStatusAction::Execute(Event event)
{
    Player* owner = event.getOwner();
    if (!owner)
    {
        return false;
    }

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
            "rpg_debug_permission_error", "Only your master or a GM can change my rpg status.", {});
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
    // The order has no limit for the distance to the player.
    info.staysNearPlayer = false;

    if (status == RPG_IDLE)
    {
        info.ChangeToIdle();
        WhisperStatusChange(owner, "IDLE");
        return true;
    }
    else if (status == RPG_DO_REST)
    {
        info.ChangeToDoRest();
        bot->SetStandState(UNIT_STAND_STATE_SIT);
        WhisperStatusChange(owner, "DO_REST");
        return true;
    }
    else if (status == RPG_DO_GRIND_NEAR)
    {
        info.ChangeToDoGrindNear(WorldPosition(bot));
        WhisperStatusChange(owner, "DO_GRIND_NEAR");
        return true;
    }
    else if (status == RPG_DO_WANDER_NPC)
    {
        info.ChangeToDoWanderNpc();
        WhisperStatusChange(owner, "DO_WANDER_NPC");
        return true;
    }
    else if (status == RPG_GO_GRIND)
    {
        WorldPosition pos = SelectRandomGrindPos(bot);
        if (pos == WorldPosition())
        {
            std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault("rpg_no_grind_pos_error",
                                                                               "No grind position available.", {});
            bot->Whisper(msg, LANG_UNIVERSAL, owner);
            return false;
        }
        info.ChangeToGoGrind(pos);
        WhisperStatusChange(owner, "GO_GRIND");
        return true;
    }
    else if (status == RPG_GO_INN_OR_VILLAGE)
    {
        WorldPosition pos = SelectRandomCampPos(bot);
        if (pos == WorldPosition())
        {
            std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault("rpg_no_camp_pos_error",
                                                                               "No camp position available.", {});
            bot->Whisper(msg, LANG_UNIVERSAL, owner);
            return false;
        }
        info.ChangeToGoInnOrVillage(pos);
        WhisperStatusChange(owner, "GO_INN_OR_VILLAGE");
        return true;
    }
    else if (status == RPG_GO_TRAVEL_FLIGHT)
    {
        uint32 flightMasterEntry = 0;
        WorldPosition flightMasterPos;
        std::vector<uint32> path;
        if (!SelectRandomFlightTaxiNode(flightMasterEntry, flightMasterPos, path))
        {
            std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault("rpg_no_flight_path_error",
                                                                               "No flight path available.", {});
            bot->Whisper(msg, LANG_UNIVERSAL, owner);
            return false;
        }
        info.ChangeToGoTravelFlight(flightMasterEntry, flightMasterPos, std::move(path));
        WhisperStatusChange(owner, "GO_TRAVEL_FLIGHT");
        return true;
    }
    else if (status == RPG_GO_OUTDOOR_PVP)
    {
        info.ChangeToGoOutdoorPvp();
        WhisperStatusChange(owner, "GO_OUTDOOR_PVP");
        return true;
    }
    else if (status == RPG_DO_GATHER)
    {
        if (!StartGatherTrip())
        {
            std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "rpg_gather_no_profession_error", "I have no Herbalism, Mining or Skinning, so I can't gather.", {});
            bot->Whisper(msg, LANG_UNIVERSAL, owner);
            return false;
        }
        WhisperStatusChange(owner, "DO_GATHER");
        return true;
    }
    else if (status == RPG_GO_CITY)
    {
        std::vector<NewRpgInfo::CityStop> stops = SelectCityStops();
        if (stops.empty())
        {
            std::string msg =
                PlayerbotTextMgr::instance().GetBotTextOrDefault("rpg_no_city_error", "No city available.", {});
            bot->Whisper(msg, LANG_UNIVERSAL, owner);
            return false;
        }
        info.ChangeToGoCity(std::move(stops));
        WhisperStatusChange(owner, "GO_CITY");
        return true;
    }
    else if (status == RPG_GO_EXPLORE)
    {
        // An order has no limit for the distance.
        if (!StartExploring(WorldPosition(bot), 0.0f))
        {
            std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault("rpg_no_explore_error",
                                                                               "I know every area of my level.", {});
            bot->Whisper(msg, LANG_UNIVERSAL, owner);
            return false;
        }
        WhisperStatusChange(owner, "GO_EXPLORE");
        return true;
    }
    else if (status == RPG_GO_FISH)
    {
        WorldPosition const spot = SelectFishSpot();
        if (spot == WorldPosition() || !FishingHelpers::GetFishingPole(bot))
        {
            std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault("rpg_no_fish_spot_error",
                                                                               "No place to fish available.", {});
            bot->Whisper(msg, LANG_UNIVERSAL, owner);
            return false;
        }
        info.ChangeToGoFish(spot);
        WhisperStatusChange(owner, "GO_FISH");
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
                {
                    continue;
                }
                if (!GetQuestPlaces(qid, /*otherMaps*/ false).empty())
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
                "rpg_invalid_quest_error", "Invalid quest %quest_id", {{"%quest_id", std::to_string(questId)}});
            bot->Whisper(msg, LANG_UNIVERSAL, owner);
            return false;
        }
        info.ChangeToDoQuest(questId);
        WhisperStatusChange(owner, "DO_QUEST " + std::to_string(questId));
        return true;
    }

    std::string msg = PlayerbotTextMgr::instance().GetBotTextOrDefault(
        "rpg_unknown_status_error",
        "Unknown rpg status. Options: idle, do rest, do grind near, do wander npc, "
        "go grind, go inn or village, do quest [<id>], go travel flight, go outdoor pvp, do gather, go city, "
        "go fish, go explore.",
        {});
    bot->Whisper(msg, LANG_UNIVERSAL, owner);
    return false;
}

bool RpgOnlyAction::Execute(Event event)
{
    Player* owner = event.getOwner();
    if (!owner)
    {
        return false;
    }

    std::string const name = event.getParam();
    NewRpgInfo& info = botAI->rpgInfo;
    NewRpgStatus const status = NewRpgInfo::StatusFromString(name);
    if (name != "off" && (status == RPG_STATUS_END || status == RPG_IDLE))
    {
        bot->Whisper(
            PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "rpg_only_usage",
                "Type 'rpg only' with: doQuest, doGather, goCity, goFish, goExplore, goGrind, goInnOrVillage, "
                "goTravelFlight, doGrindNear, doWanderNpc, goOutdoorPvp, doRest. 'rpg only off' = everything again.",
                {}),
            LANG_UNIVERSAL, owner);
        return false;
    }

    info.ChangeToIdle();
    info.only = name == "off" ? RPG_STATUS_END : status;
    info.activity = RPG_STATUS_END;
    bot->Whisper(PlayerbotTextMgr::instance().GetBotTextOrDefault("rpg_only_changed", "rpg only -> %status",
                                                                  {{"%status", name}}),
                 LANG_UNIVERSAL, owner);
    return true;
}

bool StartRpgDoQuestAction::Execute(Event event)
{
    Player* owner = event.getOwner();
    if (!owner)
    {
        return false;
    }

    std::string const text = event.getParam();
    PlayerbotChatHandler ch(owner);
    uint32 questId = ch.extractQuestId(text);
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    QuestStatus const status = quest ? bot->GetQuestStatus(questId) : QUEST_STATUS_NONE;
    if (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE)
    {
        botAI->rpgInfo.ChangeToDoQuest(questId);
        NewRpgHelpers::StartOrder(botAI);
        bot->Whisper("Start to do quest " + std::to_string(questId), LANG_UNIVERSAL, owner);
        return true;
    }
    bot->Whisper((quest ? "I do not have this quest: " : "Invalid quest ") + text, LANG_UNIVERSAL, owner);
    return false;
}

// From cmangos (FocusTravelTargetAction). It says which ones it cannot do, there it says nothing.
bool OnlyQuestsAction::Execute(Event event)
{
    Player* owner = event.getOwner();
    if (!owner)
    {
        return false;
    }

    std::string const text = event.getParam();
    NewRpgInfo& info = botAI->rpgInfo;
    if (text == "?")
    {
        TellQuests(owner, info.onlyQuests.empty() ? "I do all quests." : "I only do these quests:", info.onlyQuests);
        return true;
    }

    if (text.empty())
    {
        info.EndOrder();
        TellQuests(owner, "I do all quests again.", {});
        return true;
    }

    std::set<uint32> quests = ChatHelper::ExtractAllQuestIds(text);
    if (quests.empty())
    {
        std::string numbers = text;
        std::ranges::replace(numbers, ',', ' ');
        std::istringstream stream(numbers);
        for (uint32 questId; stream >> questId;)
        {
            quests.insert(questId);
        }
    }

    std::set<uint32> refused;
    for (uint32 const questId : quests)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        QuestStatus const status = quest ? bot->GetQuestStatus(questId) : QUEST_STATUS_NONE;
        bool const hasQuest = status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE;
        if (!hasQuest && (!quest || NewRpgHelpers::IsHandOverQuest(quest) || !bot->CanTakeQuest(quest, false) ||
                          !bot->CanAddQuest(quest, false)))
        {
            refused.insert(questId);
        }
    }

    for (uint32 const questId : refused)
    {
        quests.erase(questId);
    }

    if (!refused.empty() || quests.empty())
    {
        TellQuests(owner, refused.empty() ? "Which quests?" : "I cannot take these quests now:", refused);
    }

    if (quests.empty())
    {
        return false;
    }

    info.EndOrder();
    info.onlyQuests = quests;
    NewRpgHelpers::SwitchOnRpg(botAI);
    TellQuests(owner, "I will now only do these quests:", quests);
    return true;
}

void OnlyQuestsAction::TellQuests(Player* owner, std::string const& text, std::set<uint32> const& quests)
{
    bot->Whisper(PlayerbotTextMgr::instance().GetBotTextOrDefault(text, text, {}), LANG_UNIVERSAL, owner);
    for (uint32 const questId : quests)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        bot->Whisper(quest ? ChatHelper::FormatQuest(quest) : std::to_string(questId), LANG_UNIVERSAL, owner);
    }
}

void NewRpgStatusUpdateAction::GoOnWithListedQuests()
{
    std::set<uint32>& only = botAI->rpgInfo.onlyQuests;
    for (uint32 const questId : std::set<uint32>(only))
    {
        if (bot->GetQuestRewardStatus(questId))
        {
            NewRpgHelpers::EndListedQuest(botAI, questId);
        }
    }

    if (only.empty() || StartListedQuest())
    {
        return;
    }

    std::string quests;
    for (uint32 const questId : only)
    {
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
        {
            quests += " " + ChatHelper::FormatQuest(quest);
        }
    }

    only.clear();
    botAI->TellMaster(PlayerbotTextMgr::instance().GetBotTextOrDefault(
        "rpg_only_quests_impossible", "I cannot go on with these quests now:%quests", {{"%quests", quests}}));
}

bool NewRpgStatusUpdateAction::WorkNearPlayer()
{
    // The chances of cmangos for a bot in a group.
    constexpr int32 CHANCE_TO_GATHER = 40;
    constexpr int32 CHANCE_OF_QUEST = 95;
    constexpr uint32 LOOK_INTERVAL = 5 * IN_MILLISECONDS;
    if (!botAI->HasGameClientMaster() || !sRandomPlayerbotMgr.IsRandomBot(bot) ||
        GetMSTimeDiffToNow(_lastWorkLook) < LOOK_INTERVAL)
    {
        return false;
    }

    _lastWorkLook = getMSTime();
    NewRpgInfo& info = botAI->rpgInfo;
    info.activity = RPG_STATUS_END;
    info.staysNearPlayer = true;
    auto const isAllowed = [&info](NewRpgStatus status)
    { return info.only == RPG_STATUS_END ? sPlayerbotAIConfig.RpgStatusProbWeight[status] > 0 : info.only == status; };
    if (isAllowed(RPG_DO_GATHER) && roll_chance_i(CHANCE_TO_GATHER) && CheckRpgStatusAvailable(RPG_DO_GATHER))
    {
        if (GatherNodeSpawn const* node = sGatherNodeMgr.GetNearestLiveNode(bot, {}, botAI->GetRange("wandermax"));
            node && NewRpgHelpers::IsInReachOfPlayer(botAI, node->pos))
        {
            info.ChangeToDoGather();
            return true;
        }
    }

    if (isAllowed(RPG_DO_QUEST) && roll_chance_i(CHANCE_OF_QUEST) && StartStatus(RPG_DO_QUEST))
    {
        return true;
    }

    // In a town it visits the NPCs, and next to a farm it does the one or the other.
    constexpr int32 CHANCE_TO_GRIND = 10;
    auto const isNearPlayer = [this](ObjectGuid const& guid)
    {
        WorldObject const* object = ObjectAccessor::GetWorldObject(*bot, guid);
        return object && NewRpgHelpers::IsInReachOfPlayer(botAI, WorldPosition(object));
    };
    bool const isBesideNpcs = std::ranges::any_of(AI_VALUE(GuidVector, "possible new rpg targets"), isNearPlayer);
    if (!isAllowed(RPG_DO_GRIND_NEAR) || AI_VALUE(GuidVector, "possible targets").empty() ||
        (isBesideNpcs && !roll_chance_i(CHANCE_TO_GRIND)))
    {
        info.staysNearPlayer = false;
        return false;
    }

    info.ChangeToDoGrindNear(WorldPosition(botAI->GetMaster()));
    return true;
}

void NewRpgStatusUpdateAction::BlockDestination()
{
    NewRpgInfo& info = botAI->rpgInfo;
    if (uint32 const questId = std::exchange(info.questToFetch, 0); questId && info.GetStatus() != RPG_DO_QUEST)
    {
        botAI->BlockQuest(questId, QUEST_BLOCK_NO_PATH);
    }

    if (auto const* doQuest = std::get_if<NewRpgInfo::DoQuest>(&info.data); doQuest && doQuest->questId)
    {
        botAI->BlockQuest(doQuest->questId, QUEST_BLOCK_NO_PATH);
    }
    else if (auto const* village = std::get_if<NewRpgInfo::GoInnOrVillage>(&info.data);
             village && village->toQuestGiver)
    {
        botAI->BlockQuestGiver(village->pos, QUEST_GIVER_BLOCK_NO_PATH);
    }
    else
    {
        // It would go for the same herb or fishing spot again: the lottery chooses something else.
        info.activity = RPG_STATUS_END;
    }
}

bool NewRpgStatusUpdateAction::IsDoneAtQuestGiver()
{
    NewRpgInfo& info = botAI->rpgInfo;
    auto const* wander = std::get_if<NewRpgInfo::DoWanderNpc>(&info.data);
    return wander && wander->giverPos != WorldPosition() && info.HasStatusPersisted(questGiverVisitTime) &&
           GetMSTimeDiffToNow(info.questGiverLastTry) > questGiverVisitTime &&
           NewRpgHelpers::FindQuestGiver(botAI).IsEmpty();
}

// cmangos TravelStrategy: the journeys with a purpose come before all others, in this order and with these chances.
bool NewRpgStatusUpdateAction::GoOnErrand()
{
    using Errand = NewRpgInfo::Errand;
    using Place = TravelMgr::CityPlaceType;

    constexpr int32 CHANCE_TO_SELL = 90;
    constexpr int32 CHANCE_OF_MAIL = 30;
    constexpr uint8 FULL_BAGS = 90;
    // The things and the money of the characters of a player are for the player.
    if (botAI->HasGameClientMaster() || sRandomPlayerbotMgr.IsFreeAlt(bot) || botAI->rpgInfo.only != RPG_STATUS_END)
    {
        return GoToVendor();
    }

    bool const isFull = AI_VALUE(uint8, "bag space") > FULL_BAGS;
    if (AI_VALUE(bool, "should ah sell") && AI_VALUE(bool, "can ah sell") &&
        IsTimeFor(Errand::Auction, CHANCE_TO_SELL) && GoToCity(Errand::Auction, Place::Auctioneer, isFull))
    {
        return true;
    }

    if (GoToVendor() || GoToTrainer(Errand::ClassTrainer, Trainer::Type::Class, NeedMoneyFor::spells) ||
        GoToTrainer(Errand::RidingTrainer, Trainer::Type::Mount, NeedMoneyFor::mount) || GoToMountVendor())
    {
        return true;
    }

    if (AI_VALUE(bool, "can get mail") && AI_VALUE(bool, "should get mail") &&
        IsTimeFor(Errand::Mail, AI_VALUE(bool, "should get money") ? 100 : CHANCE_OF_MAIL) && GoToMailbox())
    {
        return true;
    }

    if ((AI_VALUE(bool, "should bank deposit") || AI_VALUE(bool, "should bank withdraw")) && IsTimeFor(Errand::Bank) &&
        GoToBank())
    {
        return true;
    }

    // Not in cmangos: there a bot only finds such a thing by chance, when it is at an auctioneer for something else.
    // "auction buy" buys nothing with full bags or broken gear.
    if (!AI_VALUE(bool, "should sell") && !AI_VALUE(bool, "should repair") && IsTimeFor(Errand::QuestItem) &&
        AuctionBuyAction::IsSomethingForQuest(botAI, GetQuestItemsToBuy()) &&
        GoToCity(Errand::QuestItem, Place::Auctioneer, /*isUrgent*/ true))
    {
        return true;
    }

    return GoToTrainer(Errand::ProfessionTrainer, Trainer::Type::Tradeskill, NeedMoneyFor::skilltraining) ||
           GoToWorldPvp();
}

// cmangos ("travel named pvp"): one bot out of ten, in the first 15 minutes of an hour, when it has no quest to do. All
// go to the same place, and to another one every 200 minutes.
bool NewRpgStatusUpdateAction::GoToWorldPvp()
{
    constexpr uint8 MIN_LEVEL = 51;
    constexpr uint32 ONE_OF = 10;
    constexpr time_t TIME_IN_HOUR = 15 * MINUTE;
    constexpr time_t TIME_AT_PLACE = 200 * MINUTE;
    // The flight masters of the Horde in Tarren Mill, the Crossroads, Cenarion Hold, Light's Hope Chapel and Grom'gol
    constexpr std::array<uint32, 5> TAXI_NODES = {13, 25, 72, 68, 20};
    time_t const now = GameTime::GetGameTime().count();
    if (!sWorld->IsPvPRealm() || bot->GetLevel() < MIN_LEVEL || bot->GetGUID().GetCounter() % ONE_OF ||
        now % HOUR > TIME_IN_HOUR || HasQuestToDo() || !IsTimeFor(NewRpgInfo::Errand::WorldPvp))
    {
        return false;
    }

    TaxiNodesEntry const* node =
        sTaxiNodesStore.LookupEntry(TAXI_NODES[std::size_t(now / TIME_AT_PLACE) % TAXI_NODES.size()]);
    if (!node || node->map_id != bot->GetMapId())
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[Errand] {} (level {}) goes to {} to fight", bot->GetName(), bot->GetLevel(),
              node->name[LOCALE_enUS]);
    botAI->rpgInfo.ChangeToGoGrind(WorldPosition(node->map_id, node->x, node->y, node->z));
    return true;
}

bool NewRpgStatusUpdateAction::IsTimeFor(NewRpgInfo::Errand errand, int32 chance)
{
    constexpr uint32 PAUSE = 10 * MINUTE * IN_MILLISECONDS;
    uint32& last = botAI->rpgInfo.lastErrands[size_t(errand)];
    if ((last && GetMSTimeDiffToNow(last) < PAUSE) || !roll_chance_i(chance))
    {
        return false;
    }

    last = getMSTime();
    return true;
}

bool NewRpgStatusUpdateAction::GoToCity(NewRpgInfo::Errand errand, TravelMgr::CityPlaceType type, bool isUrgent)
{
    std::vector<NewRpgInfo::CityStop> stops =
        SelectCityStops({type}, !isUrgent && HasQuestToDo() ? RANGE_WITH_QUEST : 0.0f);
    if (stops.empty())
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[Errand] {} (level {}) goes to a city for {}, {}, bags {}%", bot->GetName(),
              bot->GetLevel(), GetErrandName(errand), DescribeDistance(stops.back().pos), AI_VALUE(uint8, "bag space"));
    botAI->rpgInfo.ChangeToGoCity(std::move(stops), /*isErrand*/ true);
    return true;
}

bool NewRpgStatusUpdateAction::GoToTrainer(NewRpgInfo::Errand errand, Trainer::Type type, NeedMoneyFor purse)
{
    // Only when it can pay all that it wants to learn.
    uint32 const cost = AI_VALUE2(uint32, "train cost", uint32(type));
    if (!cost || !AI_VALUE2(bool, "has all money for", uint32(purse)) || !IsTimeFor(errand))
    {
        return false;
    }

    // For its class and for riding also far away: nearly every bot has a quest to do, and would not learn anything.
    bool const canWait = type == Trainer::Type::Tradeskill && HasQuestToDo();
    WorldPosition const trainer = SelectTrainer(type, canWait ? RANGE_WITH_QUEST : 0.0f);
    if (trainer == WorldPosition())
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[Errand] {} (level {}) goes to a {}, {}, to learn for {} copper", bot->GetName(),
              bot->GetLevel(), GetErrandName(errand), DescribeDistance(trainer), cost);
    botAI->rpgInfo.ChangeToGoInnOrVillage(trainer, /*toQuestGiver*/ false, /*toVendor*/ true);
    return true;
}

bool NewRpgStatusUpdateAction::GoToMailbox()
{
    WorldPosition const mailbox = SelectMailbox(HasQuestToDo() ? RANGE_WITH_QUEST : 0.0f);
    if (mailbox == WorldPosition())
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[Errand] {} (level {}) goes to a mailbox, {}", bot->GetName(), bot->GetLevel(),
              DescribeDistance(mailbox));
    botAI->rpgInfo.ChangeToGoInnOrVillage(mailbox, /*toQuestGiver*/ false, /*toVendor*/ true);
    return true;
}

bool NewRpgStatusUpdateAction::GoToBank()
{
    // cmangos has this rule for a vendor, a mailbox and the auction house, and not for the bank: there a bot crosses
    // the continent with one piece of meat.
    constexpr uint8 FULL_BAGS = 90;
    bool const canWait = AI_VALUE(uint8, "bag space") <= FULL_BAGS && HasQuestToDo();
    WorldPosition const banker = SelectBanker(canWait ? RANGE_WITH_QUEST : 0.0f);
    if (banker == WorldPosition())
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[Errand] {} (level {}) goes to its bank, {}, bags {}%", bot->GetName(), bot->GetLevel(),
              DescribeDistance(banker), AI_VALUE(uint8, "bag space"));
    botAI->rpgInfo.ChangeToGoInnOrVillage(banker, /*toQuestGiver*/ false, /*toVendor*/ true);
    return true;
}

// cmangos "available mount vendors" and "can buy mount".
bool NewRpgStatusUpdateAction::GoToMountVendor()
{
    constexpr uint8 MIN_LEVEL = 20;
    if (bot->GetLevel() < MIN_LEVEL || !IsTimeFor(NewRpgInfo::Errand::Mount))
    {
        return false;
    }

    static std::vector<uint32> const mounts = []()
    {
        std::vector<uint32> found;
        for (auto const& [itemId, proto] : *sObjectMgr->GetItemTemplateStore())
        {
            if (!sItemSourceMgr.GetVendors(itemId).empty() && ItemUsageValue::GetMountSpell(&proto))
            {
                found.push_back(itemId);
            }
        }

        return found;
    }();

    uint32 const money = AI_VALUE2(uint32, "free money for", uint32(NeedMoneyFor::mount));
    std::vector<uint32> wanted;
    for (uint32 const itemId : mounts)
    {
        if (uint32(sObjectMgr->GetItemTemplate(itemId)->BuyPrice) <= money &&
            AI_VALUE2(ItemUsage, "item usage", itemId) == ITEM_USAGE_EQUIP)
        {
            wanted.push_back(itemId);
        }
    }

    WorldPosition const vendor =
        wanted.empty() ? WorldPosition() : SelectVendorOf(wanted, HasQuestToDo() ? RANGE_WITH_QUEST : 0.0f);
    if (vendor == WorldPosition())
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[Errand] {} (level {}) goes to a vendor for a mount, {}", bot->GetName(), bot->GetLevel(),
              DescribeDistance(vendor));
    botAI->rpgInfo.ChangeToGoInnOrVillage(vendor, /*toQuestGiver*/ false, /*toVendor*/ true);
    return true;
}

// With nearly broken gear or full bags the bot goes to the nearest vendor. When that can wait and there is a quest to
// do, only to one nearby.
bool NewRpgStatusUpdateAction::GoToVendor()
{
    constexpr int32 CHANCE = 90;
    constexpr uint8 FULL_BAGS = 90;

    // From cmangos: also for the bots that it leads.
    bool const isToRepair =
        (AI_VALUE(bool, "should repair") && AI_VALUE(bool, "can repair")) ||
        (bot->GetGroup() && AI_VALUE2(bool, "group or", "should repair,can repair,following party"));
    bool const isForOthers = bot->GetGroup() && AI_VALUE2(bool, "group or", "should sell,can sell,following party");
    // The character of a player only sells grey things.
    if (!isToRepair && !isForOthers &&
        (!(AI_VALUE(bool, "should sell") && AI_VALUE(bool, "can sell")) ||
         ((sRandomPlayerbotMgr.IsFreeAlt(bot) || botAI->HasGameClientMaster()) &&
          !AI_VALUE2(uint32, "item count", "gray"))))
    {
        return false;
    }

    if (!IsTimeFor(NewRpgInfo::Errand::Vendor, CHANCE))
    {
        return false;
    }

    bool const canWait = !isToRepair && AI_VALUE(uint8, "bag space") <= FULL_BAGS;
    WorldPosition const vendor = SelectVendor(isToRepair, canWait && HasQuestToDo() ? RANGE_WITH_QUEST : 0.0f);
    if (vendor == WorldPosition())
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[Errand] {} (level {}) goes to a vendor to {}, {}, bags {}%, gear {}%", bot->GetName(),
              bot->GetLevel(), isToRepair ? "repair" : "sell", DescribeDistance(vendor), AI_VALUE(uint8, "bag space"),
              AI_VALUE(uint8, "durability"));
    botAI->rpgInfo.ChangeToGoInnOrVillage(vendor, /*toQuestGiver*/ false, /*toVendor*/ true);
    return true;
}

bool NewRpgStatusUpdateAction::IsTimeOver(NewRpgStatus status)
{
    NewRpgInfo& info = botAI->rpgInfo;
    if (info.only == status)
    {
        return false;
    }

    // GO_GRIND and GO_INN_OR_VILLAGE are one activity with what the bot does at the place.
    bool const isAtPlace = (info.activity == RPG_GO_GRIND && status == RPG_DO_GRIND_NEAR) ||
                           (info.activity == RPG_GO_INN_OR_VILLAGE && status == RPG_DO_WANDER_NPC);
    if (info.activity == status || isAtPlace)
    {
        return GetMSTimeDiffToNow(info.activityStart) > info.activityTime;
    }

    // It began in another way: an order, or the end of a trip.
    return info.HasStatusPersisted(uint32(sPlayerbotAIConfig.RpgStatusMaxMinutes[status] * MINUTE * IN_MILLISECONDS));
}

bool NewRpgStatusUpdateAction::HasNothingToGrind()
{
    constexpr uint32 MAX_LOOK_TIME = MINUTE * IN_MILLISECONDS;
    // The bot looks each second or so. After a fight or a pause it is much longer ago.
    constexpr uint32 MAX_STEP = 5 * IN_MILLISECONDS;

    NewRpgInfo& info = botAI->rpgInfo;
    auto* grind = std::get_if<NewRpgInfo::DoGrindNear>(&info.data);
    if (!grind || info.only == RPG_DO_GRIND_NEAR)
    {
        return false;
    }

    uint32 const step = grind->lastLook ? std::min(GetMSTimeDiffToNow(grind->lastLook), MAX_STEP) : 0;
    grind->lastLook = getMSTime();
    grind->lookTime = AI_VALUE(Unit*, "grind target") ? 0 : grind->lookTime + step;
    return grind->lookTime > MAX_LOOK_TIME;
}

bool NewRpgStatusUpdateAction::GoOnWithActivity()
{
    NewRpgInfo& info = botAI->rpgInfo;
    NewRpgStatus const activity = info.activity;
    // The others are done when they end.
    if (activity != RPG_DO_QUEST && activity != RPG_DO_GATHER && activity != RPG_GO_FISH)
    {
        return false;
    }

    if (!IsTimeOver(activity) && CheckRpgStatusAvailable(activity) && StartStatus(activity))
    {
        return true;
    }

    info.activity = RPG_STATUS_END;
    return false;
}

bool NewRpgStatusUpdateAction::HasQuestToDo()
{
    for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        if (uint32 const questId = bot->GetQuestSlotQuestId(slot);
            questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE && !botAI->IsQuestBlocked(questId))
        {
            return true;
        }
    }

    return false;
}

// From cmangos (ChooseRpgTargetAction): a bot that is not on a journey also visits players in sight, and one out of
// four asks for a duel then. Not in cmangos: a pause after each visit, or the bots would do few quests.
bool NewRpgStatusUpdateAction::GoForDuel()
{
    // Seldom somebody stands still nearby at the right moment.
    constexpr uint32 LOOK_INTERVAL = 30 * IN_MILLISECONDS;
    constexpr uint32 PAUSE_MIN = 5 * MINUTE * IN_MILLISECONDS;
    constexpr uint32 PAUSE_MAX = 15 * MINUTE * IN_MILLISECONDS;

    NewRpgInfo& info = botAI->rpgInfo;
    NewRpgStatus const status = info.GetStatus();
    if ((status != RPG_DO_QUEST && status != RPG_DO_GATHER && status != RPG_DO_GRIND_NEAR && status != RPG_DO_REST) ||
        info.only != RPG_STATUS_END || info.IsTraveling() || bot->IsMounted() || bot->GetTradeData() ||
        NewRpgHelpers::HasOrder(botAI))
    {
        return false;
    }

    // Not all bots at once after the start.
    if (!_lastDuelLook)
    {
        _lastDuelLook = getMSTime();
        _duelPause = urand(0, PAUSE_MAX);
    }

    if (GetMSTimeDiffToNow(_lastDuelLook) < _duelPause)
    {
        return false;
    }

    _lastDuelLook = getMSTime();
    _duelPause = LOOK_INTERVAL;
    GuidVector const opponents = StartDuelAction::FindOpponents(botAI);
    if (opponents.empty())
    {
        return false;
    }

    _duelPause = urand(PAUSE_MIN, PAUSE_MAX);
    info.ChangeToOneVisit(Acore::Containers::SelectRandomContainerElement(opponents));
    LOG_DEBUG("playerbots", "[Duel] {} leaves its work for somebody in sight", bot->GetName());
    return true;
}

// cmangos drops the travel target when an NPC in sight takes a finished quest. The search for quest givers
// does that already for the NPCs near the bot; this is for a quest taker elsewhere on the map.
bool NewRpgStatusUpdateAction::CanHandInQuest()
{
    NewRpgStatus const only = botAI->rpgInfo.only;
    if (only == RPG_STATUS_END ? !sPlayerbotAIConfig.RpgStatusProbWeight[RPG_DO_QUEST] : only != RPG_DO_QUEST)
    {
        return false;
    }

    // Not at the start of the status: the lottery has just chosen it.
    if (!botAI->rpgInfo.HasStatusPersisted(handInCheckInterval) ||
        GetMSTimeDiffToNow(_lastHandInCheck) < handInCheckInterval)
    {
        return false;
    }

    _lastHandInCheck = getMSTime();

    for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 const questId = bot->GetQuestSlotQuestId(slot);
        if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_COMPLETE || botAI->IsQuestBlocked(questId))
        {
            continue;
        }

        if (!GetQuestPlaces(questId, /*otherMaps*/ false).empty())
        {
            return true;
        }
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

    // A bot that a player or another bot leads has no goals of its own, as in cmangos (TravelAction). It would leave
    // its group for a quest: "follow" comes after the actions of a status. It only does what the player asks for, and
    // what it finds near the player.
    bool isBesidePlayer = false;
    if (NewRpgHelpers::IsLed(botAI))
    {
        Player const* player = botAI->GetMaster();
        bool const canVisit = NewRpgHelpers::CanVisitNearLeader(botAI) && !player->IsMounted();
        if (canVisit && status == RPG_DO_WANDER_NPC && !IsTimeOver(RPG_DO_WANDER_NPC))
        {
            return false;
        }

        bool const canStart = canVisit && status == RPG_IDLE && !player->isMoving() && !player->IsInCombat();
        if (canStart && WorkNearPlayer())
        {
            return true;
        }

        // Not in cmangos: only while the player stands on foot, with a pause in between, and not all bots at once.
        uint32 const pause = (visitPauseMin + bot->GetGUID().GetCounter() % visitPauseSpread) * IN_MILLISECONDS;
        if (canStart && info.HasStatusPersisted(pause))
        {
            info.ChangeToDoWanderNpc();
            return true;
        }

        if (status == RPG_IDLE)
        {
            return false;
        }

        isBesidePlayer = canVisit && info.staysNearPlayer && status != RPG_DO_WANDER_NPC;
        if (!isBesidePlayer)
        {
            info.ChangeToIdle();
            return true;
        }
    }

    if (!isBesidePlayer && (GoToGuildMeeting() || PutGuildFirst()))
    {
        return true;
    }

    // cmangos goes all the way back. Here the bot chooses something near its new place.
    bool const isFarAway = info.IsTravelExpired() && info.IsFarAway(info.GetTravelLeft(WorldPosition(bot)));

    // As in cmangos, a trip to a creature that takes too long goes on to another one of its spawns.
    auto* quest = std::get_if<NewRpgInfo::DoQuest>(&info.data);
    bool const hasOtherSpawn = quest && info.IsTravelExpired() && !isFarAway && HasOtherSpawn(*quest);
    if (hasOtherSpawn && GoToNextSpawn(*quest))
    {
        info.startT += info.EndTravel();
        return true;
    }

    if (info.IsTravelExpired())
    {
        bool const nearer = info.GetTravelLeft(WorldPosition(bot)) < info.travelDistance * TRAVEL_NEARER_RATIO;

        // Fights, rests and deaths on the way take time too, and a route can first lead away from the destination. As
        // in cmangos, the bot goes on to the same destination with a new time limit. cmangos also does that for a bot
        // that stands still and did not come nearer. Here that ends the trip: the bot does not get there.
        bool const hadFight = info.travelFights > 0;
        bool const isOnTheWay = nearer || hadFight || bot->isMoving();
        char const* const doing = bot->IsInCombat()   ? "in combat"
                                  : bot->isMoving()   ? "moving"
                                  : bot->IsRooted()   ? "rooted"
                                  : bot->IsSitState() ? "sitting"
                                                      : "standing";
        bool const canGoOn =
            isOnTheWay && !isFarAway && !hasOtherSpawn && info.travelExtensions < NewRpgInfo::MAX_TRAVEL_EXTENSIONS;
        // It does not change its mind about something that it needs.
        if (canGoOn && (info.IsOnErrand() || roll_chance_i(TRAVEL_EXTENSION_CHANCE)))
        {
            uint32 const fights = info.travelFights;
            float const lastDistance = info.travelDistance;
            // The time of a trip does not count for the quest (NewRpgDoQuestAction).
            uint32 const travelTime = info.EndTravel();
            if (status == RPG_DO_QUEST)
            {
                info.startT += travelTime;
            }

            ++info.travelExtensions;
            StartTripTimer();
            LOG_DEBUG("playerbots",
                      "[New RPG] {} goes on with its trip in status {}: {:.0f} yards left, extension {}, "
                      "{:.0f} yards left {} seconds ago, {} fights, {}, last step {} {} {} seconds ago",
                      bot->GetName(), uint32(status), info.travelDistance, info.travelExtensions, lastDistance,
                      travelTime / IN_MILLISECONDS, fights, doing, info.lastMoveStep, info.lastMoveResult,
                      GetMSTimeDiffToNow(info.lastMoveTime) / IN_MILLISECONDS);
            return true;
        }

        // This bot does not get there, for example under a tower: leave that destination alone for some time.
        if (!nearer && (!isOnTheWay || info.travelExtensions >= NewRpgInfo::MAX_TRAVEL_EXTENSIONS))
        {
            BlockDestination();
        }

        // Nothing is wrong with a bot that could go on: it only lost the draw.
        sBotEventCounter.Add(bot, canGoOn ? BotEvent::JOURNEY_GIVEN_UP : BotEvent::TRIP_TOO_LONG);
        LOG_DEBUG("playerbots",
                  "[New RPG] {} ends status {}: {} ({}{}), {:.0f} of {:.0f} yards "
                  "left, last step {} {} {} seconds ago, {} at ({:.0f},{:.0f},{:.0f}) map {}, to "
                  "({:.0f},{:.0f},{:.0f}) map {}",
                  bot->GetName(), uint32(status),
                  canGoOn     ? "it changes its mind"
                  : isFarAway ? "it is far away from its goal now"
                              : "the journey takes too long",
                  nearer ? "came nearer" : "not nearer", hadFight ? ", had a fight" : "",
                  info.GetTravelLeft(WorldPosition(bot)), info.travelDistance, info.lastMoveStep, info.lastMoveResult,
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
        if (status != RPG_IDLE && FindWayWithLastTry())
        {
            return true;
        }

        WorldPosition const destination = info.moveFarPos;
        info.moveFarRetry = 0;
        info.moveFarPos = WorldPosition();
        if (quest && GoToNextSpawn(*quest))
        {
            return true;
        }

        if (status != RPG_IDLE)
        {
            BlockDestination();
            sBotEventCounter.Add(bot, BotEvent::TRIP_WITHOUT_WAY);
            LOG_DEBUG("playerbots",
                      "[New RPG] {} ends status {}: no path to its destination, ({:.0f},{:.0f},{:.0f}) "
                      "map {} to ({:.0f},{:.0f},{:.0f}) map {}, failed at {} {}, {}, flight: {}",
                      bot->GetName(), uint32(status), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
                      bot->GetMapId(), destination.GetPositionX(), destination.GetPositionY(),
                      destination.GetPositionZ(), destination.GetMapId(), info.lastFailedStep, info.lastFailedResult,
                      bot->IsMounted() ? "mounted" : "not mounted", info.lastFailedFlight);
            info.ChangeToIdle();
            return true;
        }
    }

    if (!isBesidePlayer && GoForDuel())
    {
        return true;
    }

    switch (status)
    {
        case RPG_IDLE:
            // Its time does not count for the next status. Only these three go on after an errand (GoOnWithActivity).
            if (info.activity != RPG_DO_QUEST && info.activity != RPG_DO_GATHER && info.activity != RPG_GO_FISH)
            {
                info.activity = RPG_STATUS_END;
            }

            if (GoOnErrand())
            {
                return true;
            }

            if (!info.onlyQuests.empty() && !bot->GetMap()->Instanceable())
            {
                GoOnWithListedQuests();
                return true;
            }

            if (GoOnWithActivity())
            {
                return true;
            }

            return RandomChangeStatus({RPG_GO_INN_OR_VILLAGE, RPG_GO_GRIND, RPG_DO_GRIND_NEAR, RPG_DO_WANDER_NPC,
                                       RPG_DO_QUEST, RPG_GO_TRAVEL_FLIGHT, RPG_DO_REST, RPG_GO_OUTDOOR_PVP,
                                       RPG_DO_GATHER, RPG_GO_CITY, RPG_GO_FISH, RPG_GO_EXPLORE});

        case RPG_GO_GRIND:
        {
            auto& data = std::get<NewRpgInfo::GoGrind>(info.data);
            WorldPosition& originalPos = data.pos;
            assert(data.pos != WorldPosition());
            // GO_GRIND -> DO_GRIND_NEAR. In 2D: the grind spot is a creature spawn, which can be in the
            // air or under water.
            if (bot->GetExactDist2d(originalPos) < 10.0f)
            {
                info.EndTravel();
                info.ChangeToDoGrindNear(originalPos);
                return true;
            }

            if (!info.IsTraveling() && info.HasStatusPersisted(statusGoTravelDuration))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_GO_INN_OR_VILLAGE:
        {
            auto& data = std::get<NewRpgInfo::GoInnOrVillage>(info.data);
            WorldPosition& originalPos = data.pos;
            assert(data.pos != WorldPosition());
            // GO_INN_OR_VILLAGE -> DO_WANDER_NPC
            if (bot->GetExactDist(originalPos) < 10.0f)
            {
                info.EndTravel();
                info.ChangeToDoWanderNpc(/*afterTrip*/ true, data.toQuestGiver ? originalPos : WorldPosition(),
                                         data.toVendor ? originalPos : WorldPosition());
                return true;
            }

            if (!info.IsTraveling() && info.HasStatusPersisted(statusGoTravelDuration))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_DO_GRIND_NEAR:
        {
            // DO_GRIND_NEAR -> IDLE
            if (IsTimeOver(RPG_DO_GRIND_NEAR) || HasNothingToGrind() ||
                (info.activity != RPG_GO_GRIND && CanHandInQuest()))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_DO_WANDER_NPC:
        {
            // It got the quest that the player asked for.
            bool const hasFetched = info.questToFetch && bot->GetQuestStatus(info.questToFetch) != QUEST_STATUS_NONE;
            if (hasFetched || IsTimeOver(RPG_DO_WANDER_NPC) ||
                (info.activity != RPG_GO_INN_OR_VILLAGE && !std::get<NewRpgInfo::DoWanderNpc>(info.data).hasErrand &&
                 CanHandInQuest()) ||
                IsDoneAtQuestGiver())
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
            if (!info.IsTraveling() && IsTimeOver(RPG_DO_QUEST))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_GO_TRAVEL_FLIGHT:
        {
            // Arrival is handled inside NewRpgGoTravelFlightAction (it owns
            // take-off and landing); this timeout is the backstop so a
            // bot that never boards or never lands cleanly can't stay
            // wedged in this status. Never fires mid-flight.
            if (!bot->IsInFlight() && info.HasStatusPersisted(statusGoTravelFlightDuration))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_DO_REST:
        {
            // REST -> IDLE
            if (IsTimeOver(RPG_DO_REST))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_GO_OUTDOOR_PVP:
        {
            if (IsTimeOver(RPG_GO_OUTDOOR_PVP))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_DO_GATHER:
        {
            // DO_GATHER -> IDLE. The trip to the first place has its own limit.
            auto const& data = std::get<NewRpgInfo::DoGather>(info.data);
            bool const isOnTheWay = data.place != WorldPosition() && !data.isThere && info.IsTraveling();
            if (!isOnTheWay && IsTimeOver(RPG_DO_GATHER))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_GO_CITY:
        {
            // A long stay at one place goes on to its end.
            if (!info.IsTraveling() && !info.IsStayingInCity() && IsTimeOver(RPG_GO_CITY))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_GO_EXPLORE:
        {
            if (!info.IsTraveling() && IsTimeOver(RPG_GO_EXPLORE))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_GUILD_MEETING:
        {
            if (IsGuildMeetingOver())
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_GUILD_ORDER:
        {
            if (!info.IsTraveling() && info.HasStatusPersisted(statusGuildOrderDuration))
            {
                info.ChangeToIdle();
                return true;
            }
            break;
        }
        case RPG_GO_FISH:
        {
            if (!info.IsTraveling() && IsTimeOver(RPG_GO_FISH))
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
