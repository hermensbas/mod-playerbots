/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "PlayerbotAIConfig.h"
#include "AhBot.h"
#include "BisListMgr.h"
#include "Config.h"
#include "DBCStores.h"
#include "NewRpgInfo.h"
#include "PlayerbotFactory.h"
#include "PlayerbotGuildMgr.h"
#include "Playerbots.h"
#include "RaceMgr.h"
#include "RandomItemMgr.h"
#include "RandomPlayerbotFactory.h"
#include "RandomPlayerbotMgr.h"
#include "TravelMgr.h"
#include "WorldConfig.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <iterator>
#include <sstream>
#include <tuple>
#include <utility>

/// Reads a list of numbers with commas into a list.
template <class T>
void LoadList(std::string const value, T& list)
{
    list.clear();
    std::vector<std::string> ids = split(value, ',');
    for (std::vector<std::string>::iterator i = ids.begin(); i != ids.end(); i++)
    {
        uint32 id = atoi((*i).c_str());
        // if (!id)
        //     continue;
        list.push_back(id);
    }
}

/// Reads a list of numbers with commas into a set.
template <class T>
void LoadSet(std::string const value, T& set)
{
    set.clear();
    std::vector<std::string> ids = split(value, ',');
    for (std::vector<std::string>::iterator i = ids.begin(); i != ids.end(); i++)
    {
        uint32 id = atoi((*i).c_str());
        // if (!id)
        //     continue;
        set.insert(id);
    }
}

/// Reads a list of texts with commas. Empty ones are left out.
template <class T>
void LoadListString(std::string const value, T& list)
{
    list.clear();
    std::vector<std::string> strings = split(value, ',');
    for (std::vector<std::string>::iterator i = strings.begin(); i != strings.end(); i++)
    {
        std::string const string = *i;
        if (string.empty())
        {
            continue;
        }

        list.push_back(string);
    }
}

// How many of 100 bots get each build, as in playerbots.conf.dist (Playerbots.RandomClassSpecProb).
constexpr uint32 CLASS_SPEC_PROBS[MAX_CLASSES][7] = {
    {},
    {17, 34, 34, 15, 0, 0, 0},  // Warrior
    {25, 34, 26, 7, 0, 8, 0},   // Paladin
    {28, 28, 29, 3, 9, 3, 0},   // Hunter
    {34, 51, 0, 5, 0, 10, 0},   // Rogue
    {34, 30, 21, 8, 0, 7, 0},   // Priest
    {25, 34, 26, 0, 0, 6, 9},   // Death knight
    {28, 29, 28, 5, 4, 6, 0},   // Shaman
    {26, 25, 34, 0, 3, 2, 10},  // Mage
    {28, 29, 28, 6, 3, 6, 0},   // Warlock
    {},
    {17, 21, 30, 17, 4, 5, 6},  // Druid
};

/// Parses a comma-separated, whitespace-tolerant bot name list (Playerbots.LevelBrackets.ExcludeNames) into out.
static void ParseLevelMgrExcludeNames(std::string const& csv, std::vector<std::string>& out)
{
    out.clear();
    std::istringstream f(csv);
    std::string s;
    while (getline(f, s, ','))
    {
        s.erase(std::remove_if(s.begin(), s.end(), [](unsigned char c) { return std::isspace(c); }), s.end());
        if (!s.empty())
        {
            out.push_back(s);
        }
    }
}

/// "id:yards,id:yards". Without yards: 80.
static void LoadNoFlyZones(std::string const& value, std::map<uint32, float>& zones)
{
    constexpr float DEFAULT_RANGE = 80.0f;
    zones.clear();
    for (std::string const& zone : split(value, ','))
    {
        std::size_t const colon = zone.find(':');
        if (uint32 const id = atoi(zone.c_str()))
        {
            zones[id] = colon == std::string::npos ? DEFAULT_RANGE : float(atof(zone.c_str() + colon + 1));
        }
    }
}

/// urand stops the server when the minimum is above the maximum.
static void OrderRange(uint32& min, uint32& max, char const* name)
{
    if (min <= max)
    {
        return;
    }

    LOG_ERROR("server.loading", "Playerbots: the minimum of {} ({}) is higher than the maximum ({}). Swapping them.",
              name, min, max);
    std::swap(min, max);
}

/// What the names of the accounts of the bots begin with. Without that, each account with only a number as its name
/// would be a bot, also that of a player.
static std::string ReadAccountPrefix()
{
    constexpr char const* DEFAULT = "rndbot";
    std::string const prefix = sConfigMgr->GetOption<std::string>("Playerbots.RandomBotAccount.Prefix", DEFAULT);
    if (!prefix.empty())
    {
        return prefix;
    }

    LOG_ERROR("playerbots", "Playerbots.RandomBotAccount.Prefix is empty. It is {} now", DEFAULT);
    return DEFAULT;
}

/// Reads whether the module is on. After a reload there can be bots, and without the module nobody can log them out.
static void SwitchOnOrOff(bool& isOn, bool& wasOn)
{
    bool const wanted = sConfigMgr->GetOption<bool>("Playerbots.Enabled", true);
    if (isOn && !wanted)
    {
        sRandomPlayerbotMgr.LogoutEveryBot();
    }

    isOn = wanted;
    wasOn |= isOn;
}

namespace
{
constexpr int32 MIN_PATH_SEARCH_NODES = 128;
constexpr int32 MAX_PATH_SEARCH_NODES = 65535;  // dtNavMeshQuery::init takes no more
constexpr int32 PATH_SEARCH_YARDS = 592;        // as in cmangos
constexpr int32 MIN_PATH_SEARCH_YARDS = 296;    // as in the core
constexpr int32 MAX_PATH_SEARCH_YARDS = 1184;
constexpr int32 PATH_SEARCHES = 40;  // as in cmangos
constexpr int32 MAX_PATH_SEARCHES = 200;

/// Reads a number that must be between two others. When it is not, the log gets an error and the default counts.
template <class T>
T ReadBetween(std::string const& name, T defaultValue, T lowest, T highest)
{
    T const value = sConfigMgr->GetOption<T>(name, defaultValue);
    if (value >= lowest && value <= highest)
    {
        return value;
    }

    LOG_ERROR("server.loading", "{} = {} is not between {} and {}, {} is used", name, value, lowest, highest,
              defaultValue);
    return defaultValue;
}

/// Reads the limits of the search of a bot. `group`: the begin of their names. Without `hasLastTry` there is none.
PathSearchLimits ReadPathSearch(std::string const& group, int32 defaultNodes, bool hasLastTry = true)
{
    constexpr int32 LAST_TRY_NODES = 8192;
    PathSearchLimits limits;
    limits.MaxNodes = ReadBetween(group + "MaxNodes", defaultNodes, MIN_PATH_SEARCH_NODES, MAX_PATH_SEARCH_NODES);
    limits.MaxYards = ReadBetween(group + "MaxYards", PATH_SEARCH_YARDS, MIN_PATH_SEARCH_YARDS, MAX_PATH_SEARCH_YARDS);
    limits.MaxSearches = ReadBetween(group + "MaxSearches", PATH_SEARCHES, 1, MAX_PATH_SEARCHES);
    if (!hasLastTry)
    {
        return limits;
    }

    std::string const lastTry = group + "LastTryMaxNodes";
    limits.LastTryMaxNodes = sConfigMgr->GetOption<int32>(lastTry, LAST_TRY_NODES);
    if (limits.LastTryMaxNodes &&
        (limits.LastTryMaxNodes < limits.MaxNodes || limits.LastTryMaxNodes > MAX_PATH_SEARCH_NODES))
    {
        int32 const nodes = std::max(limits.MaxNodes, LAST_TRY_NODES);
        LOG_ERROR("server.loading", "{} = {} is not 0 and not between {} and {}, {} is used", lastTry,
                  limits.LastTryMaxNodes, limits.MaxNodes, MAX_PATH_SEARCH_NODES, nodes);
        limits.LastTryMaxNodes = nodes;
    }

    return limits;
}
}  // namespace

void PlayerbotAIConfig::LoadPathSearch()
{
    constexpr int32 NODES = 1024;  // as in the core and cmangos
    // Unlike cmangos. The bots of a player do not use travel nodes there, and do not make the last try. So their first
    // search must find the way, and each number is the one above which hardly more ways are found.
    constexpr int32 NODES_IN_DUNGEON = 3072;
    constexpr int32 NODES_IN_RAID = 4096;
    constexpr int32 NODES_IN_BATTLEGROUND = 2048;
    PathSearchWorld = ReadPathSearch("Playerbots.BotPathGenerator.Search.World.", NODES);
    PathSearchDungeon = ReadPathSearch("Playerbots.BotPathGenerator.Search.Dungeon.", NODES_IN_DUNGEON);
    PathSearchRaid = ReadPathSearch("Playerbots.BotPathGenerator.Search.Raid.", NODES_IN_RAID);
    PathSearchBattleground =
        ReadPathSearch("Playerbots.BotPathGenerator.Search.Battleground.", NODES_IN_BATTLEGROUND, /*hasLastTry*/ false);

    PathSearchTravelNodeMaxNodes = ReadBetween("Playerbots.BotPathGenerator.Search.TravelNode.MaxNodes", NODES,
                                               MIN_PATH_SEARCH_NODES, MAX_PATH_SEARCH_NODES);
    PathSearchTravelNodeMaxYards = ReadBetween("Playerbots.BotPathGenerator.Search.TravelNode.MaxYards",
                                               PATH_SEARCH_YARDS, MIN_PATH_SEARCH_YARDS, MAX_PATH_SEARCH_YARDS);
    PathSearchTravelNodeMaxSearches =
        ReadBetween("Playerbots.BotPathGenerator.Search.TravelNode.MaxSearches", PATH_SEARCHES, 1, MAX_PATH_SEARCHES);

    constexpr int32 TRAVEL_NODE_DISTANCE = 2000;       // as in cmangos
    constexpr int32 MAX_TRAVEL_NODE_DISTANCE = 50000;  // wider than any map
    PathSearchTravelNodeMaxDistance = ReadBetween("Playerbots.TravelNodePathGenerator.Search.MaxDistance",
                                                  TRAVEL_NODE_DISTANCE, 0, MAX_TRAVEL_NODE_DISTANCE);

    // Detour takes no price below 1, and steep ground costs 40 (TravelNodeTerrain).
    auto const readPrice = [](std::string const& name, float defaultPrice)
    { return ReadBetween("Playerbots.TravelNodePathGenerator.Search.Price." + name, defaultPrice, 1.0f, 40.0f); };
    PathSearchTravelNodePrices = {.Ground = readPrice("Ground", 2.0f),
                                  .RoadWithEnemies = readPrice("RoadWithEnemies", 1.5f),
                                  .Enemies = readPrice("Enemies", 7.0f),
                                  .Water = readPrice("Water", 12.0f)};
}

PathSearchLimits const& PlayerbotAIConfig::GetPathSearch(uint32 mapId) const
{
    MapEntry const* map = sMapStore.LookupEntry(mapId);
    if (!map || !map->Instanceable())
    {
        return PathSearchWorld;
    }

    return map->IsRaid() ? PathSearchRaid : map->IsDungeon() ? PathSearchDungeon : PathSearchBattleground;
}

bool PlayerbotAIConfig::Initialize()
{
    LOG_INFO("server.loading",
             "Initializing mod-playerbots, based on AI Playerbots by ike3 and the original Playerbots by blueboy");

    SwitchOnOrOff(Enabled, wasOn);
    if (!Enabled)
    {
        LOG_INFO("server.loading", "Playerbots Module is disabled in playerbots.conf");
        return false;
    }

    GlobalCoolDown = sConfigMgr->GetOption<int32>("Playerbots.GlobalCooldown", 500);
    MaxWaitForMove = sConfigMgr->GetOption<int32>("Playerbots.MaxWaitForMove", 5000);
    ExpireActionTime = sConfigMgr->GetOption<int32>("Playerbots.ExpireActionTime", 5000);
    DispelAuraDuration = sConfigMgr->GetOption<int32>("Playerbots.DispelAuraDuration", 700);
    ReactDelay = sConfigMgr->GetOption<int32>("Playerbots.ReactDelay", 100);
    ReactDelayWhenBotInInstance = sConfigMgr->GetOption<uint32>("Playerbots.ReactDelay.WhenBotInInstance", 100);
    ReactDelayWhenBotInCombat = sConfigMgr->GetOption<uint32>("Playerbots.ReactDelay.WhenBotInCombat", 250);
    ReactDelayWhenBotActive = sConfigMgr->GetOption<uint32>("Playerbots.ReactDelay.WhenBotActive", 1000);
    ReactDelayWhenBotInactive = sConfigMgr->GetOption<uint32>("Playerbots.ReactDelay.WhenBotInactive", 3000);
    RepeatDelay = sConfigMgr->GetOption<int32>("Playerbots.RepeatDelay", 3000);
    ErrorDelay = sConfigMgr->GetOption<int32>("Playerbots.ErrorDelay", 100);
    SitDelay = sConfigMgr->GetOption<int32>("Playerbots.SitDelay", 10000);
    ReturnDelay = sConfigMgr->GetOption<int32>("Playerbots.ReturnDelay", 2000);
    LootDelay = sConfigMgr->GetOption<int32>("Playerbots.LootDelay", 1000);
    DisabledWithoutRealPlayerLoginDelay =
        sConfigMgr->GetOption<int32>("Playerbots.DisabledWithoutRealPlayer.LoginDelay", 30);
    DisabledWithoutRealPlayerLogoutDelay =
        sConfigMgr->GetOption<int32>("Playerbots.DisabledWithoutRealPlayer.LogoutDelay", 300);

    SightDistance = sConfigMgr->GetOption<float>("Playerbots.SightDistance", 75.0f);
    LootDistance = sConfigMgr->GetOption<float>("Playerbots.LootDistance", 25.0f);
    GroupMemberLootDistance = sConfigMgr->GetOption<float>("Playerbots.GroupMemberLootDistance", 15.0f);
    GroupMemberLootDistanceWithActiveMaster =
        sConfigMgr->GetOption<float>("Playerbots.GroupMemberLootDistanceWithActiveMaster", 10.0f);
    FleeDistance = sConfigMgr->GetOption<float>("Playerbots.FleeDistance", 8.0f);
    AggroDistance = sConfigMgr->GetOption<float>("Playerbots.AggroDistance", 22.0f);
    TransportTeleportType = sConfigMgr->GetOption<uint32>("Playerbots.TransportTeleportType", 1);
    FollowDistance = sConfigMgr->GetOption<float>("Playerbots.FollowDistance", 1.5f);
    WanderMinDistance = sConfigMgr->GetOption<float>("Playerbots.WanderMinDistance", 5.0f);
    UseWanderAsDefaultFollowStrategy = sConfigMgr->GetOption<bool>("Playerbots.UseWanderAsDefaultFollowStrategy", true);
    EatDrinkMinDistance = sConfigMgr->GetOption<float>("Playerbots.EatDrinkMinDistance", 5.0f);
    RaidFollowDistance = sConfigMgr->GetOption<float>("Playerbots.RaidFollowDistance", 5.0f);
    ProximityDistance = sConfigMgr->GetOption<float>("Playerbots.ProximityDistance", 20.0f);
    WalkDistance = sConfigMgr->GetOption<float>("Playerbots.WalkDistance", 5.0f);
    WhisperDistance = sConfigMgr->GetOption<float>("Playerbots.WhisperDistance", 6000.0f);
    EnemyPlayerSearchDistance = sConfigMgr->GetOption<float>("Playerbots.EnemyPlayerSearchDistance", 75.0f);
    // Free-move leash (port of cmangos free-move-range): the radius a bot
    // may range from its anchor (itself when solo/wandering, its master
    // when following) to SELECT a grind/attack target. Stops a bot striking
    // out past nearer mobs toward a distant one or a far camp. 0 disables.
    WanderMaxDistance = sConfigMgr->GetOption<float>("Playerbots.WanderMaxDistance", 50.0f);

    CriticalHealth = sConfigMgr->GetOption<int32>("Playerbots.CriticalHealth", 25);
    LowHealth = sConfigMgr->GetOption<int32>("Playerbots.LowHealth", 45);
    MediumHealth = sConfigMgr->GetOption<int32>("Playerbots.MediumHealth", 65);
    AlmostFullHealth = sConfigMgr->GetOption<int32>("Playerbots.AlmostFullHealth", 85);
    LowMana = sConfigMgr->GetOption<int32>("Playerbots.LowMana", 15);
    MediumMana = sConfigMgr->GetOption<int32>("Playerbots.MediumMana", 40);
    HighMana = sConfigMgr->GetOption<int32>("Playerbots.HighMana", 65);
    AutoSaveMana = sConfigMgr->GetOption<bool>("Playerbots.AutoSaveMana", true);
    SaveManaThreshold = sConfigMgr->GetOption<int32>("Playerbots.SaveManaThreshold", 60);
    switch (sConfigMgr->GetOption<uint32>("Playerbots.AutoGreaterBlessings", 2))
    {
        case 0:
            AutoGreaterBlessings = AutoPartyBuffMode::DISABLED;
            break;
        case 2:
            AutoGreaterBlessings = AutoPartyBuffMode::GROUP_OR_RAID;
            break;
        case 1:
        default:
            AutoGreaterBlessings = AutoPartyBuffMode::RAID_ONLY;
            break;
    }
    BlessingRefreshThresholdSeconds = sConfigMgr->GetOption<uint32>("Playerbots.BlessingRefreshThresholdSeconds", 60);
    switch (sConfigMgr->GetOption<uint32>("Playerbots.AutoPartyBuffs", 2))
    {
        case 0:
            AutoPartyBuffs = AutoPartyBuffMode::DISABLED;
            break;
        case 1:
            AutoPartyBuffs = AutoPartyBuffMode::RAID_ONLY;
            break;
        case 2:
        default:
            AutoPartyBuffs = AutoPartyBuffMode::GROUP_OR_RAID;
            break;
    }
    TellWhenMissingBuffReagents = sConfigMgr->GetOption<bool>("Playerbots.TellWhenMissingBuffReagents", true);
    MissingBuffReagentMessageCooldown =
        sConfigMgr->GetOption<uint32>("Playerbots.MissingBuffReagentMessageCooldown", 300);
    ForceRebuffOnReadyCheck = sConfigMgr->GetOption<bool>("Playerbots.ForceRebuff.OnReadyCheck", false);
    ForceRebuffMarginSecs = std::min(sConfigMgr->GetOption<uint32>("Playerbots.ForceRebuff.MarginSecs", 60), 3600u);
    AutoAvoidAoe = sConfigMgr->GetOption<bool>("Playerbots.AutoAvoidAoe", true);
    MaxAoeAvoidRadius = sConfigMgr->GetOption<float>("Playerbots.MaxAoeAvoidRadius", 15.0f);
    LoadSet<std::set<uint32>>(
        sConfigMgr->GetOption<std::string>("Playerbots.AoeAvoidSpellWhitelist", "50759,57491,13810,29946"),
        AoeAvoidSpellWhitelist);
    TellWhenAvoidAoe = sConfigMgr->GetOption<bool>("Playerbots.TellWhenAvoidAoe", false);
    AvoidRingSpells = sConfigMgr->GetOption<bool>("Playerbots.AvoidRingSpells", true);

    RandomGearLoweringChance = sConfigMgr->GetOption<float>("Playerbots.RandomGear.LoweringChance", 0.0f);
    RandomGearQualityLimit = sConfigMgr->GetOption<int32>("Playerbots.RandomGear.QualityLimit", 3);
    RandomGearScoreLimit = sConfigMgr->GetOption<int32>("Playerbots.RandomGear.ScoreLimit", 0);
    RandomGearTabardChance = sConfigMgr->GetOption<float>("Playerbots.RandomGear.TabardChance", 0.0f);
    RandomGearTabardReplaceGuild = sConfigMgr->GetOption<bool>("Playerbots.RandomGear.TabardReplaceGuild", false);
    PreferClassArmorType = sConfigMgr->GetOption<bool>("Playerbots.PreferClassArmorType", false);
    PreferredSpecWeapons = sConfigMgr->GetOption<bool>("Playerbots.PreferredSpecWeapons", false);

    InitMinLevelChance = sConfigMgr->GetOption<float>("Playerbots.Init.MinLevel.Chance", 0.1f);
    InitMaxLevelChance = sConfigMgr->GetOption<float>("Playerbots.Init.MaxLevel.Chance", 0.1f);

    IterationsPerTick = sConfigMgr->GetOption<int32>("Playerbots.IterationsPerTick", 10);

    AllowAccountBots = sConfigMgr->GetOption<bool>("Playerbots.AllowAccountBots", true);
    AllowGuildBots = sConfigMgr->GetOption<bool>("Playerbots.AllowGuildBots", true);
    AllowTrustedAccountBots = sConfigMgr->GetOption<bool>("Playerbots.AllowTrustedAccountBots", true);
    DisabledWithoutRealPlayer = sConfigMgr->GetOption<bool>("Playerbots.DisabledWithoutRealPlayer", false);
    RandomBotGuildForm = sConfigMgr->GetOption<bool>("Playerbots.RandomBotGuild.Form", false);
    RandomBotGuildNearby = sConfigMgr->GetOption<bool>("Playerbots.RandomBotGuild.Nearby", true);
    RandomBotInvitePlayer = sConfigMgr->GetOption<bool>("Playerbots.RandomBotInvitePlayer", false);
    InviteChat = sConfigMgr->GetOption<bool>("Playerbots.InviteChat", false);

    LoadList<std::vector<uint32>>(
        sConfigMgr->GetOption<std::string>("Playerbots.RandomBotQuestItems",
                                           "5175,5176,5177,5178,6948,11000,12382,13704,16309"),
        RandomBotQuestItems);
    LoadSet<std::set<uint32>>(sConfigMgr->GetOption<std::string>("Playerbots.AH.AlwaysAuctionItemIds", ""),
                              AlwaysAuctionItemIds);
    LoadSet<std::set<uint32>>(sConfigMgr->GetOption<std::string>("Playerbots.AH.OnlyVendorItemIds", ""),
                              OnlyVendorItemIds);
    LoadList<std::vector<uint32>>(sConfigMgr->GetOption<std::string>("Playerbots.RandomBotSpellIds", "54197"),
                                  RandomBotSpellIds);
    LoadList<std::vector<uint32>>(
        sConfigMgr->GetOption<std::string>("Playerbots.PvpProhibited.ZoneIds",
                                           "2255,656,2361,2362,2363,976,35,2268,3425,392,541,1446,3828,3712,3738,3565,"
                                           "3539,3623,4152,3988,4658,4284,4418,4436,4275,4323,4395,3703,4298,3951"),
        PvpProhibitedZoneIds);
    LoadList<std::vector<uint32>>(sConfigMgr->GetOption<std::string>(
                                      "Playerbots.PvpProhibited.AreaIds",
                                      "976,35,392,2268,4161,4010,4317,4312,3649,3887,3958,3724,4080,3938,3754,3786,"
                                      "3973,4085,4086,4087,4088,251"),
                                  PvpProhibitedAreaIds);
    LoadList<std::vector<uint32>>(sConfigMgr->GetOption<std::string>("Playerbots.RandomBotQuestIds",
                                                                     "3802,5505,6502,7761,7848,10277,10285,11492,"
                                                                     "13188,13189,24499,24511,24710,24712"),
                                  RandomBotQuestIds);

    LoadSet<std::set<uint32>>(
        sConfigMgr->GetOption<std::string>("Playerbots.DisallowedGameObjects",
                                           "2560,2656,2857,3658,3705,3706,3719,17155,19020,74448,75293,105579,123329,"
                                           "128308,128403,141596,160836,160845,165738,165739,175245,175970,176112,"
                                           "176213,176224,176325,176327,179490,179516,180523,181085"),
        DisallowedGameObjects);
    LoadNoFlyZones(sConfigMgr->GetOption<std::string>("Playerbots.NoFlyZone.Creatures", "23076:80"),
                   NoFlyZoneCreatures);
    LoadSet<std::set<uint32>>(
        sConfigMgr->GetOption<std::string>("Playerbots.AttunementQuests",
                                           "10279,10277,10282,10283,10284,10285,10296,"
                                           "10297,10298,11481,11482,11488,11490,11492,10901,10888,10445,10985"),
        AttunementQuests);

    LoadSet<std::set<uint32>>(
        sConfigMgr->GetOption<std::string>("Playerbots.UnobtainableItems", "12468,44869,44870,46978"),
        UnobtainableItems);

    BotAutologin = sConfigMgr->GetOption<bool>("Playerbots.BotAutologin", false);
    RandomBotAutologin = sConfigMgr->GetOption<bool>("Playerbots.RandomBotAutologin", true);
    MinRandomBots = sConfigMgr->GetOption<int32>("Playerbots.MinRandomBots", 3000);
    MaxRandomBots = sConfigMgr->GetOption<int32>("Playerbots.MaxRandomBots", 3000);
    OrderRange(MinRandomBots, MaxRandomBots, "RandomBots");
    RandomBotCountMode = sConfigMgr->GetOption<uint32>("Playerbots.RandomBotCount.Mode", 0);
    if (RandomBotCountMode > 2)
    {
        LOG_ERROR("server.loading", "Playerbots.RandomBotCount.Mode ({}) is not 0, 1 or 2. Using 0 (static).",
                  RandomBotCountMode);
        RandomBotCountMode = 0;
    }
    RandomBotUpdateInterval = sConfigMgr->GetOption<int32>("Playerbots.RandomBotUpdateInterval", 5);
    RandomBotCountChangeMinInterval =
        sConfigMgr->GetOption<int32>("Playerbots.RandomBotCount.ChangeMinInterval", 30 * MINUTE);
    RandomBotCountChangeMaxInterval =
        sConfigMgr->GetOption<int32>("Playerbots.RandomBotCount.ChangeMaxInterval", 2 * HOUR);
    OrderRange(RandomBotCountChangeMinInterval, RandomBotCountChangeMaxInterval, "RandomBotCount.ChangeInterval");
    RandomBotCountMinTime = std::min<uint32>(sConfigMgr->GetOption<uint32>("Playerbots.RandomBotCount.MinTime", 5), 23);
    RandomBotCountMaxTime =
        std::min<uint32>(sConfigMgr->GetOption<uint32>("Playerbots.RandomBotCount.MaxTime", 20), 23);
    MinRandomBotReviveTime = sConfigMgr->GetOption<int32>("Playerbots.MinRandomBotReviveTime", MINUTE);
    MaxRandomBotReviveTime = sConfigMgr->GetOption<int32>("Playerbots.MaxRandomBotReviveTime", 5 * MINUTE);
    MinRandomBotTeleportInterval = sConfigMgr->GetOption<int32>("Playerbots.MinRandomBotTeleportInterval", 30 * MINUTE);
    MaxRandomBotTeleportInterval = sConfigMgr->GetOption<int32>("Playerbots.MaxRandomBotTeleportInterval", 40 * MINUTE);
    OrderRange(MinRandomBotReviveTime, MaxRandomBotReviveTime, "RandomBotReviveTime");
    MinRandomBotReviveTime = std::max<uint32>(MinRandomBotReviveTime, 1);  // 0 seconds means for ever
    MaxRandomBotReviveTime = std::max<uint32>(MaxRandomBotReviveTime, 1);
    OrderRange(MinRandomBotTeleportInterval, MaxRandomBotTeleportInterval, "RandomBotTeleportInterval");
    RandomBotsPerInterval = sConfigMgr->GetOption<int32>("Playerbots.RandomBotsPerInterval", 0);
    RandomBotMaxLoginsPerSecond = sConfigMgr->GetOption<uint32>("Playerbots.RandomBotMaxLoginsPerSecond", 10);
    RandomBotPrintStatsInterval = sConfigMgr->GetOption<int32>("Playerbots.RandomBotPrintStatsInterval", 300);
    MinRandomBotsPriceChangeInterval =
        sConfigMgr->GetOption<int32>("Playerbots.MinRandomBotsPriceChangeInterval", 2 * HOUR);
    MaxRandomBotsPriceChangeInterval =
        sConfigMgr->GetOption<int32>("Playerbots.MaxRandomBotsPriceChangeInterval", 48 * HOUR);
    OrderRange(MinRandomBotsPriceChangeInterval, MaxRandomBotsPriceChangeInterval, "RandomBotsPriceChangeInterval");
    RandomBotJoinLfg = sConfigMgr->GetOption<bool>("Playerbots.RandomBotJoinLfg", true);
    RandomBotJoinLfgOutleveledExpansion =
        sConfigMgr->GetOption<bool>("Playerbots.RandomBotJoinLfg.OutleveledExpansion", true);

    RestrictHealerDPS = sConfigMgr->GetOption<bool>("Playerbots.HealerDPSMapRestriction", true);
    LoadList<std::vector<uint32>>(
        sConfigMgr->GetOption<std::string>("Playerbots.RestrictedHealerDPSMaps",
                                           "33,34,36,43,47,48,70,90,109,129,209,229,230,329,349,389,429,1001,1004,"
                                           "1007,269,540,542,543,545,546,547,552,553,554,555,556,557,558,560,585,574,"
                                           "575,576,578,595,599,600,601,602,604,608,619,632,650,658,668,409,469,509,"
                                           "531,532,534,544,548,550,564,565,580,249,533,603,615,616,624,631,649,724"),
        RestrictedHealerDPSMaps);

    //////////////////////////// ICC

    EnableICCBuffs = sConfigMgr->GetOption<bool>("Playerbots.EnableICCBuffs", true);

    //////////////////////////// Professions
    ClassMatchingProfessionChance =
        std::min<uint32>(100, sConfigMgr->GetOption<uint32>("Playerbots.ClassMatchingProfessionChance", 30));
    EnableFishingWithMaster = sConfigMgr->GetOption<bool>("Playerbots.EnableFishingWithMaster", true);
    //////////////////////////// CHAT
    EnableBroadcasts = sConfigMgr->GetOption<bool>("Playerbots.EnableBroadcasts", false);
    RandomBotTalk = sConfigMgr->GetOption<bool>("Playerbots.RandomBotTalk", false);
    DefaultFormation = sConfigMgr->GetOption<std::string>("Playerbots.DefaultFormation", "chaos");
    SyncAltLevelToMaster = sConfigMgr->GetOption<bool>("Playerbots.SyncAltLevelToMaster", false);
    RandomBotEmote = sConfigMgr->GetOption<bool>("Playerbots.RandomBotEmote", false);
    RandomBotSuggestDungeons = sConfigMgr->GetOption<bool>("Playerbots.RandomBotSuggestDungeons", false);
    RandomBotSayWithoutMaster = sConfigMgr->GetOption<bool>("Playerbots.RandomBotSayWithoutMaster", false);
    AnnounceConsumableUse = sConfigMgr->GetOption<bool>("Playerbots.AnnounceConsumableUse", true);

    // broadcastChanceMaxValue is used in urand(1, broadcastChanceMaxValue) for broadcasts,
    // lowering it will increase the chance, setting it to 0 will disable broadcasts
    // for internal use, not intended to be change by the user
    BroadcastChanceMaxValue = EnableBroadcasts ? 30000 : 0;

    // all broadcast chances should be in range 1-broadcastChanceMaxValue, value of 0 will disable this particular
    // broadcast setting value to max does not guarantee the broadcast, as there are some internal randoms as well
    BroadcastToGuildGlobalChance = sConfigMgr->GetOption<int32>("Playerbots.BroadcastTo.GuildGlobalChance", 30000);
    BroadcastToWorldGlobalChance = sConfigMgr->GetOption<int32>("Playerbots.BroadcastTo.WorldGlobalChance", 30000);
    BroadcastToGeneralGlobalChance = sConfigMgr->GetOption<int32>("Playerbots.BroadcastTo.GeneralGlobalChance", 30000);
    BroadcastToTradeGlobalChance = sConfigMgr->GetOption<int32>("Playerbots.BroadcastTo.TradeGlobalChance", 30000);
    BroadcastToLFGGlobalChance = sConfigMgr->GetOption<int32>("Playerbots.BroadcastTo.LFGGlobalChance", 30000);
    BroadcastToLocalDefenseGlobalChance =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastTo.LocalDefenseGlobalChance", 30000);
    BroadcastToWorldDefenseGlobalChance =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastTo.WorldDefenseGlobalChance", 30000);
    BroadcastToGuildRecruitmentGlobalChance =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastTo.GuildRecruitmentGlobalChance", 30000);
    BroadcastToSayGlobalChance = sConfigMgr->GetOption<int32>("Playerbots.BroadcastTo.SayGlobalChance", 30000);
    BroadcastToYellGlobalChance = sConfigMgr->GetOption<int32>("Playerbots.BroadcastTo.YellGlobalChance", 30000);

    BroadcastChanceLootingItemPoor = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.LootingItemPoor", 30);
    BroadcastChanceLootingItemNormal =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.LootingItemNormal", 150);
    BroadcastChanceLootingItemUncommon =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.LootingItemUncommon", 10000);
    BroadcastChanceLootingItemRare = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.LootingItemRare", 20000);
    BroadcastChanceLootingItemEpic = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.LootingItemEpic", 30000);
    BroadcastChanceLootingItemLegendary =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.LootingItemLegendary", 30000);
    BroadcastChanceLootingItemArtifact =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.LootingItemArtifact", 30000);

    BroadcastChanceQuestAccepted = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.QuestAccepted", 6000);
    BroadcastChanceQuestUpdateObjectiveCompleted =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.QuestUpdateObjectiveCompleted", 300);
    BroadcastChanceQuestUpdateObjectiveProgress =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.QuestUpdateObjectiveProgress", 300);
    BroadcastChanceQuestUpdateFailedTimer =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.QuestUpdateFailedTimer", 300);
    BroadcastChanceQuestUpdateComplete =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.QuestUpdateComplete", 1000);
    BroadcastChanceQuestTurnedIn = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.QuestTurnedIn", 10000);

    BroadcastChanceKillNormal = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.KillNormal", 30);
    BroadcastChanceKillElite = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.KillElite", 300);
    BroadcastChanceKillRareelite = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.KillRareelite", 3000);
    BroadcastChanceKillWorldboss = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.KillWorldboss", 20000);
    BroadcastChanceKillRare = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.KillRare", 10000);
    BroadcastChanceKillUnknown = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.KillUnknown", 100);
    BroadcastChanceKillPet = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.KillPet", 10);
    BroadcastChanceKillPlayer = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.KillPlayer", 30);

    BroadcastChanceLevelupGeneric = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.LevelupGeneric", 20000);
    BroadcastChanceLevelupTenX = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.LevelupTenX", 30000);
    BroadcastChanceLevelupMaxLevel = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.LevelupMaxLevel", 30000);

    BroadcastChanceSuggestInstance = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.SuggestInstance", 5000);
    BroadcastChanceSuggestQuest = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.SuggestQuest", 10000);
    BroadcastChanceSuggestGrindMaterials =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.SuggestGrindMaterials", 5000);
    BroadcastChanceSuggestGrindReputation =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.SuggestGrindReputation", 5000);
    BroadcastChanceSuggestSell = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.SuggestSell", 300);
    BroadcastChanceSuggestSomething =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.SuggestSomething", 30000);

    BroadcastChanceSuggestSomethingToxic =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.SuggestSomethingToxic", 0);

    BroadcastChanceSuggestToxicLinks = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.SuggestToxicLinks", 0);
    ToxicLinksPrefix = sConfigMgr->GetOption<std::string>("Playerbots.ToxicLinksPrefix", "gnomes");

    BroadcastChanceSuggestThunderfury =
        sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.SuggestThunderfury", 1);

    // does not depend on global chance
    BroadcastChanceGuildManagement = sConfigMgr->GetOption<int32>("Playerbots.BroadcastChance.GuildManagement", 30000);

    ToxicLinksRepliesChance = sConfigMgr->GetOption<int32>("Playerbots.ToxicLinksRepliesChance", 0);    // 0-100
    ThunderfuryRepliesChance = sConfigMgr->GetOption<int32>("Playerbots.ThunderfuryRepliesChance", 0);  // 0-100
    GuildRepliesRate = sConfigMgr->GetOption<int32>("Playerbots.GuildRepliesRate", 0);                  // 0-100
    Llm.Load();

    RandomBotJoinBG = sConfigMgr->GetOption<bool>("Playerbots.RandomBotJoinBG", true);
    RandomBotAutoJoinBG = sConfigMgr->GetOption<bool>("Playerbots.RandomBotAutoJoin.BG", false);

    RandomBotAutoJoinArenaBracket = sConfigMgr->GetOption<int32>("Playerbots.RandomBotAutoJoin.ArenaBracket", 14);

    RandomBotAutoJoinWSBrackets = sConfigMgr->GetOption<std::string>("Playerbots.RandomBotAutoJoin.WSBrackets", "7");
    RandomBotAutoJoinABBrackets = sConfigMgr->GetOption<std::string>("Playerbots.RandomBotAutoJoin.ABBrackets", "6");
    RandomBotAutoJoinAVBrackets = sConfigMgr->GetOption<std::string>("Playerbots.RandomBotAutoJoin.AVBrackets", "3");
    RandomBotAutoJoinEYBrackets = sConfigMgr->GetOption<std::string>("Playerbots.RandomBotAutoJoin.EYBrackets", "2");
    RandomBotAutoJoinICBrackets = sConfigMgr->GetOption<std::string>("Playerbots.RandomBotAutoJoin.ICBrackets", "1");

    RandomBotAutoJoinBGWSCount = sConfigMgr->GetOption<int32>("Playerbots.RandomBotAutoJoin.BGWSCount", 1);
    RandomBotAutoJoinBGABCount = sConfigMgr->GetOption<int32>("Playerbots.RandomBotAutoJoin.BGABCount", 1);
    RandomBotAutoJoinBGAVCount = sConfigMgr->GetOption<int32>("Playerbots.RandomBotAutoJoin.BGAVCount", 0);
    RandomBotAutoJoinBGEYCount = sConfigMgr->GetOption<int32>("Playerbots.RandomBotAutoJoin.BGEYCount", 1);
    RandomBotAutoJoinBGICCount = sConfigMgr->GetOption<int32>("Playerbots.RandomBotAutoJoin.BGICCount", 0);

    RandomBotAutoJoinBGRatedArena2v2Count =
        sConfigMgr->GetOption<int32>("Playerbots.RandomBotAutoJoin.BGRatedArena2v2Count", 0);
    RandomBotAutoJoinBGRatedArena3v3Count =
        sConfigMgr->GetOption<int32>("Playerbots.RandomBotAutoJoin.BGRatedArena3v3Count", 0);
    RandomBotAutoJoinBGRatedArena5v5Count =
        sConfigMgr->GetOption<int32>("Playerbots.RandomBotAutoJoin.BGRatedArena5v5Count", 0);
    LogInGroupOnly = sConfigMgr->GetOption<bool>("Playerbots.LogInGroupOnly", true);
    LogValuesPerTick = sConfigMgr->GetOption<bool>("Playerbots.LogValuesPerTick", false);
    RandomBotMinLevel = sConfigMgr->GetOption<int32>("Playerbots.RandomBotMinLevel", 1);
    RandomBotMaxLevel = sConfigMgr->GetOption<int32>("Playerbots.RandomBotMaxLevel", 80);
    OrderRange(RandomBotMinLevel, RandomBotMaxLevel, "RandomBotLevel");
    RandomBotMaxLevel = std::min(RandomBotMaxLevel, sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL));
    RandomBotMinLevel = std::min(RandomBotMinLevel, RandomBotMaxLevel);

    // Bracket defaults (below) derive from randomBotMaxLevel, so this must run after it is read.
    LoadRandomBotLevelConfig();

    OpenGoSpell = sConfigMgr->GetOption<int32>("Playerbots.OpenGoSpell", 6477);

    // Zones for NewRpgStrategy teleportation brackets
    std::vector<uint32> zoneIds = {// Classic WoW - Low-level zones
                                   1, 12, 14, 85, 141, 215, 3430, 3524,
                                   // Classic WoW - Mid-level zones
                                   17, 38, 40, 130, 148, 3433, 3525,
                                   // Classic WoW - High-level zones
                                   10, 11, 44, 267, 331, 400, 406,
                                   // Classic WoW - Higher-level zones
                                   3, 8, 15, 16, 33, 45, 47, 51, 357, 405, 440,
                                   // Classic WoW - Top-level zones
                                   4, 28, 46, 139, 361, 490, 618, 1377,
                                   // The Burning Crusade - Zones
                                   3483, 3518, 3519, 3520, 3521, 3522, 3523, 4080,
                                   // Wrath of the Lich King - Zones
                                   65, 66, 67, 210, 394, 495, 2817, 3537, 3711, 4197};

    ZoneBrackets.clear();
    for (uint32 zoneId : zoneIds)
    {
        std::string setting = "Playerbots.ZoneBracket." + std::to_string(zoneId);
        std::string value = sConfigMgr->GetOption<std::string>(setting, "");

        if (!value.empty())
        {
            size_t commaPos = value.find(',');
            if (commaPos != std::string::npos)
            {
                uint32 minLevel = atoi(value.substr(0, commaPos).c_str());
                uint32 maxLevel = atoi(value.substr(commaPos + 1).c_str());
                ZoneBrackets[zoneId] = std::make_pair(minLevel, maxLevel);
            }
        }
    }

    RandomChangeMultiplier = sConfigMgr->GetOption<float>("Playerbots.RandomChangeMultiplier", 1.0);

    RandomBotCombatStrategies = sConfigMgr->GetOption<std::string>("Playerbots.RandomBotCombatStrategies", "");
    RandomBotNonCombatStrategies = sConfigMgr->GetOption<std::string>("Playerbots.RandomBotNonCombatStrategies", "");
    CombatStrategies = sConfigMgr->GetOption<std::string>("Playerbots.CombatStrategies", "");
    NonCombatStrategies = sConfigMgr->GetOption<std::string>("Playerbots.NonCombatStrategies", "");
    ReactStrategies = sConfigMgr->GetOption<std::string>("Playerbots.ReactStrategies", "");
    RandomBotReactStrategies = sConfigMgr->GetOption<std::string>("Playerbots.RandomBotReactStrategies", "");
    ApplyInstanceStrategies = sConfigMgr->GetOption<bool>("Playerbots.ApplyInstanceStrategies", true);

    CommandPrefix = sConfigMgr->GetOption<std::string>("Playerbots.CommandPrefix", "");
    CommandSeparator = sConfigMgr->GetOption<std::string>("Playerbots.CommandSeparator", "\\\\");

    CommandServerPort = sConfigMgr->GetOption<int32>("Playerbots.CommandServerPort", 0);
    PerfMonEnabled = sConfigMgr->GetOption<bool>("Playerbots.PerfMonEnabled", false);

    LoadPathSearch();

    UseGroundMountAtMinLevel = sConfigMgr->GetOption<int32>("Playerbots.UseGroundMountAtMinLevel", 20);
    UseFastGroundMountAtMinLevel = sConfigMgr->GetOption<int32>("Playerbots.UseFastGroundMountAtMinLevel", 40);
    UseFlyMountAtMinLevel = sConfigMgr->GetOption<int32>("Playerbots.UseFlyMountAtMinLevel", 60);
    UseFastFlyMountAtMinLevel = sConfigMgr->GetOption<int32>("Playerbots.UseFastFlyMountAtMinLevel", 70);

    // stagger bot flightpath takeoff
    BotTaxiDelayMin = sConfigMgr->GetOption<uint32>("Playerbots.BotTaxi.DelayMinMs", 350);
    BotTaxiDelayMax = sConfigMgr->GetOption<uint32>("Playerbots.BotTaxi.DelayMaxMs", 5000);
    BotTaxiGapMs = sConfigMgr->GetOption<uint32>("Playerbots.BotTaxi.GapMs", 200);
    BotTaxiGapJitterMs = sConfigMgr->GetOption<uint32>("Playerbots.BotTaxi.GapJitterMs", 100);

    LOG_INFO("server.loading", "Loading TalentSpecs...");

    for (uint32 cls = 1; cls < MAX_CLASSES; ++cls)
    {
        if (cls == 10)
        {
            continue;
        }
        for (uint32 spec = 0; spec < MAX_SPECNO; ++spec)
        {
            std::ostringstream os;
            os << "Playerbots.PremadeSpecName." << cls << "." << spec;
            PremadeSpecName[cls][spec] = sConfigMgr->GetOption<std::string>(os.str().c_str(), "", false);
            os.str("");
            os.clear();
            os << "Playerbots.PremadeSpecGlyph." << cls << "." << spec;
            PremadeSpecGlyph[cls][spec] = sConfigMgr->GetOption<std::string>(os.str().c_str(), "", false);
            std::vector<std::string> splitSpecGlyph = split(PremadeSpecGlyph[cls][spec], ',');
            ParsedSpecGlyph[cls][spec].clear();
            for (std::string& split : splitSpecGlyph)
            {
                if (split.size() != 0)
                {
                    ParsedSpecGlyph[cls][spec].push_back(atoi(split.c_str()));
                }
            }
            for (uint32 level = 0; level < MAX_LEVEL; ++level)
            {
                std::ostringstream os;
                os << "Playerbots.PremadeSpecLink." << cls << "." << spec << "." << level;
                PremadeSpecLink[cls][spec][level] = sConfigMgr->GetOption<std::string>(os.str().c_str(), "", false);
                ParsedSpecLinkOrder[cls][spec][level] = ParseTempTalentsOrder(cls, PremadeSpecLink[cls][spec][level]);
            }
        }
        for (uint32 spec = 0; spec < 3; ++spec)
        {
            for (uint32 points = 0; points < 21; ++points)
            {
                std::ostringstream os;
                os << "Playerbots.PremadeHunterPetLink." << spec << "." << points;
                PremadeHunterPetLink[spec][points] = sConfigMgr->GetOption<std::string>(os.str().c_str(), "", false);
                ParsedHunterPetLinkOrder[spec][points] =
                    ParseTempPetTalentsOrder(spec, PremadeHunterPetLink[spec][points]);
            }
        }
        for (uint32 spec = 0; spec < MAX_SPECNO; ++spec)
        {
            std::string const number = Acore::StringFormat("{}.{}", cls, spec);
            uint32 const def = spec < std::size(CLASS_SPEC_PROBS[cls]) ? CLASS_SPEC_PROBS[cls][spec] : 0;
            RandomClassSpecProb[cls][spec] =
                sConfigMgr->GetOption<uint32>("Playerbots.RandomClassSpecProb." + number, def, false);
            uint32 const index =
                sConfigMgr->GetOption<uint32>("Playerbots.RandomClassSpecIndex." + number, spec, false);
            RandomClassSpecIndex[cls][spec] = index < MAX_SPECNO ? index : spec;
        }
    }

    constexpr int32 MAX_LEVELING_HEALERS = 40;  // the four classes that can heal are 44% of the bots
    LevelingHealers = sConfigMgr->GetOption<int32>("Playerbots.LevelingHealers", 10);
    if (LevelingHealers < -1 || LevelingHealers > MAX_LEVELING_HEALERS)
    {
        LOG_ERROR("server.loading", "Playerbots.LevelingHealers = {} is not between -1 and {}, 10 is used",
                  LevelingHealers, MAX_LEVELING_HEALERS);
        LevelingHealers = 10;
    }

    BotCheatMask = 0;
    auto const loadCheat = [this](std::string const& option, uint32 cheat, bool isOnByDefault)
    {
        if (sConfigMgr->GetOption<bool>(option, isOnByDefault))
        {
            BotCheatMask |= cheat;
        }
    };
    loadCheat("Playerbots.Cheat.Food", uint32(BotCheatMask::food), true);
    loadCheat("Playerbots.Cheat.Item", uint32(BotCheatMask::item), true);
    loadCheat("Playerbots.Cheat.Glyph", uint32(BotCheatMask::glyph), false);
    loadCheat("Playerbots.Cheat.Taxi", uint32(BotCheatMask::taxi), true);
    loadCheat("Playerbots.Cheat.Breath", uint32(BotCheatMask::breath), true);
    loadCheat("Playerbots.Cheat.Gold", uint32(BotCheatMask::gold), false);
    loadCheat("Playerbots.Cheat.Raid", uint32(BotCheatMask::raid), true);
    loadCheat("Playerbots.Cheat.Health", uint32(BotCheatMask::health), false);
    loadCheat("Playerbots.Cheat.Power", uint32(BotCheatMask::mana) | uint32(BotCheatMask::power), false);

    LoadListString<std::vector<std::string>>(sConfigMgr->GetOption<std::string>("Playerbots.AllowedLogFiles", ""),
                                             AllowedLogFiles);
    EnableAutoTradeOnItemMention = sConfigMgr->GetOption<bool>("Playerbots.EnableAutoTradeOnItemMention", true);
    LoadListString<std::vector<std::string>>(
        sConfigMgr->GetOption<std::string>("Playerbots.TradeActionExcludedPrefixes",
                                           "RPLL_H_,DBMv4,{звезда} Questie,{rt1} Questie"),
        TradeActionExcludedPrefixes);

    WorldBuffs.clear();
    LoadWorldBuff();
    LOG_INFO("playerbots", "Loading World Buff Feature...");

    RandomBotAccountPrefix = ReadAccountPrefix();
    RandomBotAccountCount = sConfigMgr->GetOption<int32>("Playerbots.RandomBotAccount.Count", 0);
    DeleteRandomBotAccounts = sConfigMgr->GetOption<bool>("Playerbots.DeleteRandomBotAccounts", false);
    RandomBotGuildCount = sConfigMgr->GetOption<int32>("Playerbots.RandomBotGuild.Count", 20);
    RandomBotGuildSizeMax = sConfigMgr->GetOption<int32>("Playerbots.RandomBotGuild.SizeMax", 15);
    DeleteRandomBotGuilds = sConfigMgr->GetOption<bool>("Playerbots.DeleteRandomBotGuilds", false);
    GuildBank = sConfigMgr->GetOption<uint32>("Playerbots.GuildBank", 1);
    TalentsInPublicNote = sConfigMgr->GetOption<bool>("Playerbots.TalentsInPublicNote", false);

    BotSendMailEnabled = sConfigMgr->GetOption<bool>("Playerbots.BotSendMailEnabled", true);

    // cosmetics
    switch (sConfigMgr->GetOption<int32>("Playerbots.RandomBotShow.Helmet", 1))
    {
        case 0:
            RandomBotShowHelmet = ShowHideCosmetic::ALWAYS_HIDE;
            break;
        case 2:
            RandomBotShowHelmet = ShowHideCosmetic::RANDOMIZE;
            break;
        case 1:
        default:
            RandomBotShowHelmet = ShowHideCosmetic::ALWAYS_SHOW;
            break;
    }
    switch (sConfigMgr->GetOption<int32>("Playerbots.RandomBotShow.Cloak", 1))
    {
        case 0:
            RandomBotShowCloak = ShowHideCosmetic::ALWAYS_HIDE;
            break;
        case 2:
            RandomBotShowCloak = ShowHideCosmetic::RANDOMIZE;
            break;
        case 1:
        default:
            RandomBotShowCloak = ShowHideCosmetic::ALWAYS_SHOW;
            break;
    }

    // SPP switches
    EnableGreet = sConfigMgr->GetOption<bool>("Playerbots.EnableGreet", false);
    GreetChance = sConfigMgr->GetOption<uint32>("Playerbots.GreetChance", 20);
    SummonWhenGroup = sConfigMgr->GetOption<bool>("Playerbots.SummonWhenGroup", false);
    RandomBotFixedLevel = sConfigMgr->GetOption<bool>("Playerbots.RandomBotFixedLevel", false);
    InitDisableRandomLevels = sConfigMgr->GetOption<bool>("Playerbots.Init.DisableRandomLevels", false);
    RandomBotRandomPassword = sConfigMgr->GetOption<bool>("Playerbots.RandomBotRandomPassword", true);
    EquipAndSpecPersistence = sConfigMgr->GetOption<bool>("Playerbots.EquipAndSpecPersistence", true);
    EquipAndSpecPersistenceLevel = sConfigMgr->GetOption<int32>("Playerbots.EquipAndSpecPersistence.Level", 1);
    GroupInvitationPermission = sConfigMgr->GetOption<int32>("Playerbots.GroupInvitationPermission", 1);
    AllowBattlegroundCommands = sConfigMgr->GetOption<bool>("Playerbots.AllowBattlegroundCommands", false);
    BattlegroundBotsFollowMaster = sConfigMgr->GetOption<bool>("Playerbots.BattlegroundBotsFollowMaster", true);
    KeepAltsInGroup = sConfigMgr->GetOption<bool>("Playerbots.KeepAltsInGroup", false);
    AllowSummonInCombat = sConfigMgr->GetOption<bool>("Playerbots.AllowSummon.InCombat", true);
    AllowSummonWhenMasterIsDead = sConfigMgr->GetOption<bool>("Playerbots.AllowSummon.WhenMasterIsDead", true);
    AllowSummonWhenBotIsDead = sConfigMgr->GetOption<bool>("Playerbots.AllowSummon.WhenBotIsDead", true);
    ReviveBotWhenSummoned = sConfigMgr->GetOption<int32>("Playerbots.ReviveBotWhenSummoned", 1);
    BotRepairWhenSummon = sConfigMgr->GetOption<bool>("Playerbots.BotRepairWhenSummon", true);
    AutoInitOnly = sConfigMgr->GetOption<bool>("Playerbots.AutoInit.Only", false);
    ResetInstanceIdForAltBots = sConfigMgr->GetOption<bool>("Playerbots.ResetInstanceIdForAltBots", false);
    AutoInitEquipLevelLimitRatio = sConfigMgr->GetOption<float>("Playerbots.AutoInit.EquipLevelLimitRatio", 1.0);

    MaxAddedBots = sConfigMgr->GetOption<int32>("Playerbots.MaxAddedBots", 40);
    AddClassCommand = sConfigMgr->GetOption<int32>("Playerbots.AddClass.Command", 1);
    AddClassAccountPoolSize = sConfigMgr->GetOption<int32>("Playerbots.AddClass.AccountPoolSize", 50);
    AddClassRandomCharacter = sConfigMgr->GetOption<bool>("Playerbots.AddClass.RandomCharacter", false);
    MaintenanceCommand = sConfigMgr->GetOption<int32>("Playerbots.MaintenanceCommand", 1);

    AltMaintenanceAttunementQs = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.AttunementQuests", true);
    AltMaintenanceBags = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.Bags", true);
    AltMaintenanceAmmo = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.Ammo", true);
    AltMaintenanceReagents = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.Reagents", true);
    AltMaintenanceConsumables = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.Consumables", true);
    AltMaintenancePotions = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.Potions", true);
    AltMaintenanceTalentTree = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.TalentTree", true);
    AltMaintenancePet = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.Pet", true);
    AltMaintenancePetTalents = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.PetTalents", true);
    AltMaintenanceClassSpells = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.ClassSpells", true);
    AltMaintenanceAvailableSpells = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.AvailableSpells", true);
    AltMaintenanceSkills = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.Skills", true);
    AltMaintenanceReputation = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.Reputation", true);
    AltMaintenanceSpecialSpells = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.SpecialSpells", true);
    AltMaintenanceMounts = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.Mounts", true);
    AltMaintenanceGlyphs = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.Glyphs", true);
    AltMaintenanceKeyring = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.Keyring", true);
    AltMaintenanceGemsEnchants = sConfigMgr->GetOption<bool>("Playerbots.AltMaintenance.GemsEnchants", true);

    AutoGearCommand = sConfigMgr->GetOption<int32>("Playerbots.AutoGear.Command", 1);
    AutoGearCommandAltBots = sConfigMgr->GetOption<int32>("Playerbots.AutoGear.CommandAltBots", 1);
    AutoGearBisCommand = sConfigMgr->GetOption<int32>("Playerbots.AutoGear.BisCommand", 0);
    AutoGearQualityLimit = sConfigMgr->GetOption<int32>("Playerbots.AutoGear.QualityLimit", 3);
    AutoGearScoreLimit = sConfigMgr->GetOption<int32>("Playerbots.AutoGear.ScoreLimit", 0);

    RandomBotXPRate = sConfigMgr->GetOption<float>("Playerbots.RandomBotXPRate", 1.0);
    RandomBotAllianceRatio = sConfigMgr->GetOption<int32>("Playerbots.RandomBotAllianceRatio", 50);
    RandomBotHordeRatio = sConfigMgr->GetOption<int32>("Playerbots.RandomBotHordeRatio", 50);
    if (!RandomBotAllianceRatio && !RandomBotHordeRatio)  // AddRandomBots() divides by 0 if both ratio = 0
    {
        LOG_ERROR("server.loading",
                  "Playerbots.RandomBotAllianceRatio and Playerbots.RandomBotHordeRatio are both 0. Using 50/50.");
        RandomBotAllianceRatio = 50;
        RandomBotHordeRatio = 50;
    }
    DisableDeathKnightLogin = sConfigMgr->GetOption<bool>("Playerbots.DisableDeathKnightLogin", 0);
    LoadClassRaceProb();
    LimitTalentsExpansion = sConfigMgr->GetOption<bool>("Playerbots.LimitTalentsExpansion", 0);
    BotActiveAlone = sConfigMgr->GetOption<int32>("Playerbots.BotActiveAlone", 50);
    BotActiveAloneMinDurationSeconds =
        sConfigMgr->GetOption<uint32>("Playerbots.BotActiveAlone.DurationSeconds.Min", 120);
    BotActiveAloneMaxDurationSeconds =
        sConfigMgr->GetOption<uint32>("Playerbots.BotActiveAlone.DurationSeconds.Max", 240);
    BotActiveAloneForceWhenInRadius = sConfigMgr->GetOption<uint32>("Playerbots.BotActiveAloneForce.WhenInRadius", 150);
    BotActiveAloneForceWhenInZone = sConfigMgr->GetOption<bool>("Playerbots.BotActiveAloneForce.WhenInZone", 1);
    BotActiveAloneForceWhenInMap = sConfigMgr->GetOption<bool>("Playerbots.BotActiveAloneForce.WhenInMap", 0);
    BotActiveAloneForceWhenIsFriend = sConfigMgr->GetOption<bool>("Playerbots.BotActiveAloneForce.WhenIsFriend", 0);
    BotActiveAloneForceWhenInGuild = sConfigMgr->GetOption<bool>("Playerbots.BotActiveAloneForce.WhenInGuild", 1);
    BotActiveAloneForceWhenGuildOrder =
        sConfigMgr->GetOption<bool>("Playerbots.BotActiveAloneForce.WhenGuildOrder", true);
    BotActiveAloneSmartScale = sConfigMgr->GetOption<bool>("Playerbots.BotActiveAloneSmartScale", 1);
    BotActiveAloneSmartScaleStartAtMean =
        sConfigMgr->GetOption<uint32>("Playerbots.BotActiveAloneSmartScale.StartAtMean", 80);
    BotActiveAloneSmartScaleFullAtMean =
        sConfigMgr->GetOption<uint32>("Playerbots.BotActiveAloneSmartScale.FullAtMean", 160);
    EnableMinimalMove = sConfigMgr->GetOption<bool>("Playerbots.EnableMinimalMove", true);

    MinEnchantingBotLevel = sConfigMgr->GetOption<int32>("Playerbots.MinEnchantingBotLevel", 60);
    LimitEnchantExpansion = sConfigMgr->GetOption<int32>("Playerbots.LimitEnchantExpansion", 1);
    LimitGearExpansion = sConfigMgr->GetOption<int32>("Playerbots.LimitGearExpansion", 1);
    InitStartingLevel = sConfigMgr->GetOption<int32>("Playerbots.Init.StartingLevel", 1);
    EnableRandomBotTrading = sConfigMgr->GetOption<int32>("Playerbots.EnableRandomBotTrading", 1);
    GearScoreCheck = sConfigMgr->GetOption<bool>("Playerbots.GearScoreCheck", false);
    RandomBotPreQuests = sConfigMgr->GetOption<bool>("Playerbots.PreQuests", false);

    // SPP automation
    FreeMethodLoot = sConfigMgr->GetOption<bool>("Playerbots.FreeMethodLoot", false);
    LootNeedRollLevel = sConfigMgr->GetOption<int32>("Playerbots.LootNeedRollLevel", 1);
    LootRollRecipe = sConfigMgr->GetOption<bool>("Playerbots.LootRoll.Recipe", false);
    LootRollDisenchant = sConfigMgr->GetOption<bool>("Playerbots.LootRoll.Disenchant", false);
    LootRollWaitForPlayer = sConfigMgr->GetOption<bool>("Playerbots.LootRoll.WaitForPlayer", true);
    LootGreedRollLevel = sConfigMgr->GetOption<bool>("Playerbots.LootGreedRollLevel", false);
    AutoPickReward = sConfigMgr->GetOption<std::string>("Playerbots.AutoPickReward", "yes");
    AutoEquipUpgradeLoot = sConfigMgr->GetOption<bool>("Playerbots.AutoEquipUpgradeLoot", true);
    EquipUpgradeThreshold = sConfigMgr->GetOption<float>("Playerbots.EquipUpgradeThreshold", 1.1f);
    TwoRoundsGearInit = sConfigMgr->GetOption<bool>("Playerbots.TwoRoundsGearInit", false);
    SyncQuestWithPlayer = sConfigMgr->GetOption<bool>("Playerbots.SyncQuest.WithPlayer", true);
    SyncQuestForPlayer = sConfigMgr->GetOption<bool>("Playerbots.SyncQuest.ForPlayer", false);
    DropObsoleteQuests = sConfigMgr->GetOption<bool>("Playerbots.DropObsoleteQuests", true);
    AllowLearnTrainerSpells = sConfigMgr->GetOption<bool>("Playerbots.AllowLearnTrainerSpells", true);
    AutoPickTalents = sConfigMgr->GetOption<bool>("Playerbots.AutoPickTalents", true);
    AutoPickTalentsForPlayerControlledBots =
        sConfigMgr->GetOption<bool>("Playerbots.AutoPickTalents.ForPlayerControlledBots", false);
    AutoUpgradeEquip = sConfigMgr->GetOption<bool>("Playerbots.AutoUpgradeEquip", false);
    HunterWolfPet = sConfigMgr->GetOption<int32>("Playerbots.HunterWolfPet", 0);
    DefaultPetStance = sConfigMgr->GetOption<int32>("Playerbots.DefaultPetStance", 1);
    PetChatCommandDebug = sConfigMgr->GetOption<bool>("Playerbots.PetChatCommandDebug", 0);
    AutoLearnTrainerSpells = sConfigMgr->GetOption<bool>("Playerbots.AutoLearnTrainerSpells", false);
    AutoLearnQuestSpells = sConfigMgr->GetOption<bool>("Playerbots.AutoLearnQuestSpells", true);
    RpgTargetSearchDistance = sConfigMgr->GetOption<float>("Playerbots.RpgTargetSearchDistance", 150.0f);
    CollectDetailedQuestStats = sConfigMgr->GetOption<bool>("Playerbots.CollectDetailedQuestStats", false);

    RpgStatusProbWeight[RPG_DO_GRIND_NEAR] =
        sConfigMgr->GetOption<int32>("Playerbots.RpgStatusProbWeight.DoGrindNear", 39);
    RpgStatusProbWeight[RPG_DO_WANDER_NPC] =
        sConfigMgr->GetOption<int32>("Playerbots.RpgStatusProbWeight.DoWanderNpc", 9);
    RpgStatusProbWeight[RPG_GO_GRIND] = sConfigMgr->GetOption<int32>("Playerbots.RpgStatusProbWeight.GoGrind", 21);
    RpgStatusProbWeight[RPG_GO_INN_OR_VILLAGE] =
        sConfigMgr->GetOption<int32>("Playerbots.RpgStatusProbWeight.GoInnOrVillage", 24);
    RpgStatusProbWeight[RPG_DO_QUEST] = sConfigMgr->GetOption<int32>("Playerbots.RpgStatusProbWeight.DoQuest", 100);
    RpgStatusProbWeight[RPG_GO_TRAVEL_FLIGHT] =
        sConfigMgr->GetOption<int32>("Playerbots.RpgStatusProbWeight.GoTravelFlight", 8);
    RpgStatusProbWeight[RPG_DO_REST] = sConfigMgr->GetOption<int32>("Playerbots.RpgStatusProbWeight.DoRest", 2);
    RpgStatusProbWeight[RPG_GO_OUTDOOR_PVP] =
        sConfigMgr->GetOption<int32>("Playerbots.RpgStatusProbWeight.GoOutdoorPvp", 48);
    RpgStatusProbWeight[RPG_DO_GATHER] = sConfigMgr->GetOption<int32>("Playerbots.RpgStatusProbWeight.DoGather", 18);
    RpgStatusProbWeight[RPG_GO_CITY] = sConfigMgr->GetOption<int32>("Playerbots.RpgStatusProbWeight.GoCity", 19);
    RpgCityWeightRandomNpc = sConfigMgr->GetOption<uint32>("Playerbots.RpgStatusProbWeight.GoCity.RandomNpc", 30);
    RpgCityWeightMail = sConfigMgr->GetOption<uint32>("Playerbots.RpgStatusProbWeight.GoCity.Mail", 10);
    RpgCityWeightBank = sConfigMgr->GetOption<uint32>("Playerbots.RpgStatusProbWeight.GoCity.Bank", 10);
    RpgCityWeightAh = sConfigMgr->GetOption<uint32>("Playerbots.RpgStatusProbWeight.GoCity.Ah", 10);
    RpgCityWeightIdle = sConfigMgr->GetOption<uint32>("Playerbots.RpgStatusProbWeight.GoCity.Idle", 12);
    RpgCityWeightCraft = sConfigMgr->GetOption<uint32>("Playerbots.RpgStatusProbWeight.GoCity.Craft", 8);
    for (auto const& [zoneId, name, weight] :
         std::initializer_list<std::tuple<uint32, char const*, uint32>>{{AREA_STORMWIND_CITY, "Stormwind", 2},
                                                                        {AREA_IRONFORGE, "Ironforge", 1},
                                                                        {AREA_DARNASSUS, "Darnassus", 1},
                                                                        {AREA_THE_EXODAR, "Exodar", 1},
                                                                        {AREA_ORGRIMMAR, "Orgrimmar", 2},
                                                                        {AREA_UNDERCITY, "Undercity", 1},
                                                                        {AREA_THUNDER_BLUFF, "ThunderBluff", 1},
                                                                        {AREA_SILVERMOON_CITY, "Silvermoon", 1},
                                                                        {AREA_SHATTRATH_CITY, "Shattrath", 1},
                                                                        {AREA_DALARAN, "Dalaran", 1}})
    {
        RpgCityWeights[zoneId] =
            sConfigMgr->GetOption<uint32>("Playerbots.RpgStatusProbWeight.GoCity." + std::string(name), weight);
    }

    RpgPassByChanceVendor = sConfigMgr->GetOption<uint32>("Playerbots.RpgChance.WhenPassBy.Vendor", 15);
    RpgPassByChanceMailbox = sConfigMgr->GetOption<uint32>("Playerbots.RpgChance.WhenPassBy.Mailbox", 10);
    RpgPassByChanceTrainer = sConfigMgr->GetOption<uint32>("Playerbots.RpgChance.WhenPassBy.Trainer", 5);
    RpgCampWeightRandomNpc =
        sConfigMgr->GetOption<uint32>("Playerbots.RpgStatusProbWeight.GoInnOrVillage.RandomNpc", 30);
    RpgCampWeightMail = sConfigMgr->GetOption<uint32>("Playerbots.RpgStatusProbWeight.GoInnOrVillage.Mail", 8);
    RpgCampWeightIdle = sConfigMgr->GetOption<uint32>("Playerbots.RpgStatusProbWeight.GoInnOrVillage.Idle", 12);
    RpgCampWeightCraft = sConfigMgr->GetOption<uint32>("Playerbots.RpgStatusProbWeight.GoInnOrVillage.Craft", 6);
    RpgStatusProbWeight[RPG_GO_FISH] = sConfigMgr->GetOption<int32>("Playerbots.RpgStatusProbWeight.GoFish", 9);
    RpgStatusProbWeight[RPG_GO_EXPLORE] = sConfigMgr->GetOption<int32>("Playerbots.RpgStatusProbWeight.GoExplore", 8);
    ExploreMaxDistance = sConfigMgr->GetOption<float>("Playerbots.ExploreMaxDistance", 1000.0f);
    AutoTeleportForLevel = sConfigMgr->GetOption<bool>("Playerbots.AutoTeleportForLevel", false);
    GrindMaxLevelsAbove = sConfigMgr->GetOption<uint32>("Playerbots.GoGrind.MaxLevelsAbove", 1);
    GrindMaxLevelsBelow = sConfigMgr->GetOption<uint32>("Playerbots.GoGrind.MaxLevelsBelow", 3);

    auto const loadMinutes = [this](NewRpgStatus status, std::string const& name, float min, float max)
    {
        RpgStatusMinMinutes[status] = sConfigMgr->GetOption<float>("Playerbots.RpgStatusMinMinutes." + name, min);
        RpgStatusMaxMinutes[status] = sConfigMgr->GetOption<float>("Playerbots.RpgStatusMaxMinutes." + name, max);
    };
    loadMinutes(RPG_DO_QUEST, "DoQuest", 25.0f, 40.0f);
    loadMinutes(RPG_DO_GATHER, "DoGather", 5.0f, 15.0f);
    loadMinutes(RPG_GO_CITY, "GoCity", 10.0f, 15.0f);
    loadMinutes(RPG_GO_FISH, "GoFish", 5.0f, 15.0f);
    loadMinutes(RPG_GO_EXPLORE, "GoExplore", 10.0f, 15.0f);
    loadMinutes(RPG_DO_GRIND_NEAR, "DoGrindNear", 4.0f, 8.0f);
    loadMinutes(RPG_DO_WANDER_NPC, "DoWanderNpc", 3.0f, 8.0f);
    loadMinutes(RPG_GO_GRIND, "GoGrind", 8.0f, 15.0f);
    loadMinutes(RPG_GO_INN_OR_VILLAGE, "GoInnOrVillage", 5.0f, 10.0f);
    loadMinutes(RPG_GO_OUTDOOR_PVP, "GoOutdoorPvp", 30.0f, 60.0f);
    loadMinutes(RPG_DO_REST, "DoRest", 0.5f, 0.5f);

    RouteProbWeightShort = sConfigMgr->GetOption<uint32>("Playerbots.RouteProbWeight.Short", 30);
    RouteProbWeightMiddle = sConfigMgr->GetOption<uint32>("Playerbots.RouteProbWeight.Middle", 30);
    RouteProbWeightLong = sConfigMgr->GetOption<uint32>("Playerbots.RouteProbWeight.Long", 20);
    RouteProbWeightFlight = sConfigMgr->GetOption<uint32>("Playerbots.RouteProbWeight.Flight", 20);
    RouteMinDistance = sConfigMgr->GetOption<float>("Playerbots.RouteMinDistance", 2000.0f);

    JumpNoCombatChance = sConfigMgr->GetOption<float>("Playerbots.Jump.NoCombatChance", 0.5f);
    JumpMeleeInCombatChance = sConfigMgr->GetOption<float>("Playerbots.Jump.MeleeInCombatChance", 0.5f);
    JumpRandomChance = sConfigMgr->GetOption<float>("Playerbots.Jump.RandomChance", 0.2f);
    JumpInPlaceChance = sConfigMgr->GetOption<float>("Playerbots.Jump.InPlaceChance", 0.5f);
    JumpBackwardChance = sConfigMgr->GetOption<float>("Playerbots.Jump.BackwardChance", 0.1f);
    JumpHeightLimit = sConfigMgr->GetOption<float>("Playerbots.Jump.HeightLimit", 40.0f);
    JumpWithPlayer = sConfigMgr->GetOption<bool>("Playerbots.Jump.WithPlayer", false);
    JumpInBg = sConfigMgr->GetOption<bool>("Playerbots.Jump.InBg", false);
    JumpFollow = sConfigMgr->GetOption<bool>("Playerbots.Jump.Follow", true);
    JumpChase = sConfigMgr->GetOption<bool>("Playerbots.Jump.Chase", true);

    InitSyncLevelWithPlayers = sConfigMgr->GetOption<bool>("Playerbots.Init.SyncLevelWithPlayers", false);
    RandomBotGroupNearby = sConfigMgr->GetOption<bool>("Playerbots.RandomBotGroupNearby", false);
    RandomBotRaidNearby = sConfigMgr->GetOption<bool>("Playerbots.RandomBotRaidNearby", true);

    // arena
    RandomBotArenaTeam2v2Count = sConfigMgr->GetOption<int32>("Playerbots.RandomBotArenaTeam.2v2Count", 10);
    RandomBotArenaTeam3v3Count = sConfigMgr->GetOption<int32>("Playerbots.RandomBotArenaTeam.3v3Count", 10);
    RandomBotArenaTeam5v5Count = sConfigMgr->GetOption<int32>("Playerbots.RandomBotArenaTeam.5v5Count", 5);
    DeleteRandomBotArenaTeams = sConfigMgr->GetOption<bool>("Playerbots.DeleteRandomBotArenaTeams", false);
    RandomBotArenaTeamMaxRating = sConfigMgr->GetOption<int32>("Playerbots.RandomBotArenaTeam.MaxRating", 2000);
    RandomBotArenaTeamMinRating = sConfigMgr->GetOption<int32>("Playerbots.RandomBotArenaTeam.MinRating", 1000);
    OrderRange(RandomBotArenaTeamMinRating, RandomBotArenaTeamMaxRating, "RandomBotArenaTeam.Rating");

    AlwaysOnlineAlts = sConfigMgr->GetOption<bool>("Playerbots.AlwaysOnlineAlts", false);
    ParseLevelMgrExcludeNames(sConfigMgr->GetOption<std::string>("Playerbots.AlwaysOnlineAlts.Accounts", ""),
                              AlwaysOnlineAltsAccounts);
    ParseLevelMgrExcludeNames(sConfigMgr->GetOption<std::string>("Playerbots.AlwaysOnlineAlts.Characters", ""),
                              AlwaysOnlineAltsCharacters);

    RandomPlayerbotFactory::LoadLocalizedNameColumns();
    RandomPlayerbotFactory::CreateRandomBots();
    if (World::IsStopped())
    {
        return true;
    }

    // Assign account types after accounts are created
    sRandomPlayerbotMgr.AssignAccountTypes();

    if (sPlayerbotAIConfig.Enabled)
    {
        sRandomPlayerbotMgr.Init();
    }

    PlayerbotGuildMgr::instance().Init();
    sRandomPlayerbotMgr.InitArenaTeams();
    sRandomItemMgr.Init();
    sAhBot.Initialize();
    sBisListMgr->LoadAll();
    PlayerbotTextMgr::instance().LoadBotTexts();
    PlayerbotTextMgr::instance().LoadBotTextChance();
    PlayerbotFactory::Init();

    AiObjectContext::BuildAllSharedContexts();

    sTravelMgr.Init();

    LoadList<std::vector<uint32>>(sConfigMgr->GetOption<std::string>("Playerbots.ExcludedHunterPetFamilies", ""),
                                  ExcludedHunterPetFamilies);

    LOG_INFO("server.loading", "---------------------------------------");
    LOG_INFO("server.loading", "       mod-playerbots initialized      ");
    LOG_INFO("server.loading", "---------------------------------------");

    return true;
}

// From cmangos (AiPlayerbot.ClassRaceProb). A number for a class and race goes before one for the class, and that
// before one for the race. Without any number the list stays empty.
void PlayerbotAIConfig::LoadClassRaceProb()
{
    static constexpr int32 NOT_SET = -1;
    constexpr uint32 DEFAULT_NUMBER = 100;
    auto const getNumber = [](std::string const& name)
    { return sConfigMgr->GetOption<int32>("Playerbots.ClassRaceProb." + name, NOT_SET, false); };

    ClassRaceProb.clear();
    bool isSet = false;
    for (uint8 cls = CLASS_WARRIOR; cls < MAX_CLASSES; ++cls)
    {
        if (cls == CLASS_DEATH_KNIGHT && DisableDeathKnightLogin)
        {
            continue;
        }

        for (uint8 race = RACE_HUMAN; race < sRaceMgr->GetMaxRaces(); ++race)
        {
            if (!RandomPlayerbotFactory::IsValidRaceClassCombination(race, cls, sWorld->getIntConfig(CONFIG_EXPANSION)))
            {
                continue;
            }

            std::string const ofClass = std::to_string(cls);
            std::string const ofRace = std::to_string(race);
            uint32 number = DEFAULT_NUMBER;
            for (std::string const& name : {ofClass + "." + ofRace, ofClass, "0." + ofRace})
            {
                if (int32 const found = getNumber(name); found >= 0)
                {
                    number = found;
                    isSet = true;
                    break;
                }
            }

            ClassRaceProb[{cls, race}] = number;
        }
    }

    if (!isSet)
    {
        ClassRaceProb.clear();
    }
}

bool PlayerbotAIConfig::IsClassRaceAllowed(uint8 cls, uint8 race) const
{
    if (ClassRaceProb.empty())
    {
        return true;
    }

    auto const itr = ClassRaceProb.find({cls, race});
    return itr != ClassRaceProb.end() && itr->second;
}

// Loads Playerbots.LevelBrackets.* (see RandomBotLevelMgr). Also
// re-run on ".reload config" via RandomBotLevelWorldScript::OnAfterConfigLoad. Bracket
// bounds/percentages are only the as-configured values here; RandomBotLevelMgr::LoadConfig()
// copies them into its own working state, since dynamic distribution and clamp/rebalance mutate
// percentages at runtime.
void PlayerbotAIConfig::LoadRandomBotLevelConfig()
{
    LevelBracketsEnabled = sConfigMgr->GetOption<bool>("Playerbots.LevelBrackets.Enabled", true);
    LevelBracketsIgnoreGuildWithRealPlayers =
        sConfigMgr->GetOption<bool>("Playerbots.LevelBrackets.IgnoreGuildBotsWithRealPlayers", true);
    LevelBracketsIgnoreArenaTeamBots =
        sConfigMgr->GetOption<bool>("Playerbots.LevelBrackets.IgnoreArenaTeamBots", true);

    LevelBracketsCheckFrequency = sConfigMgr->GetOption<uint32>("Playerbots.LevelBrackets.CheckFrequency", 300);
    LevelBracketsFlaggedCheckFrequency =
        sConfigMgr->GetOption<uint32>("Playerbots.LevelBrackets.CheckFlaggedFrequency", 15);
    LevelBracketsDynamicDistribution =
        sConfigMgr->GetOption<bool>("Playerbots.LevelBrackets.Dynamic.UseDynamicDistribution", false);
    LevelBracketsRealPlayerWeight =
        sConfigMgr->GetOption<float>("Playerbots.LevelBrackets.Dynamic.RealPlayerWeight", 1.0f);
    LevelBracketsSyncFactions = sConfigMgr->GetOption<bool>("Playerbots.LevelBrackets.Dynamic.SyncFactions", false);
    LevelBracketsIgnoreFriendListed = sConfigMgr->GetOption<bool>("Playerbots.LevelBrackets.IgnoreFriendListed", true);
    LevelBracketsFlaggedProcessLimit =
        sConfigMgr->GetOption<uint32>("Playerbots.LevelBrackets.FlaggedProcessLimit", 10);

    ParseLevelMgrExcludeNames(sConfigMgr->GetOption<std::string>("Playerbots.LevelBrackets.ExcludeNames", ""),
                              LevelBracketsExcludeNames);

    LevelBracketsNumRanges =
        static_cast<uint8>(sConfigMgr->GetOption<uint32>("Playerbots.LevelBrackets.NumRanges", 15));
    constexpr uint32 LEVELS_OF_BRACKET = 5;
    LevelBracketsAlliance.resize(LevelBracketsNumRanges);
    LevelBracketsHorde.resize(LevelBracketsNumRanges);

    for (uint8 i = 0; i < LevelBracketsNumRanges; ++i)
    {
        std::string idx = std::to_string(i + 1);
        uint32 const defaultLower = i * LEVELS_OF_BRACKET + 1;
        uint32 const defaultUpper = i + 1 < LevelBracketsNumRanges ? (i + 1) * LEVELS_OF_BRACKET : RandomBotMaxLevel;
        uint32 const defaultPct = 100 / LevelBracketsNumRanges + (i < 100 % LevelBracketsNumRanges ? 1 : 0);
        LevelBracketsAlliance[i].Lower = static_cast<uint8>(
            sConfigMgr->GetOption<uint32>("Playerbots.LevelBrackets.Alliance.Range" + idx + ".Lower", defaultLower));
        LevelBracketsAlliance[i].Upper = static_cast<uint8>(
            sConfigMgr->GetOption<uint32>("Playerbots.LevelBrackets.Alliance.Range" + idx + ".Upper", defaultUpper));
        LevelBracketsAlliance[i].Pct = static_cast<uint8>(
            sConfigMgr->GetOption<uint32>("Playerbots.LevelBrackets.Alliance.Range" + idx + ".Pct", defaultPct));
    }

    for (uint8 i = 0; i < LevelBracketsNumRanges; ++i)
    {
        std::string idx = std::to_string(i + 1);
        uint32 const defaultLower = i * LEVELS_OF_BRACKET + 1;
        uint32 const defaultUpper = i + 1 < LevelBracketsNumRanges ? (i + 1) * LEVELS_OF_BRACKET : RandomBotMaxLevel;
        uint32 const defaultPct = 100 / LevelBracketsNumRanges + (i < 100 % LevelBracketsNumRanges ? 1 : 0);
        LevelBracketsHorde[i].Lower = static_cast<uint8>(
            sConfigMgr->GetOption<uint32>("Playerbots.LevelBrackets.Horde.Range" + idx + ".Lower", defaultLower));
        LevelBracketsHorde[i].Upper = static_cast<uint8>(
            sConfigMgr->GetOption<uint32>("Playerbots.LevelBrackets.Horde.Range" + idx + ".Upper", defaultUpper));
        LevelBracketsHorde[i].Pct = static_cast<uint8>(
            sConfigMgr->GetOption<uint32>("Playerbots.LevelBrackets.Horde.Range" + idx + ".Pct", defaultPct));
    }

    // A mismatch forcibly disables SyncFactions and logs an error; it never brings the server down.
    if (LevelBracketsSyncFactions)
    {
        for (uint8 i = 0; i < LevelBracketsNumRanges; ++i)
        {
            if (LevelBracketsAlliance[i].Lower != LevelBracketsHorde[i].Lower ||
                LevelBracketsAlliance[i].Upper != LevelBracketsHorde[i].Upper)
            {
                LOG_ERROR(
                    "server.loading",
                    "[RandomBotLevelMgr] Bracket mismatch detected between factions at index {}. Alliance: {}-{}, "
                    "Horde: {}-{}. SyncFactions requires both bracket count and min/max levels to match exactly; "
                    "forcibly disabling SyncFactions for this session. Check your configuration.",
                    i, LevelBracketsAlliance[i].Lower, LevelBracketsAlliance[i].Upper, LevelBracketsHorde[i].Lower,
                    LevelBracketsHorde[i].Upper);
                LevelBracketsSyncFactions = false;
                break;
            }
        }
    }
}

bool PlayerbotAIConfig::IsInRandomAccountList(uint32 id)
{
    return RandomBotAccounts.contains(id);
}

bool PlayerbotAIConfig::IsInRandomQuestItemList(uint32 id)
{
    return find(RandomBotQuestItems.begin(), RandomBotQuestItems.end(), id) != RandomBotQuestItems.end();
}

bool PlayerbotAIConfig::IsPvpProhibited(uint32 zoneId, uint32 areaId)
{
    return IsInPvpProhibitedZone(zoneId) || IsInPvpProhibitedArea(areaId) || IsInPvpProhibitedZone(areaId);
}

bool PlayerbotAIConfig::IsInPvpProhibitedZone(uint32 id)
{
    return find(PvpProhibitedZoneIds.begin(), PvpProhibitedZoneIds.end(), id) != PvpProhibitedZoneIds.end();
}

bool PlayerbotAIConfig::IsInPvpProhibitedArea(uint32 id)
{
    return find(PvpProhibitedAreaIds.begin(), PvpProhibitedAreaIds.end(), id) != PvpProhibitedAreaIds.end();
}

bool PlayerbotAIConfig::IsRestrictedHealerDPSMap(uint32 mapId) const
{
    return RestrictHealerDPS && std::find(RestrictedHealerDPSMaps.begin(), RestrictedHealerDPSMaps.end(), mapId) !=
                                    RestrictedHealerDPSMaps.end();
}

std::string const PlayerbotAIConfig::GetTimestampStr()
{
    time_t t = time(nullptr);
    tm* aTm = localtime(&t);
    //       YYYY   year
    //       MM     month (2 digits 01-12)
    //       DD     day (2 digits 01-31)
    //       HH     hour (2 digits 00-23)
    //       MM     minutes (2 digits 00-59)
    //       SS     seconds (2 digits 00-59)
    // Sized for the widest output snprintf can produce for these int conversions, so the
    // result is never truncated.
    char buf[128];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d-%02d-%02d", aTm->tm_year + 1900, aTm->tm_mon + 1, aTm->tm_mday,
             aTm->tm_hour, aTm->tm_min, aTm->tm_sec);
    return std::string(buf);
}

bool PlayerbotAIConfig::OpenLog(std::string const fileName, char const* mode)
{
    if (!HasLog(fileName))
    {
        return false;
    }

    auto logFileIt = LogFiles.find(fileName);
    if (logFileIt == LogFiles.end())
    {
        LogFiles.insert(std::make_pair(fileName, std::make_pair(nullptr, false)));
        logFileIt = LogFiles.find(fileName);
    }

    FILE* file = logFileIt->second.first;
    bool fileOpen = logFileIt->second.second;

    if (fileOpen)  // close log file
    {
        fclose(file);
    }

    std::string m_logsDir = sConfigMgr->GetOption<std::string>("LogsDir", "", false);
    if (!m_logsDir.empty())
    {
        if ((m_logsDir.at(m_logsDir.length() - 1) != '/') && (m_logsDir.at(m_logsDir.length() - 1) != '\\'))
        {
            m_logsDir.append("/");
        }
    }

    file = fopen((m_logsDir + fileName).c_str(), mode);
    fileOpen = file != nullptr;

    logFileIt->second.first = file;
    logFileIt->second.second = fileOpen;

    return fileOpen;
}

void PlayerbotAIConfig::Log(std::string const fileName, char const* str, ...)
{
    if (!str)
    {
        return;
    }

    std::lock_guard<std::mutex> guard(LogMutex);

    if (!IsLogOpen(fileName) && !OpenLog(fileName, "a"))
    {
        return;
    }

    FILE* file = LogFiles.find(fileName)->second.first;

    va_list ap;
    va_start(ap, str);
    vfprintf(file, str, ap);
    fprintf(file, "\n");
    va_end(ap);
    fflush(file);

    fflush(stdout);
}

void PlayerbotAIConfig::LoadWorldBuff()
{
    std::string matrix = sConfigMgr->GetOption<std::string>("Playerbots.WorldBuffMatrix", "", true);
    if (matrix.empty())
    {
        return;
    }

    std::istringstream entryStream(matrix);
    std::string entry;

    while (std::getline(entryStream, entry, ';'))
    {
        entry.erase(0, entry.find_first_not_of(" \t\r\n"));
        entry.erase(entry.find_last_not_of(" \t\r\n") + 1);

        size_t firstColon = entry.find(':');
        size_t secondColon = entry.find(':', firstColon + 1);

        if (firstColon == std::string::npos || secondColon == std::string::npos)
        {
            LOG_ERROR("playerbots", "Malformed entry: [{}]", entry);
            continue;
        }

        std::string metaPart = entry.substr(firstColon + 1, secondColon - firstColon - 1);
        std::string spellPart = entry.substr(secondColon + 1);

        std::vector<uint32> ids;
        std::istringstream metaStream(metaPart);
        std::string token;
        while (std::getline(metaStream, token, ','))
        {
            try
            {
                ids.push_back(static_cast<uint32>(std::stoi(token)));
            }
            catch (...)
            {
                LOG_ERROR("playerbots", "Invalid meta token in [{}]", entry);
                break;
            }
        }

        if (ids.size() != 5)
        {
            LOG_ERROR("playerbots", "Entry [{}] has incomplete meta block", entry);
            continue;
        }

        std::istringstream spellStream(spellPart);
        while (std::getline(spellStream, token, ','))
        {
            try
            {
                uint32 spellId = static_cast<uint32>(std::stoi(token));
                WorldBuff wb = {spellId, ids[0], ids[1], ids[2], ids[3], ids[4]};
                WorldBuffs.push_back(wb);
            }
            catch (...)
            {
                LOG_ERROR("playerbots", "Invalid spell ID in [{}]", entry);
            }
        }
    }
}

/// Cuts a text into parts at each `pattern`.
static std::vector<std::string> Split(std::string const& str, std::string const& pattern)
{
    std::vector<std::string> res;
    if (str == "")
    {
        return res;
    }
    // Also add separators to string connections to facilitate intercepting the last paragraph.
    std::string strs = str + pattern;
    size_t pos = strs.find(pattern);

    while (pos != strs.npos)
    {
        std::string temp = strs.substr(0, pos);
        res.push_back(temp);
        // Remove the split string and split the remaining string
        strs = strs.substr(pos + 1, strs.size());
        pos = strs.find(pattern);
    }

    return res;
}

std::vector<std::vector<uint32>> PlayerbotAIConfig::ParseTempTalentsOrder(uint32 cls, std::string tab_link)
{
    // check bad link
    uint32 classMask = 1 << (cls - 1);
    std::vector<std::vector<uint32>> res;
    std::vector<std::string> tab_links = Split(tab_link, "-");
    std::map<uint32, std::vector<TalentEntry const*>> spells;
    std::vector<std::vector<std::vector<uint32>>> orders(3);
    for (uint32 i = 0; i < sTalentStore.GetNumRows(); ++i)
    {
        TalentEntry const* talentInfo = sTalentStore.LookupEntry(i);
        if (!talentInfo)
        {
            continue;
        }

        TalentTabEntry const* talentTabInfo = sTalentTabStore.LookupEntry(talentInfo->TalentTab);
        if (!talentTabInfo)
        {
            continue;
        }

        if ((classMask & talentTabInfo->ClassMask) == 0)
        {
            continue;
        }

        spells[talentTabInfo->tabpage].push_back(talentInfo);
    }
    for (int tab = 0; tab < 3; tab++)
    {
        if (tab_links.size() <= (size_t)tab)
        {
            break;
        }
        std::sort(spells[tab].begin(), spells[tab].end(), [&](TalentEntry const* lhs, TalentEntry const* rhs)
                  { return lhs->Row != rhs->Row ? lhs->Row < rhs->Row : lhs->Col < rhs->Col; });
        for (uint32 i = 0; i < tab_links[tab].size(); i++)
        {
            if (i >= spells[tab].size())
            {
                break;
            }
            int lvl = tab_links[tab][i] - '0';
            if (lvl == 0)
            {
                continue;
            }
            orders[tab].push_back({(uint32)tab, spells[tab][i]->Row, spells[tab][i]->Col, (uint32)lvl});
        }
    }
    // sort by talent tab size
    std::sort(orders.begin(), orders.end(), [&](auto& lhs, auto& rhs) { return lhs.size() > rhs.size(); });
    for (auto& order : orders)
    {
        res.insert(res.end(), order.begin(), order.end());
    }
    return res;
}

std::vector<std::vector<uint32>> PlayerbotAIConfig::ParseTempPetTalentsOrder(uint32 spec, std::string tab_link)
{
    // check bad link
    // uint32 classMask = 1 << (cls - 1);
    std::vector<TalentEntry const*> spells;
    std::vector<std::vector<uint32>> orders;
    for (uint32 i = 0; i < sTalentStore.GetNumRows(); ++i)
    {
        TalentEntry const* talentInfo = sTalentStore.LookupEntry(i);
        if (!talentInfo)
        {
            continue;
        }

        TalentTabEntry const* talentTabInfo = sTalentTabStore.LookupEntry(talentInfo->TalentTab);
        if (!talentTabInfo)
        {
            continue;
        }

        if (!((1 << spec) & talentTabInfo->petTalentMask))
        {
            continue;
        }
        // skip some duplicate spells like dash/dive
        if (talentInfo->TalentID == 2201 || talentInfo->TalentID == 2208 || talentInfo->TalentID == 2219 ||
            talentInfo->TalentID == 2203)
        {
            continue;
        }

        spells.push_back(talentInfo);
    }
    std::sort(spells.begin(), spells.end(), [&](TalentEntry const* lhs, TalentEntry const* rhs)
              { return lhs->Row != rhs->Row ? lhs->Row < rhs->Row : lhs->Col < rhs->Col; });
    for (uint32 i = 0; i < tab_link.size(); i++)
    {
        if (i >= spells.size())
        {
            break;
        }
        int lvl = tab_link[i] - '0';
        if (lvl == 0)
        {
            continue;
        }
        orders.push_back({spells[i]->Row, spells[i]->Col, (uint32)lvl});
    }
    // sort by talent tab size
    std::sort(orders.begin(), orders.end(), [&](auto& lhs, auto& rhs) { return lhs.size() > rhs.size(); });

    return orders;
}
