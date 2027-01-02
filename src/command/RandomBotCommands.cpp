/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "BotActiveAloneNormalizer.h"
#include "BotEventCounter.h"
#include "BudgetValues.h"
#include "Chat.h"
#include "Common.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "JsonUtils.h"
#include "NewRpgInfo.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotCommandHelp.h"
#include "PlayerbotCommands.h"
#include "PlayerbotFactory.h"
#include "Playerbots.h"
#include "PlayerbotsDatabase.h"
#include "RaceMgr.h"
#include "RandomPlayerbotMgr.h"
#include "SharedDefines.h"
#include "TravelNode.h"
#include "UpdateTime.h"
#include "World.h"
#include "WorldConfig.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <functional>
#include <limits>
#include <string_view>
#include <utility>

namespace
{
// A value of a report stands behind these, a title does not.
constexpr std::string_view VALUE_INDENT = "    ";

/// Titles, and values behind four spaces.
void PrintLines(ChatHandler* handler, std::vector<std::string> const& lines)
{
    if (!handler || !handler->GetSession())
    {
        for (std::string const& line : lines)
        {
            LOG_INFO("playerbots", "{}", line);
        }

        return;
    }

    // The chat has no columns and keeps 128 lines: there the values of a part stand behind each other.
    std::string part;
    for (std::string const& line : lines)
    {
        bool const isValue = line.starts_with(VALUE_INDENT);
        if (!isValue && !part.empty())
        {
            handler->SendSysMessage(part);
            part.clear();
        }

        part += isValue ? (part.ends_with(":") ? " " : "; ") + line.substr(4) : line;
    }
    handler->SendSysMessage(part);
}

/// A part of a report in the chat: a golden title, and below it each value on a line of its own, the largest first.
void PrintPart(ChatHandler* handler, std::string const& title, std::vector<std::pair<uint32, std::string>> values)
{
    std::ranges::stable_sort(values, std::ranges::greater(), &std::pair<uint32, std::string>::first);
    handler->PSendSysMessage("|cffffd100{}|r", title);
    for (auto const& [count, name] : values)
    {
        handler->PSendSysMessage("{} - {}", count, name);
    }
}

/// The report about the travel nodes. In the chat it is a list with the number first, as the list of the zones. The
/// console and the log keep the other form: the tool that draws the world map reads it there.
void PrintNodeReport(ChatHandler* handler, std::vector<std::string> const& lines)
{
    if (!handler->GetSession())
    {
        PrintLines(handler, lines);
        return;
    }

    std::string title;
    std::vector<std::pair<uint32, std::string>> values;
    for (std::string const& line : lines)
    {
        if (!line.starts_with(VALUE_INDENT))
        {
            if (!title.empty())
            {
                PrintPart(handler, title, std::exchange(values, {}));
            }

            title = line;
            continue;
        }

        // "    Kalimdor: 1500 nodes, 9000 links" becomes "1500 - Kalimdor (9000 links)".
        std::size_t const colon = line.find(": ");
        std::string const name = line.substr(VALUE_INDENT.size(), colon - VALUE_INDENT.size());
        std::string const value = line.substr(colon + 2);
        if (name == "Total")
        {
            title += " " + value;
            continue;
        }

        std::size_t const comma = value.find(", ");
        std::string const more = comma == std::string::npos ? "" : " (" + value.substr(comma + 2) + ")";
        values.emplace_back(uint32(std::strtoul(value.c_str(), nullptr, 10)), name + more);
    }

    PrintPart(handler, title, std::move(values));
}
}  // namespace

bool PlayerbotCommands::HandleRandomBots(ChatHandler* handler, char const* args)
{
    std::string_view const text = args ? args : "";
    // "level" is the short form of "levelup".
    if (!PlayerbotCommandHelp::HasWord(text, PlayerbotCommandHelp::RANDOM_BOTS) &&
        text.substr(0, text.find(' ')) != "level")
    {
        PlayerbotCommandHelp::Send(handler, "rndbot", "the random bots", PlayerbotCommandHelp::RANDOM_BOTS);
        return true;
    }

    if (text == "queststats" || text == "questdump")
    {
        PlayerbotCommands::SendLookInConsole(handler);
    }

    return RandomPlayerbotMgr::HandlePlayerbotConsoleCommand(handler, args);
}

/// A reload can switch the module off and on again. When it was off at the start, much is missing for that.
static bool IsSwitchedOff(std::string const& command)
{
    return !sPlayerbotAIConfig.Enabled && (command != "reload" || !sPlayerbotAIConfig.wasOn);
}

bool RandomPlayerbotMgr::HandlePlayerbotConsoleCommand(ChatHandler* handler, char const* args)
{
    // The help is in PlayerbotCommandHelp.h.
    std::string const cmd = args ? args : "";
    if (IsSwitchedOff(cmd))
    {
        handler->SendSysMessage("The playerbots are switched off: Playerbots.Enabled = 0 in playerbots.conf.");
        return true;
    }

    if (cmd == "reset")
    {
        PlayerbotsDatabase.Execute(PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_DEL_RANDOM_BOTS));
        std::lock_guard<std::mutex> guard(sRandomPlayerbotMgr._eventCacheLock);
        sRandomPlayerbotMgr.eventCache.clear();
        handler->SendSysMessage("Random bots were reset for all players. Please restart the server.");
        return true;
    }

    if (cmd == "stats")
    {
        sRandomPlayerbotMgr.PrintStats(handler);
        return true;
    }

    if (cmd == "zones")
    {
        sRandomPlayerbotMgr.PrintZones(handler);
        return true;
    }

    if (cmd == "nodes")
    {
        PrintNodeReport(handler, sTravelNodeMap.GetReport());
        return true;
    }

    // Too long for the chat.
    if (cmd == "nodes missing")
    {
        PrintLines(nullptr, sTravelNodeMap.GetMissingPlaces());
        handler->SendSysMessage("The list is in the console and in Playerbots.log.");
        return true;
    }

    if (cmd == "queststats")
    {
        sRandomPlayerbotMgr.PrintQuestStats();
        return true;
    }

    if (cmd == "questdump")
    {
        sRandomPlayerbotMgr.ExportQuestStatsToJson();
        return true;
    }

    if (cmd == "reload")
    {
        // As in cmangos, the files are read again. Without this only the values in memory count.
        sConfigMgr->Reload();
        sPlayerbotAIConfig.Initialize();
        handler->SendSysMessage("playerbots.conf is read again.");
        return true;
    }

    if (cmd == "update")
    {
        sRandomPlayerbotMgr.UpdateAIInternal(0);
        return true;
    }

    std::map<std::string, ConsoleCommandHandler> handlers;
    handlers["init"] = &RandomPlayerbotMgr::RandomizeFirst;
    handlers["clear"] = &RandomPlayerbotMgr::Clear;
    handlers["levelup"] = handlers["level"] = &RandomPlayerbotMgr::IncreaseLevel;
    handlers["refresh"] = &RandomPlayerbotMgr::Refresh;
    handlers["teleport"] = &RandomPlayerbotMgr::RandomTeleportForLevel;
    handlers["revive"] = &RandomPlayerbotMgr::Revive;
    handlers["grind"] = &RandomPlayerbotMgr::RandomTeleport;

    // The first word is the command, the rest the name.
    std::size_t const space = cmd.find(' ');
    std::string const word = cmd.substr(0, space);
    if (auto const j = handlers.find(word); j != handlers.end())
    {
        std::string const name = space != std::string::npos && space + 1 < cmd.size() ? cmd.substr(space + 1) : "%";

        // As in cmangos: the bots that are online, and the beginning of the name is enough.
        std::vector<uint32> botIds;
        for (auto itr = sRandomPlayerbotMgr.GetPlayerBotsBegin(); itr != sRandomPlayerbotMgr.GetPlayerBotsEnd(); ++itr)
        {
            if (Player* bot = itr->second; bot && bot->IsInWorld() && sRandomPlayerbotMgr.IsRandomBot(bot) &&
                                           (name == "%" || StringStartsWithI(bot->GetName(), name)))
            {
                botIds.push_back(bot->GetGUID().GetCounter());
            }
        }

        if (botIds.empty())
        {
            handler->SendSysMessage("There is no such random bot online.");
            return true;
        }

        // One bot in each update of the server: new equipment for thousands at once stops the world for minutes.
        for (uint32 const botId : botIds)
        {
            sRandomPlayerbotMgr._orders.push_back({botId, word, j->second});
        }

        handler->PSendSysMessage("{}: {} bots, one after the other", word, botIds.size());
        return true;
    }

    return true;
}

void RandomPlayerbotMgr::UpdateOrders()
{
    if (_orders.empty())
    {
        return;
    }

    BotOrder const order = _orders.front();
    _orders.pop_front();
    if (Player* bot = ObjectAccessor::FindPlayer(ObjectGuid::Create<HighGuid::Player>(order.bot)))
    {
        LOG_INFO("playerbots", "Command {} for bot {}, {} to go", order.word, bot->GetName(), _orders.size());
        (this->*order.handler)(bot);
    }
}

namespace
{
// What is wrong with a bot. In the order of the lines of `rndbot stats`.
enum class BotProblem : uint8
{
    NO_WEAPON,
    BROKEN_GEAR,
    FREE_TALENT_POINTS,
    FULL_BAGS,
    NO_AMMUNITION,
    NO_TOOLS,
    SPELLS_TO_LEARN,
    COUNT
};

using BotProblems = std::array<uint32, static_cast<std::size_t>(BotProblem::COUNT)>;

/// `isFull`: also the spells of the trainers and the tools, which takes long with thousands of bots.
void CountProblems(Player* bot, PlayerbotAI* botAI, BotProblems& problems, bool isFull)
{
    constexpr uint8 FULL = 95;
    auto const count = [&problems](BotProblem problem, bool isThere)
    { problems[static_cast<std::size_t>(problem)] += isThere; };

    bool isBroken = false;
    for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
    {
        if (Item const* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            isBroken |= item->IsBroken();
        }
    }

    Item const* ranged = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_RANGED);
    bool const isHunter = bot->IsClass(CLASS_HUNTER, CLASS_CONTEXT_WEAPON_SWAP);
    count(BotProblem::NO_WEAPON, !bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND));
    count(BotProblem::BROKEN_GEAR, isBroken);
    count(BotProblem::FREE_TALENT_POINTS, bot->GetFreeTalentPoints() > 0);
    count(BotProblem::FULL_BAGS, botAI->GetAiObjectContext()->GetValue<uint8>("bag space")->Get() >= FULL);
    count(BotProblem::NO_AMMUNITION, isHunter && ranged && !bot->HasItemCount(bot->GetUInt32Value(PLAYER_AMMO_ID)));
    if (!isFull)
    {
        return;
    }

    count(BotProblem::NO_TOOLS, !PlayerbotFactory::GetProfessionTools(bot).empty());
    count(BotProblem::SPELLS_TO_LEARN, TrainCostValue::GetCost(bot, Trainer::Type::Class) > 0);
}

/// Adds the lines about bots with a problem: no weapon, broken gear, full bags and so on.
void AddProblems(std::vector<std::string>& lines, BotProblems const& problems, bool isFull)
{
    auto const get = [&problems](BotProblem problem) { return problems[static_cast<std::size_t>(problem)]; };
    lines.push_back("Bots with a problem now:");
    std::string text = Acore::StringFormat(
        "    No weapon: {}, Broken gear: {}, Free talent points: {}, Full bags: {}, Hunters without ammunition: {}",
        get(BotProblem::NO_WEAPON), get(BotProblem::BROKEN_GEAR), get(BotProblem::FREE_TALENT_POINTS),
        get(BotProblem::FULL_BAGS), get(BotProblem::NO_AMMUNITION));
    if (isFull)
    {
        text += Acore::StringFormat(", Without the tools of a profession: {}, With new spells at the trainer: {}",
                                    get(BotProblem::NO_TOOLS), get(BotProblem::SPELLS_TO_LEARN));
    }

    lines.push_back(text);
}
}  // namespace

void RandomPlayerbotMgr::PrintZones(ChatHandler* handler)
{
    struct ZoneBots
    {
        uint32 id = 0;
        uint32 alliance = 0;
        uint32 horde = 0;
        uint8 lowestLevel = std::numeric_limits<uint8>::max();
        uint8 highestLevel = 0;

        uint32 Total() const { return alliance + horde; }
    };

    if (playerBots.empty())
    {
        handler->SendSysMessage("There are no random bots online.");
        return;
    }

    std::map<uint32, ZoneBots> zones;
    for (auto const& [guid, bot] : playerBots)
    {
        ZoneBots& zone = zones[bot->GetZoneId()];
        zone.id = bot->GetZoneId();
        ++(IsAlliance(bot->getRace()) ? zone.alliance : zone.horde);
        zone.lowestLevel = std::min(zone.lowestLevel, bot->GetLevel());
        zone.highestLevel = std::max(zone.highestLevel, bot->GetLevel());
    }

    std::vector<ZoneBots> rows;
    for (auto const& [id, zone] : zones)
    {
        rows.push_back(zone);
    }

    std::stable_sort(rows.begin(), rows.end(),
                     [](ZoneBots const& a, ZoneBots const& b) { return a.Total() > b.Total(); });

    handler->PSendSysMessage("{} random bots in {} zones, {} on average:", playerBots.size(), rows.size(),
                             playerBots.size() / rows.size());
    for (ZoneBots const& zone : rows)
    {
        AreaTableEntry const* area = sAreaTableStore.LookupEntry(zone.id);
        handler->PSendSysMessage("{} - {} (Alliance {}, Horde {}), level {} to {}", zone.Total(),
                                 area ? area->area_name[LOCALE_enUS] : "unknown", zone.alliance, zone.horde,
                                 zone.lowestLevel, zone.highestLevel);
    }
}

/// How long the updates of the world take: the average, and how many are slow.
static std::string GetUpdateTimeText()
{
    return Acore::StringFormat(
        "{} ms on average. Of the last {}: half below {} ms, 95% below {} ms, 99% below {} ms, slowest {} ms",
        sWorldUpdateTime.GetAverageUpdateTime(), AVG_DIFF_COUNT, sWorldUpdateTime.GetPercentile(50),
        sWorldUpdateTime.GetPercentile(95), sWorldUpdateTime.GetPercentile(99), sWorldUpdateTime.GetPercentile(100));
}

void RandomPlayerbotMgr::PrintStats(ChatHandler* handler)
{
    std::vector<std::string> lines;
    printStatsTimer = time(nullptr);
    lines.push_back(Acore::StringFormat("Random Bots Stats: {} online", playerBots.size()));
    // On top: this is what a player feels.
    lines.push_back("Update of the world:");
    lines.push_back("    " + GetUpdateTimeText());

    std::map<uint8, uint32> alliance, horde;
    for (uint32 i = 0; i < 10; ++i)
    {
        alliance[i] = 0;
        horde[i] = 0;
    }

    std::map<uint8, uint32> perRace;
    std::map<uint8, uint32> perClass;

    std::map<uint8, uint32> lvlPerRace;
    std::map<uint8, uint32> lvlPerClass;
    for (uint8 race = RACE_HUMAN; race < sRaceMgr->GetMaxRaces(); ++race)
    {
        perRace[race] = 0;
        lvlPerRace[race] = 0;
    }

    for (uint8 cls = CLASS_WARRIOR; cls < MAX_CLASSES; ++cls)
    {
        perClass[cls] = 0;
        lvlPerClass[cls] = 0;
    }

    uint32 dps = 0;
    uint32 heal = 0;
    uint32 tank = 0;
    uint32 active = 0;
    uint32 activeForPlayer = 0;
    /*    uint32 update = 0;
        uint32 teleport = 0;*/
    uint32 dead = 0;
    uint32 combat = 0;
    // uint32 revive = 0; //not used, line marked for removal.
    uint32 inFlight = 0;
    uint32 moving = 0;
    uint32 mounted = 0;
    uint32 inBg = 0;
    uint32 rest = 0;
    uint32 engine_noncombat = 0;
    uint32 engine_combat = 0;
    uint32 engine_dead = 0;
    std::unordered_map<NewRpgStatus, int> rpgStatusCount;
    // static NewRpgStatistic rpgStasticTotal;
    uint8 maxBotLevel = 0;
    BotProblems problems{};
    for (PlayerBotMap::iterator i = playerBots.begin(); i != playerBots.end(); ++i)
    {
        Player* bot = i->second;
        if (IsAlliance(bot->getRace()))
        {
            ++alliance[bot->GetLevel()];
        }
        else
        {
            ++horde[bot->GetLevel()];
        }
        maxBotLevel = std::max(maxBotLevel, bot->GetLevel());

        ++perRace[bot->getRace()];
        ++perClass[bot->getClass()];

        lvlPerClass[bot->getClass()] += bot->GetLevel();
        lvlPerRace[bot->getRace()] += bot->GetLevel();

        PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
        if (!botAI)
        {
            LOG_ERROR("playerbots", "Player/Bot {} is registered in sRandomPlayerbotMgr playerBots and has no bot AI!",
                      bot->GetName().c_str());
            continue;
        }

        active += botAI->IsActivityAllowedCached() ? 1 : 0;
        activeForPlayer += botAI->IsActivityAllowedCached() && botAI->IsNeededByPlayer() ? 1 : 0;
        /* TODO: Review statistics on rpg merge
        if (botAI->GetAiObjectContext()->GetValue<bool>("random bot update")->Get())
            ++update;

        uint32 botId = bot->GetGUID().GetCounter();
        if (!GetEventValue(botId, "teleport"))
            ++teleport;
        */
        if (bot->isDead())
        {
            ++dead;
            // if (!GetEventValue(botId, "dead"))
            //++revive;
        }
        if (bot->IsInCombat())
        {
            ++combat;
        }

        if (bot->isMoving())
        {
            ++moving;
        }

        if (bot->IsInFlight())
        {
            ++inFlight;
        }

        if (bot->IsMounted())
        {
            ++mounted;
        }

        if (bot->InBattleground() || bot->InArena())
        {
            ++inBg;
        }

        if (bot->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_RESTING))
        {
            ++rest;
        }

        if (botAI->GetState() == BOT_STATE_NON_COMBAT)
        {
            ++engine_noncombat;
        }

        else if (botAI->GetState() == BOT_STATE_COMBAT)
        {
            ++engine_combat;
        }

        else
        {
            ++engine_dead;
        }

        if (PlayerbotAI::IsHeal(bot, false))
        {
            ++heal;
        }

        else if (PlayerbotAI::IsTank(bot, false))
        {
            ++tank;
        }

        else
        {
            ++dps;
        }

        CountProblems(bot, botAI, problems, handler != nullptr);

        // At its place a bot with GoGrind fights the creatures nearby.
        NewRpgStatus const status = botAI->rpgInfo.GetStatus();
        bool const isAtGrindPlace = status == RPG_DO_GRIND_NEAR && botAI->rpgInfo.activity == RPG_GO_GRIND;
        rpgStatusCount[isAtGrindPlace ? RPG_GO_GRIND : status]++;
        rpgStasticTotal += botAI->rpgStatistic;
        botAI->rpgStatistic = NewRpgStatistic();
    }

    lines.push_back("Bots level:");
    // uint32 maxLevel = sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
    uint32_t currentAlliance = 0, currentHorde = 0;
    uint32_t step = std::max(1, static_cast<int>((maxBotLevel + 4) / 8));
    uint32_t from = 1;

    for (uint8 i = 1; i <= maxBotLevel; ++i)
    {
        currentAlliance += alliance[i];
        currentHorde += horde[i];

        if (((i + 1) % step == 0) || i == maxBotLevel)
        {
            if (currentAlliance || currentHorde)
            {
                lines.push_back(
                    Acore::StringFormat("    {}..{}: {} alliance, {} horde", from, i, currentAlliance, currentHorde));
            }
            currentAlliance = 0;
            currentHorde = 0;
            from = i + 1;
        }
    }

    lines.push_back("Bots race:");
    for (uint8 race = RACE_HUMAN; race < sRaceMgr->GetMaxRaces(); ++race)
    {
        if (perRace[race])
        {
            uint32 lvl = lvlPerRace[race] * 10 / perRace[race];
            float flvl = lvl / 10.0f;
            lines.push_back(Acore::StringFormat("    {}: {}, avg lvl: {}", ChatHelper::FormatRace(race).c_str(),
                                                perRace[race], flvl));
        }
    }

    lines.push_back("Bots class:");
    for (uint8 cls = CLASS_WARRIOR; cls < MAX_CLASSES; ++cls)
    {
        if (perClass[cls])
        {
            uint32 lvl = lvlPerClass[cls] * 10 / perClass[cls];
            float flvl = lvl / 10.0f;
            lines.push_back(Acore::StringFormat("    {}: {}, avg lvl: {}", ChatHelper::FormatClass(cls).c_str(),
                                                perClass[cls], flvl));
        }
    }

    lines.push_back("Bots role:");
    lines.push_back(Acore::StringFormat("    tank: {}, heal: {}, dps: {}", tank, heal, dps));

    lines.push_back("Bots status:");
    lines.push_back(Acore::StringFormat("    Active: {}, of these near or for a player: {}. Turns: {:.1f}%", active,
                                        activeForPlayer, sBotActiveAloneNormalizer.GetTurnPercent()));
    lines.push_back(Acore::StringFormat("    Moving: {}", moving));

    // LOG_INFO("playerbots", "Bots to:");
    // LOG_INFO("playerbots", "    update: {}", update);
    // LOG_INFO("playerbots", "    teleport: {}", teleport);
    // LOG_INFO("playerbots", "    revive: {}", revive);

    lines.push_back(Acore::StringFormat("    In flight: {}", inFlight));
    lines.push_back(Acore::StringFormat("    On mount: {}", mounted));
    lines.push_back(Acore::StringFormat("    In combat: {}", combat));
    lines.push_back(Acore::StringFormat("    In BG: {}", inBg));
    lines.push_back(Acore::StringFormat("    In Rest: {}", rest));
    lines.push_back(Acore::StringFormat("    Dead: {}", dead));

    lines.push_back("Bots rpg status:");
    lines.push_back(Acore::StringFormat(
        "    Idle: {}, DoRest: {}, GoGrind: {}, "
        "GoInnOrVillage: {}, DoGrindNear: {}, DoWanderNpc: {}, DoQuest: {}, GoTravelFlight: {}, "
        "GoOutdoorPvp: {}, DoGather: {}, GoCity: {}, GoFish: {}, GuildMeeting: {}, "
        "GuildOrder: {}, GoExplore: {}",
        rpgStatusCount[RPG_IDLE], rpgStatusCount[RPG_DO_REST], rpgStatusCount[RPG_GO_GRIND],
        rpgStatusCount[RPG_GO_INN_OR_VILLAGE], rpgStatusCount[RPG_DO_GRIND_NEAR], rpgStatusCount[RPG_DO_WANDER_NPC],
        rpgStatusCount[RPG_DO_QUEST], rpgStatusCount[RPG_GO_TRAVEL_FLIGHT], rpgStatusCount[RPG_GO_OUTDOOR_PVP],
        rpgStatusCount[RPG_DO_GATHER], rpgStatusCount[RPG_GO_CITY], rpgStatusCount[RPG_GO_FISH],
        rpgStatusCount[RPG_GUILD_MEETING], rpgStatusCount[RPG_GUILD_ORDER], rpgStatusCount[RPG_GO_EXPLORE]));

    AddQuestTotals(lines, rpgStasticTotal);

    lines.push_back("Bots engine:");
    lines.push_back(
        Acore::StringFormat("    Non-combat: {}, Combat: {}, Dead: {}", engine_noncombat, engine_combat, engine_dead));

    AddProblems(lines, problems, handler != nullptr);
    lines.push_back("Travel nodes:");
    for (std::string const& line : sTravelNodeMap.GetStats())
    {
        lines.push_back("    " + line);
    }

    PrintLines(handler, lines);
    if (!handler || !handler->GetSession())
    {
        for (std::string const& line : sBotEventCounter.GetTable(/*isForChat*/ false))
        {
            LOG_INFO("playerbots", "{}", line);
        }

        return;
    }

    for (std::string const& line : sBotEventCounter.GetTable(/*isForChat*/ true))
    {
        handler->SendSysMessage(line);
    }
}

NewRpgStatistic RandomPlayerbotMgr::CollectQuestStats()
{
    // Merge each bot's pending statistics on top of the last aggregation, so the report is fresh
    // even when PrintStats has not run yet.
    NewRpgStatistic total = rpgStasticTotal;
    for (PlayerBotMap::iterator i = playerBots.begin(); i != playerBots.end(); ++i)
    {
        PlayerbotAI* botAI = GET_PLAYERBOT_AI(i->second);
        if (!botAI)
        {
            continue;
        }

        total += botAI->rpgStatistic;
    }
    return total;
}

void RandomPlayerbotMgr::AddQuestTotals(std::vector<std::string>& lines, NewRpgStatistic const& stats)
{
    lines.push_back("Bots total quests:");
    lines.push_back(Acore::StringFormat("    Accepted: {}, Completed: {}, Rewarded: {}, Dropped: {}, Abandoned: {}",
                                        stats.questAccepted, stats.questCompleted, stats.questRewarded,
                                        stats.questDropped, stats.questAbandoned));

    if (stats.questAccepted > 0)
    {
        lines.push_back(Acore::StringFormat(
            "    Completed: {:.2f}%, Rewarded: "
            "{:.2f}%, Dropped: {:.2f}%, Abandoned: {:.2f}%",
            stats.questCompleted * 100.0f / stats.questAccepted, stats.questRewarded * 100.0f / stats.questAccepted,
            stats.questDropped * 100.0f / stats.questAccepted, stats.questAbandoned * 100.0f / stats.questAccepted));
    }
}

void RandomPlayerbotMgr::PrintQuestStats()
{
    LOG_INFO("playerbots", "=== QUEST STATISTICS REPORT ===");
    NewRpgStatistic const total = CollectQuestStats();
    std::vector<std::string> totals;
    AddQuestTotals(totals, total);
    for (std::string const& line : totals)
    {
        LOG_INFO("playerbots", "{}", line);
    }

    LOG_INFO("playerbots", "");

    if (!sPlayerbotAIConfig.CollectDetailedQuestStats)
    {
        LOG_INFO("playerbots", "Detailed quest stats are disabled. Set Playerbots.CollectDetailedQuestStats = 1.");
        return;
    }

    constexpr size_t dropReasonCount = static_cast<size_t>(QuestDropReason::Count);
    constexpr size_t abandonReasonCount = static_cast<size_t>(QuestAbandonReason::Count);
    std::array<uint32, dropReasonCount> dropTotals{};
    std::array<uint32, abandonReasonCount> abandonTotals{};
    for (auto const& [questId, counters] : total.byQuest)
    {
        for (size_t i = 0; i < dropReasonCount; ++i)
        {
            dropTotals[i] += counters.dropped[i];
        }
        for (size_t i = 0; i < abandonReasonCount; ++i)
        {
            abandonTotals[i] += counters.abandoned[i];
        }
    }

    uint32 dropTotal = 0;
    for (uint32 count : dropTotals)
    {
        dropTotal += count;
    }
    if (dropTotal)
    {
        LOG_INFO("playerbots", "Quest drop reasons:");
        for (size_t i = 0; i < dropReasonCount; ++i)
        {
            if (dropTotals[i])
            {
                LOG_INFO("playerbots", "    {}: {}", QuestDropReasonName(static_cast<QuestDropReason>(i)),
                         dropTotals[i]);
            }
        }
        LOG_INFO("playerbots", "");
    }

    uint32 abandonTotal = 0;
    for (uint32 count : abandonTotals)
    {
        abandonTotal += count;
    }
    if (abandonTotal)
    {
        LOG_INFO("playerbots", "Quest abandon reasons:");
        for (size_t i = 0; i < abandonReasonCount; ++i)
        {
            if (abandonTotals[i])
            {
                LOG_INFO("playerbots", "    {}: {}", QuestAbandonReasonName(static_cast<QuestAbandonReason>(i)),
                         abandonTotals[i]);
            }
        }
        LOG_INFO("playerbots", "");
    }

    struct ProblemQuest
    {
        uint32 questId{0};
        uint32 problems{0};
        std::string reasons;
    };

    std::vector<ProblemQuest> problems;
    problems.reserve(total.byQuest.size());
    for (auto const& [questId, counters] : total.byQuest)
    {
        uint32 problemCount = 0;
        std::string reasons;
        for (size_t i = 0; i < dropReasonCount; ++i)
        {
            if (!counters.dropped[i])
            {
                continue;
            }
            problemCount += counters.dropped[i];
            if (!reasons.empty())
            {
                reasons += ", ";
            }
            reasons += std::string(QuestDropReasonName(static_cast<QuestDropReason>(i))) + " x" +
                       std::to_string(counters.dropped[i]);
        }
        for (size_t i = 0; i < abandonReasonCount; ++i)
        {
            if (!counters.abandoned[i])
            {
                continue;
            }
            problemCount += counters.abandoned[i];
            if (!reasons.empty())
            {
                reasons += ", ";
            }
            reasons += std::string(QuestAbandonReasonName(static_cast<QuestAbandonReason>(i))) + " x" +
                       std::to_string(counters.abandoned[i]);
        }

        if (problemCount)
        {
            problems.push_back({questId, problemCount, std::move(reasons)});
        }
    }

    if (!problems.empty())
    {
        std::sort(problems.begin(), problems.end(),
                  [](ProblemQuest const& a, ProblemQuest const& b) { return a.problems > b.problems; });

        LOG_INFO("playerbots", "Top quest problems (dropped + abandoned):");
        for (size_t i = 0; i < problems.size() && i < 10; ++i)
        {
            Quest const* quest = sObjectMgr->GetQuestTemplate(problems[i].questId);
            LOG_INFO("playerbots", "    [{}] {} x{} ({})", problems[i].questId,
                     quest ? quest->GetTitle() : "Unknown Quest", problems[i].problems, problems[i].reasons);
        }
    }

    LOG_INFO("playerbots", "=== END QUEST STATISTICS REPORT ===");
}

void RandomPlayerbotMgr::ExportQuestStatsToJson()
{
    if (!sPlayerbotAIConfig.CollectDetailedQuestStats)
    {
        LOG_ERROR("playerbots", "Detailed quest stats are disabled. Set Playerbots.CollectDetailedQuestStats = 1.");
        return;
    }

    NewRpgStatistic const total = CollectQuestStats();

    auto dropName = [](size_t i) { return QuestDropReasonName(static_cast<QuestDropReason>(i)); };
    auto abandonName = [](size_t i) { return QuestAbandonReasonName(static_cast<QuestAbandonReason>(i)); };

    auto reasonsToJson = [](auto const& counts, auto nameFor)
    {
        std::ostringstream out;
        out << "{";
        bool first = true;
        for (size_t i = 0; i < counts.size(); ++i)
        {
            if (!counts[i])
            {
                continue;
            }
            if (!first)
            {
                out << ", ";
            }
            out << "\"" << JsonEscape(nameFor(i)) << "\": " << counts[i];
            first = false;
        }
        out << "}";
        return out.str();
    };

    struct QuestRow
    {
        uint32 questId{0};
        QuestCounters counters;
        uint32 Total() const
        {
            uint32 count = counters.accepted + counters.completed + counters.rewarded;
            for (uint32 value : counters.dropped)
            {
                count += value;
            }
            for (uint32 value : counters.abandoned)
            {
                count += value;
            }
            return count;
        }
    };

    std::vector<QuestRow> rows;
    rows.reserve(total.byQuest.size());
    for (auto const& [questId, counters] : total.byQuest)
    {
        rows.push_back({questId, counters});
    }

    std::sort(rows.begin(), rows.end(), [](QuestRow const& a, QuestRow const& b) { return a.Total() > b.Total(); });

    constexpr size_t dropReasonCount = static_cast<size_t>(QuestDropReason::Count);
    constexpr size_t abandonReasonCount = static_cast<size_t>(QuestAbandonReason::Count);
    std::array<uint32, dropReasonCount> dropTotals{};
    std::array<uint32, abandonReasonCount> abandonTotals{};
    for (QuestRow const& row : rows)
    {
        for (size_t i = 0; i < dropReasonCount; ++i)
        {
            dropTotals[i] += row.counters.dropped[i];
        }
        for (size_t i = 0; i < abandonReasonCount; ++i)
        {
            abandonTotals[i] += row.counters.abandoned[i];
        }
    }

    char stamp[32] = "";
    std::time_t const now = std::time(nullptr);
    if (std::tm const* utc = std::gmtime(&now))
    {
        std::strftime(stamp, sizeof(stamp), "%Y-%m-%dT%H:%M:%SZ", utc);
    }

    std::ostringstream out;
    out << "{\n";
    out << "  \"generatedAt\": " << static_cast<uint64>(now) << ",\n";
    out << "  \"generatedAtUtc\": \"" << stamp << "\",\n";
    out << "  \"totals\": {\n";
    out << "    \"accepted\": " << total.questAccepted << ",\n";
    out << "    \"completed\": " << total.questCompleted << ",\n";
    out << "    \"rewarded\": " << total.questRewarded << ",\n";
    out << "    \"dropped\": " << total.questDropped << ",\n";
    out << "    \"abandoned\": " << total.questAbandoned << "\n";
    out << "  },\n";
    out << "  \"dropReasons\": " << reasonsToJson(dropTotals, dropName) << ",\n";
    out << "  \"abandonReasons\": " << reasonsToJson(abandonTotals, abandonName) << ",\n";
    out << "  \"quests\": [\n";

    for (size_t i = 0; i < rows.size(); ++i)
    {
        QuestRow const& row = rows[i];
        Quest const* quest = sObjectMgr->GetQuestTemplate(row.questId);
        uint32 dropped = 0;
        uint32 abandoned = 0;
        for (uint32 value : row.counters.dropped)
        {
            dropped += value;
        }
        for (uint32 value : row.counters.abandoned)
        {
            abandoned += value;
        }

        out << "    {\n";
        out << "      \"id\": " << row.questId << ",\n";
        out << "      \"name\": \"" << JsonEscape(quest ? quest->GetTitle() : "Unknown Quest") << "\",\n";
        out << "      \"accepted\": " << row.counters.accepted << ",\n";
        out << "      \"completed\": " << row.counters.completed << ",\n";
        out << "      \"rewarded\": " << row.counters.rewarded << ",\n";
        out << "      \"dropped\": " << dropped << ",\n";
        out << "      \"abandoned\": " << abandoned << ",\n";
        out << "      \"dropReasons\": " << reasonsToJson(row.counters.dropped, dropName) << ",\n";
        out << "      \"abandonReasons\": " << reasonsToJson(row.counters.abandoned, abandonName) << "\n";
        out << "    }" << (i + 1 < rows.size() ? "," : "") << "\n";
    }

    out << "  ]\n";
    out << "}\n";

    WriteJsonFile(LogsJsonPath("playerbots_quest_stats.json"), out.str(), "Quest stats");
}
