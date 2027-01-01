/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "RandomPlayerbotMgr.h"
#include "AccountMgr.h"
#include "PlayerbotsDatabase.h"
#include "AiFactory.h"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "BotEventCounter.h"
#include "Cell.h"
#include "CellImpl.h"
#include "CharacterCache.h"
#include "ChannelMgr.h"
#include "Chat.h"
#include "Common.h"
#include "Config.h"
#include "Containers.h"
#include "Corpse.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "JsonUtils.h"
#include "LFGMgr.h"
#include "MapMgr.h"
#include "NewRpgInfo.h"
#include "NewRpgStrategy.h"
#include "ObjectGuid.h"
#include "PerfMonitor.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotFactory.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "Position.h"
#include "RaceMgr.h"
#include "Random.h"
#include "RandomBotLevelMgr.h"
#include "RandomPlayerbotFactory.h"
#include "ServerFacade.h"
#include "SharedDefines.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "Timer.h"
#include "TravelMgr.h"
#include "Unit.h"
#include "UpdateTime.h"
#include "World.h"
#include "WorldSessionMgr.h"
#include "WorldThread.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <limits>
#include <random>
#include <set>
#include <utility>

/// A character with its class and race.
struct GuidClassRaceInfo
{
    ObjectGuid::LowType guid;
    uint32 rClass;
    uint32 rRace;
};

namespace
{
/// The bot has the level that it was created with.
bool HasStartLevel(Player const* bot)
{
    return bot->GetLevel() < 3 || (bot->GetLevel() < 56 && bot->getClass() == CLASS_DEATH_KNIGHT);
}

/// The groups and guilds of the players who are online. From cmangos (the login criteria "group" and "guild"): their
/// bots come in first.
class PlayerCircles
{
public:
    /// `players`: those who are online.
    explicit PlayerCircles(std::vector<Player*> const& players)
    {
        for (Player* player : players)
        {
            if (uint32 const guildId = player->GetGuildId())
            {
                _guilds.insert(guildId);
            }

            // In a battleground the own group is the original one.
            for (Group const* group : {player->GetGroup(), player->GetOriginalGroup()})
            {
                if (group)
                {
                    for (Group::MemberSlot const& member : group->GetMemberSlots())
                    {
                        _groupMembers.insert(member.guid.GetCounter());
                    }
                }
            }
        }
    }

    /// Is there nobody?
    bool IsEmpty() const { return _guilds.empty() && _groupMembers.empty(); }
    /// Is this bot in the group of a player?
    bool IsInGroup(uint32 bot) const { return _groupMembers.contains(bot); }
    /// Is this bot in the group or guild of a player?
    bool HasMember(uint32 bot) const
    {
        return IsInGroup(bot) || (!_guilds.empty() && _guilds.contains(sCharacterCache->GetCharacterGuildIdByGuid(
                                                          ObjectGuid::Create<HighGuid::Player>(bot))));
    }

private:
    std::unordered_set<uint32> _guilds;
    std::unordered_set<uint32> _groupMembers;
};
}  // namespace

bool RandomPlayerbotMgr::IsNewBot(Player* bot)
{
    constexpr uint32 NEW_BOT_TIME = 30 * MINUTE;
    return HasStartLevel(bot) && bot->GetTotalPlayedTime() < NEW_BOT_TIME &&
           !sRandomPlayerbotMgr.GetValue(bot, "level");  // RandomizeFirst can choose level 1 or 2
}

uint32 RandomPlayerbotMgr::GetMaxAllowedBotCount()
{
    return GetEventValue(0, "bot_count");
}

void RandomPlayerbotMgr::LogPlayerLocation()
{
    activeBots = 0;

    try
    {
        sPlayerbotAIConfig.OpenLog("player_location.csv", "w");

        if (sPlayerbotAIConfig.RandomBotAutologin)
        {
            for (auto i : GetAllBots())
            {
                Player* bot = i.second;
                if (!bot)
                {
                    continue;
                }

                std::ostringstream out;
                out << sPlayerbotAIConfig.GetTimestampStr() << "+00,";
                out << "RND"
                    << ",";
                out << bot->GetName() << ",";
                out << std::fixed << std::setprecision(2);
                WorldPosition(bot).printWKT(out);
                out << bot->GetOrientation() << ",";
                out << std::to_string(bot->getRace()) << ",";
                out << std::to_string(bot->getClass()) << ",";
                out << bot->GetMapId() << ",";
                out << bot->GetLevel() << ",";
                out << bot->GetHealth() << ",";
                out << bot->GetPowerPct(bot->getPowerType()) << ",";
                out << bot->GetMoney() << ",";

                if (PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot))
                {
                    out << std::to_string(uint8(botAI->GetGrouperType())) << ",";
                    out << std::to_string(uint8(botAI->GetGuilderType())) << ",";
                    out << (botAI->AllowActivity(ALL_ACTIVITY) ? "active" : "inactive") << ",";
                    out << (botAI->IsActive() ? "active" : "delay") << ",";
                    out << botAI->HandleRemoteCommand("state") << ",";

                    if (botAI->AllowActivity(ALL_ACTIVITY))
                    {
                        activeBots++;
                    }
                }
                else
                {
                    out << 0 << "," << 0 << ",err,err,err,";
                }

                out << (bot->IsInCombat() ? "combat" : "safe") << ",";
                out << (bot->isDead() ? (bot->GetCorpse() ? "ghost" : "dead") : "alive");

                sPlayerbotAIConfig.Log("player_location.csv", "%s", out.str().c_str());
            }

            for (auto i : GetPlayers())
            {
                Player* bot = i;
                if (!bot)
                {
                    continue;
                }

                std::ostringstream out;
                out << sPlayerbotAIConfig.GetTimestampStr() << "+00,";
                out << "PLR"
                    << ",";
                out << bot->GetName() << ",";
                out << std::fixed << std::setprecision(2);
                WorldPosition(bot).printWKT(out);
                out << bot->GetOrientation() << ",";
                out << std::to_string(bot->getRace()) << ",";
                out << std::to_string(bot->getClass()) << ",";
                out << bot->GetMapId() << ",";
                out << bot->GetLevel() << ",";
                out << bot->GetHealth() << ",";
                out << bot->GetPowerPct(bot->getPowerType()) << ",";
                out << bot->GetMoney() << ",";

                if (PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot))
                {
                    out << std::to_string(uint8(botAI->GetGrouperType())) << ",";
                    out << std::to_string(uint8(botAI->GetGuilderType())) << ",";
                    out << (botAI->AllowActivity(ALL_ACTIVITY) ? "active" : "inactive") << ",";
                    out << (botAI->IsActive() ? "active" : "delay") << ",";
                    out << botAI->HandleRemoteCommand("state") << ",";

                    if (botAI->AllowActivity(ALL_ACTIVITY))
                    {
                        activeBots++;
                    }
                }
                else
                {
                    out << 0 << "," << 0 << ",player,player,player,";
                }

                out << (bot->IsInCombat() ? "combat" : "safe") << ",";
                out << (bot->isDead() ? (bot->GetCorpse() ? "ghost" : "dead") : "alive");

                sPlayerbotAIConfig.Log("player_location.csv", "%s", out.str().c_str());
            }
        }
    }
    catch (...)
    {
        return;
        // This is to prevent some thread-unsafeness. Crashes would happen if bots get added or removed.
        // We really don't care here. Just skip a log. Making this thread-safe is not worth the effort.
    }
}

void RandomPlayerbotMgr::UpdateAIInternal(uint32 /*elapsed*/, bool /*minimal*/)
{
    if (!sPlayerbotAIConfig.RandomBotAutologin || !sPlayerbotAIConfig.Enabled)
    {
        // A config reload can switch it off.
        _updatesLeft = 0;
        _maxOnlineBots = 0;
        return;
    }

    /*if (sPlayerbotAIConfig.enablePrototypePerformanceDiff)
    {
        LOG_INFO("playerbots", "---------------------------------------");
        LOG_INFO("playerbots",
                 "PROTOTYPE: Playerbot performance enhancements are active. Issues and instability may occur.");
        LOG_INFO("playerbots", "---------------------------------------");
        ScaleBotActivity();
    }*/

    uint32 maxAllowedBotCount = GetEventValue(0, "bot_count");

    // Trackers reset is needed to enforce count mode changes done by a live config reload.
    if (sPlayerbotAIConfig.RandomBotCountMode != _rolledCountMode)
    {
        _rolledCountMode = sPlayerbotAIConfig.RandomBotCountMode;
        _botCountRolled = false;
        _nextScheduledCountUpdate = 0;
    }

    // A live config reload can move Min/MaxRandomBots past the held count, which forces a re-roll.
    bool countOutOfRange =
        maxAllowedBotCount < sPlayerbotAIConfig.MinRandomBots || maxAllowedBotCount > sPlayerbotAIConfig.MaxRandomBots;

    switch (sPlayerbotAIConfig.RandomBotCountMode)
    {
        case 1:
            // Mode 1 (variable): roll a count at server start, and again every RandomBotCount.ChangeMin/MaxInterval.
            // The start roll is forced, in case there's a stale count from another mode.
            if (!_botCountRolled || !maxAllowedBotCount || countOutOfRange)
            {
                maxAllowedBotCount = urand(sPlayerbotAIConfig.MinRandomBots, sPlayerbotAIConfig.MaxRandomBots);
                SetEventValue(0, "bot_count", maxAllowedBotCount,
                              urand(sPlayerbotAIConfig.RandomBotCountChangeMinInterval,
                                    sPlayerbotAIConfig.RandomBotCountChangeMaxInterval));
                _botCountRolled = true;
            }
            break;
        case 2:
        {
            // Mode 2 (scheduled): population count is set according to a schedule from GetScheduledBotCount, that
            // changes on a fixed timing, every RandomBotCount.ChangeMinInterval.
            time_t now = GameTime::GetGameTime().count();
            if (now >= _nextScheduledCountUpdate)
            {
                maxAllowedBotCount = GetScheduledBotCount();
                SetEventValue(0, "bot_count", maxAllowedBotCount, DAY);
                _nextScheduledCountUpdate = now + sPlayerbotAIConfig.RandomBotCountChangeMinInterval;
            }
            break;
        }
        default:
            // Mode 0 (static): roll a count once at server start and hold it for the whole run.
            if (!_botCountRolled || countOutOfRange)
            {
                maxAllowedBotCount = urand(sPlayerbotAIConfig.MinRandomBots, sPlayerbotAIConfig.MaxRandomBots);
                SetEventValue(0, "bot_count", maxAllowedBotCount, YEAR);
                _botCountRolled = true;
            }
            break;
    }

    GetBots();
    // They are made at the start of the server, so one time is enough: it takes a search for each account.
    if (_characters.empty())
    {
        LoadCharacters();
    }

    uint32 availableBotCount = currentBots.size();
    uint32 onlineBotCount = playerBots.size();

    uint32 onlineBotFocus = 75;
    if (onlineBotCount < (uint32)(sPlayerbotAIConfig.MinRandomBots * 90 / 100))
    {
        onlineBotFocus = 25;
    }

    // only keep updating till initializing time has completed,
    // which prevents unneeded expensive GameTime calls.
    if (_isBotInitializing)
    {
        _isBotInitializing = GameTime::GetUptime().count() < sPlayerbotAIConfig.MaxRandomBots * (0.11 + 0.4);
    }

    uint32 updateIntervalTurboBoost = _isBotInitializing ? 1 : sPlayerbotAIConfig.RandomBotUpdateInterval;
    SetNextCheckDelay(updateIntervalTurboBoost * (onlineBotFocus + 25) * 10);

    PerfMonitorOperation pmo(PERF_MON_RNDBOT, onlineBotCount < maxAllowedBotCount
                                                  ? "RandomPlayerbotMgr::Login"
                                                  : "RandomPlayerbotMgr::UpdateAIInternal");

    bool realPlayerIsLogged = false;
    if (sPlayerbotAIConfig.DisabledWithoutRealPlayer)
    {
        if (sWorldSessionMgr->GetActiveAndQueuedSessionCount() > 0)
        {
            RealPlayerLastTimeSeen = time(nullptr);
            realPlayerIsLogged = true;

            if (DelayLoginBotsTimer == 0)
            {
                DelayLoginBotsTimer = time(nullptr) + sPlayerbotAIConfig.DisabledWithoutRealPlayerLoginDelay;
            }
        }
        else
        {
            if (DelayLoginBotsTimer)
            {
                DelayLoginBotsTimer = 0;
            }

            if (RealPlayerLastTimeSeen != 0 && onlineBotCount > 0 &&
                time(nullptr) > RealPlayerLastTimeSeen + sPlayerbotAIConfig.DisabledWithoutRealPlayerLogoutDelay)
            {
                LogoutAllBots();
                LOG_INFO("playerbots", "Logout all bots due no real player session.");
            }
        }

        if (availableBotCount < maxAllowedBotCount &&
            (sPlayerbotAIConfig.DisabledWithoutRealPlayer == false ||
             (realPlayerIsLogged && DelayLoginBotsTimer != 0 && time(nullptr) >= DelayLoginBotsTimer)))
        {
            AddRandomBots();
        }
    }
    else if (availableBotCount < maxAllowedBotCount)
    {
        AddRandomBots();
    }

    // If the randombot population requires a trim this cycle, it is not executed when DisabledWithoutRealPlayer is
    // enabled and there are no real players logged-in. In that case, DisabledWithoutRealPlayer handles logouts.
    uint32 const wantedBotCount = maxAllowedBotCount - std::min(maxAllowedBotCount, CountMissingBotsOfPlayers());
    if (availableBotCount > wantedBotCount && (!sPlayerbotAIConfig.DisabledWithoutRealPlayer || realPlayerIsLogged))
    {
        RemoveRandomBots(wantedBotCount);
    }

    if (sPlayerbotAIConfig.InitSyncLevelWithPlayers && !players.empty())
    {
        if (time(nullptr) > (PlayersCheckTimer + 60))
        {
            sRandomPlayerbotMgr.CheckPlayers();
        }
    }

    if (sPlayerbotAIConfig.RandomBotJoinBG /* && !players.empty()*/)
    {
        if (time(nullptr) > (BgCheckTimer + 35))
        {
            sRandomPlayerbotMgr.CheckBgQueue();
        }
    }

    if (sPlayerbotAIConfig.RandomBotJoinLfg /* && !players.empty()*/)
    {
        if (time(nullptr) > (LfgCheckTimer + 30))
        {
            sRandomPlayerbotMgr.CheckLfgQueue();
        }
    }

    sBotEventCounter.Update(playerBots);
    if (sPlayerbotAIConfig.RandomBotAutologin && sPlayerbotAIConfig.RandomBotPrintStatsInterval &&
        time(nullptr) > (printStatsTimer + sPlayerbotAIConfig.RandomBotPrintStatsInterval))
    {
        if (!printStatsTimer)
        {
            printStatsTimer = time(nullptr);
        }
        else
        {
            sRandomPlayerbotMgr.PrintStats();
        }
    }
    uint32 const maxUpdates = sPlayerbotAIConfig.RandomBotsPerInterval;
    _updatesLeft = maxUpdates ? maxUpdates : std::numeric_limits<uint32>::max();  // see UpdateBots
    bool const canLogIn = !sPlayerbotAIConfig.DisabledWithoutRealPlayer ||
                          (realPlayerIsLogged && DelayLoginBotsTimer != 0 && time(nullptr) >= DelayLoginBotsTimer);
    _maxOnlineBots = canLogIn ? maxAllowedBotCount : 0;  // see LoginBots

    pmo.Finish();

    if (sPlayerbotAIConfig.HasLog("player_location.csv"))
    {
        LogPlayerLocation();
    }
}

// The bots that are due get their update, from where the last run stopped, so that each bot has its turn. A new level,
// new items or a teleport take a lot of time, and all maps wait for it. So only one bot gets that in an update of the
// server, and the run goes on in the next one.
void RandomPlayerbotMgr::UpdateBots()
{
    _isHeavyUpdate = false;
    if (!_updatesLeft || IsDatabaseBusy())
    {
        return;
    }

    std::vector<uint32> const bots(currentBots.begin(), currentBots.end());  // ProcessBot() erases from currentBots
    for (std::size_t i = 0; i < bots.size() && _updatesLeft; ++i)
    {
        _lastUpdated = (_lastUpdated + 1) % bots.size();
        uint32 const bot = bots[_lastUpdated];
        if (!GetPlayerBot(bot))
        {
            continue;
        }

        if (ProcessBot(bot))
        {
            --_updatesLeft;
        }

        if (_isHeavyUpdate)
        {
            return;
        }
    }

    _updatesLeft = 0;
}

void RandomPlayerbotMgr::UpdateDatabaseDelay()
{
    if (!sPlayerbotAIConfig.Enabled)
    {
        return;
    }

    _databaseQuestions.ProcessReadyCallbacks();
    uint32 const waitTime = GetMSTimeDiffToNow(_lastQuestion);
    if (_isWaitingForAnswer)
    {
        _databaseDelay = std::max(_databaseDelay, waitTime);
        if (IsDatabaseBusy() && GetMSTimeDiffToNow(_lastBusyMessage) > MINUTE * IN_MILLISECONDS)
        {
            _lastBusyMessage = getMSTime();
            LOG_INFO("playerbots", "The character database is busy ({} ms). Bots wait with logins, levels and items.",
                     _databaseDelay);
        }

        return;
    }

    if (waitTime < IN_MILLISECONDS)
    {
        return;
    }

    _isWaitingForAnswer = true;
    _lastQuestion = getMSTime();
    _databaseQuestions.AddCallback(CharacterDatabase.AsyncQuery("SELECT 1")
                                       .WithCallback(
                                           [this](QueryResult /*result*/)
                                           {
                                               _databaseDelay = GetMSTimeDiffToNow(_lastQuestion);
                                               _isWaitingForAnswer = false;
                                           }));
}

// Logs in some bots in each second, until enough of them are online. The limits come from cmangos.
void RandomPlayerbotMgr::LoginBots()
{
    if (IsDatabaseBusy())
    {
        return;
    }

    // The characters of players are more than the number in the configuration.
    uint32 const freeAlts =
        std::count_if(_freeAlts.begin(), _freeAlts.end(), [this](uint32 alt) { return GetPlayerBot(alt) != nullptr; });
    uint32 const onlineBots = playerBots.size() - freeAlts;
    if (onlineBots >= _maxOnlineBots || !botLoading.empty() || GetMSTimeDiffToNow(_lastLogins) < IN_MILLISECONDS)
    {
        return;
    }

    _lastLogins = getMSTime();
    uint32 loginsLeft = std::max<uint32>(1, sPlayerbotAIConfig.RandomBotMaxLoginsPerSecond);
    loginsLeft = std::min(loginsLeft, _maxOnlineBots - onlineBots);

    std::vector<uint32> bots;
    for (uint32 const bot : currentBots)
    {
        if (!GetPlayerBot(bot))
        {
            bots.push_back(bot);
        }
    }

    // By chance, so that both sides come in, and a character that cannot log in does not hold up the others.
    Acore::Containers::RandomShuffle(bots);
    PlayerCircles const circles(players);
    std::stable_partition(bots.begin(), bots.end(), [&circles](uint32 bot) { return circles.HasMember(bot); });
    std::stable_partition(bots.begin(), bots.end(), [&circles](uint32 bot) { return circles.IsInGroup(bot); });
    for (uint32 const bot : bots)
    {
        if (ProcessBot(bot) && !--loginsLeft)
        {
            break;
        }
    }
}

// The values of the event "always".
static constexpr uint32 ALWAYS_ONLINE = 1;
static constexpr uint32 NOT_ALWAYS_ONLINE = 2;

bool RandomPlayerbotMgr::IsFreeAlt(Player* bot) const
{
    return bot && _freeAlts.contains(bot->GetGUID().GetCounter()) && GetPlayerBot(bot->GetGUID());
}

// From cmangos (LoginFreeBots). There the character is its own master, as with ".bot self". Here it has none: a
// character that is its own master counts as a player who is online.
void RandomPlayerbotMgr::LoginFreeAlts()
{
    // Its player can come back at once with another character, or with the same one.
    constexpr uint32 INTERVAL = 10 * IN_MILLISECONDS;
    if (_freeAlts.empty() || !sPlayerbotAIConfig.Enabled || GetMSTimeDiffToNow(_lastFreeAltLogins) < INTERVAL ||
        IsDatabaseBusy())
    {
        return;
    }

    if (sPlayerbotAIConfig.DisabledWithoutRealPlayer && !sWorldSessionMgr->GetActiveAndQueuedSessionCount())
    {
        return;
    }

    _lastFreeAltLogins = getMSTime();
    uint32 loginsLeft = std::max<uint32>(1, sPlayerbotAIConfig.RandomBotMaxLoginsPerSecond);
    for (uint32 const alt : _freeAlts)
    {
        if (IsLoggingIn(alt) || GetEventValue(alt, "login error"))
        {
            continue;
        }

        AddPlayerBot(ObjectGuid::Create<HighGuid::Player>(alt), 0);
        if (!--loginsLeft)
        {
            break;
        }
    }
}

bool RandomPlayerbotMgr::ChangeFreeAlt(ObjectGuid guid)
{
    constexpr uint32 FOREVER = 0;
    uint32 const character = guid.GetCounter();
    bool const isFree = !_freeAlts.contains(character);
    SetEventValue(character, "always", isFree ? ALWAYS_ONLINE : NOT_ALWAYS_ONLINE, FOREVER);
    if (isFree)
    {
        _freeAlts.insert(character);
    }
    else
    {
        LogoutPlayerBot(guid);
        _freeAlts.erase(character);
    }

    return isFree;
}

void RandomPlayerbotMgr::DeleteStoredEvents(ObjectGuid::LowType character)
{
    _freeAlts.erase(character);
    {
        std::lock_guard<std::mutex> guard(_eventCacheLock);
        eventCache.erase(character);
    }

    PlayerbotsDatabase.Execute("DELETE FROM playerbots_random_bots WHERE owner = 0 AND bot = {}", character);
}

void RandomPlayerbotMgr::LoadFreeAlts()
{
    // After a reload some no longer belong to them. They log out before anything treats them as a random bot.
    if (!sPlayerbotAIConfig.AlwaysOnlineAlts)
    {
        for (uint32 const character : _freeAlts)
        {
            LogoutPlayerBot(ObjectGuid::Create<HighGuid::Player>(character));
        }

        _freeAlts.clear();
        return;
    }

    std::unordered_set<uint32> const before = std::exchange(_freeAlts, {});

    auto const add = [this](ObjectGuid guid)
    {
        uint32 const accountId = sCharacterCache->GetCharacterAccountIdByGuid(guid);
        if (accountId && !sPlayerbotAIConfig.IsInRandomAccountList(accountId))
        {
            _freeAlts.insert(guid.GetCounter());
        }
    };

    for (std::string name : sPlayerbotAIConfig.AlwaysOnlineAltsCharacters)
    {
        if (normalizePlayerName(name))
        {
            add(sCharacterCache->GetCharacterGuidByName(name));
        }
    }

    for (std::string const& account : sPlayerbotAIConfig.AlwaysOnlineAltsAccounts)
    {
        uint32 const accountId = AccountMgr::GetId(account);
        QueryResult result =
            accountId ? CharacterDatabase.Query("SELECT guid FROM characters WHERE account = {}", accountId) : nullptr;
        if (!result)
        {
            continue;
        }

        do
        {
            add(ObjectGuid::Create<HighGuid::Player>(result->Fetch()->Get<uint32>()));
        } while (result->NextRow());
    }

    // What the players chose with ".playerbots bot always" comes before the settings.
    {
        std::lock_guard<std::mutex> guard(_eventCacheLock);
        for (auto const& [character, cache] : eventCache)
        {
            auto const choice = cache.events.find("always");
            if (choice == cache.events.end())
            {
                continue;
            }

            if (choice->second.value == ALWAYS_ONLINE)
            {
                add(ObjectGuid::Create<HighGuid::Player>(character));
            }
            else
            {
                _freeAlts.erase(character);
            }
        }
    }

    for (uint32 const character : before)
    {
        if (!_freeAlts.contains(character))
        {
            LogoutPlayerBot(ObjectGuid::Create<HighGuid::Player>(character));
        }
    }

    LOG_INFO("playerbots", "{} characters of players are in the world as bots while their player is away.",
             _freeAlts.size());
}

// Assigns accounts as RNDbot accounts (type 1) based on MaxRandomBots, and assigns accounts as AddClass
// accounts (type 2) based AddClass.AccountPoolSize. Type 1 and 2 assignments are permenant, unless MaxRandomBots
// or AddClass.AccountPoolSize are set to 0. If so, their associated accounts will be unassigned (type 0)
void RandomPlayerbotMgr::AssignAccountTypes()
{
    LOG_INFO("playerbots", "Assigning account types for random bot accounts...");

    // Clear existing filtered lists
    rndBotTypeAccounts.clear();
    addClassTypeAccounts.clear();

    // First, get ALL randombot accounts from the database
    std::vector<uint32> const allRandomBotAccounts = RandomPlayerbotFactory::FindBotAccounts();

    LOG_INFO("playerbots", "Found {} total randombot accounts in database", allRandomBotAccounts.size());

    // Check existing assignments
    PlayerbotsDatabasePreparedStatement* assignmentsStmt =
        PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_SEL_ACCOUNT_TYPE);
    PreparedQueryResult existingAssignments = PlayerbotsDatabase.Query(assignmentsStmt);
    std::map<uint32, uint8> currentAssignments;

    if (existingAssignments)
    {
        do
        {
            Field* fields = existingAssignments->Fetch();
            uint32 accountId = fields[0].Get<uint32>();
            uint8 accountType = fields[1].Get<uint8>();
            if (std::find(allRandomBotAccounts.begin(), allRandomBotAccounts.end(), accountId) !=
                allRandomBotAccounts.end())
            {
                currentAssignments[accountId] = accountType;
            }
        } while (existingAssignments->NextRow());
    }

    // Mark ALL randombot accounts as unassigned if not already assigned
    for (uint32 accountId : allRandomBotAccounts)
    {
        if (currentAssignments.find(accountId) == currentAssignments.end())
        {
            PlayerbotsDatabasePreparedStatement* stmt =
                PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_INS_ACCOUNT_TYPE);
            stmt->SetData(0, accountId);
            stmt->SetData(1, uint8(0));
            PlayerbotsDatabase.DirectExecute(stmt);
            currentAssignments[accountId] = 0;
        }
    }

    // Calculate needed RNDbot accounts
    uint32 neededRndBotAccounts = 0;
    if (sPlayerbotAIConfig.MaxRandomBots > 0)
    {
        int divisor = RandomPlayerbotFactory::CalculateAvailableCharsPerAccount();
        int maxBots = sPlayerbotAIConfig.MaxRandomBots;

        // Calculate base accounts needed for RNDbots, ensuring round up for maxBots not cleanly divisible by the
        // divisor
        neededRndBotAccounts = (maxBots + divisor - 1) / divisor;
    }

    // Count existing assigned accounts
    uint32 existingRndBotAccounts = 0;
    uint32 existingAddClassAccounts = 0;

    for (auto const& [accountId, accountType] : currentAssignments)
    {
        if (accountType == 1)
        {
            existingRndBotAccounts++;
        }
        else if (accountType == 2)
        {
            existingAddClassAccounts++;
        }
    }

    // Assign RNDbot accounts from lowest position if needed
    if (existingRndBotAccounts < neededRndBotAccounts)
    {
        uint32 toAssign = neededRndBotAccounts - existingRndBotAccounts;
        uint32 assigned = 0;

        for (uint32 i = 0; i < allRandomBotAccounts.size() && assigned < toAssign; i++)
        {
            uint32 accountId = allRandomBotAccounts[i];
            if (currentAssignments[accountId] == 0)  // Unassigned
            {
                PlayerbotsDatabasePreparedStatement* stmt =
                    PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_UPD_ACCOUNT_TYPE);
                stmt->SetData(0, uint8(1));
                stmt->SetData(1, accountId);
                PlayerbotsDatabase.DirectExecute(stmt);
                currentAssignments[accountId] = 1;
                assigned++;
            }
        }

        if (assigned < toAssign)
        {
            LOG_ERROR("playerbots",
                      "Not enough unassigned accounts to fulfill RNDbot requirements. Need {} more accounts.",
                      toAssign - assigned);
        }
    }

    // Assign AddClass accounts from highest position if needed
    uint32 neededAddClassAccounts = sPlayerbotAIConfig.AddClassAccountPoolSize;

    if (existingAddClassAccounts < neededAddClassAccounts)
    {
        uint32 toAssign = neededAddClassAccounts - existingAddClassAccounts;
        uint32 assigned = 0;

        for (size_t idx = allRandomBotAccounts.size(); idx-- > 0 && assigned < toAssign;)
        {
            uint32 accountId = allRandomBotAccounts[idx];
            if (currentAssignments[accountId] == 0)  // Unassigned
            {
                PlayerbotsDatabasePreparedStatement* stmt =
                    PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_UPD_ACCOUNT_TYPE);
                stmt->SetData(0, uint8(2));
                stmt->SetData(1, accountId);
                PlayerbotsDatabase.DirectExecute(stmt);
                currentAssignments[accountId] = 2;
                assigned++;
            }
        }

        if (assigned < toAssign)
        {
            LOG_ERROR("playerbots",
                      "Not enough unassigned accounts to fulfill AddClass requirements. Need {} more accounts.",
                      toAssign - assigned);
        }
    }

    // The numbers of ClassRaceProb need a choice of characters, so all other accounts are for random bots too.
    if (!sPlayerbotAIConfig.ClassRaceProb.empty() && sPlayerbotAIConfig.MaxRandomBots > 0)
    {
        for (auto& [accountId, accountType] : currentAssignments)
        {
            if (accountType == 0)
            {
                PlayerbotsDatabasePreparedStatement* stmt =
                    PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_UPD_ACCOUNT_TYPE);
                stmt->SetData(0, uint8(1));
                stmt->SetData(1, accountId);
                PlayerbotsDatabase.DirectExecute(stmt);
                accountType = 1;
            }
        }
    }

    // Populate filtered account lists with ALL accounts of each type
    for (auto const& [accountId, accountType] : currentAssignments)
    {
        if (accountType == 1)
        {
            rndBotTypeAccounts.push_back(accountId);
        }
        else if (accountType == 2)
        {
            addClassTypeAccounts.push_back(accountId);
        }
    }

    LOG_INFO("playerbots", "Account type assignment complete: {} RNDbot accounts, {} AddClass accounts, {} unassigned",
             rndBotTypeAccounts.size(), addClassTypeAccounts.size(),
             currentAssignments.size() - rndBotTypeAccounts.size() - addClassTypeAccounts.size());
}

bool RandomPlayerbotMgr::IsAddClassAccount(uint32 accountId) const
{
    return std::find(addClassTypeAccounts.begin(), addClassTypeAccounts.end(), accountId) != addClassTypeAccounts.end();
}

// All characters from every RNDbot account.
void RandomPlayerbotMgr::LoadCharacters()
{
    for (uint32 accountId : rndBotTypeAccounts)
    {
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_ACCOUNT_INFO_CHARS);
        stmt->SetData(0, accountId);
        PreparedQueryResult result = CharacterDatabase.Query(stmt);
        if (!result)
        {
            continue;
        }

        do
        {
            Field* fields = result->Fetch();
            CharacterInfo info;
            info.guid = fields[0].Get<uint32>();
            info.rRace = fields[3].Get<uint8>();
            info.rClass = fields[4].Get<uint8>();
            _characters.push_back(info);
        } while (result->NextRow());
    }
}

bool RandomPlayerbotMgr::IsFree(CharacterInfo const& character)
{
    return !currentBots.contains(character.guid) && !GetEventValue(character.guid, "add") &&
           !GetEventValue(character.guid, "login error") && !GetPlayerBot(character.guid) &&
           !ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(character.guid)) &&
           (!sPlayerbotAIConfig.DisableDeathKnightLogin || character.rClass != CLASS_DEATH_KNIGHT);
}

uint32 RandomPlayerbotMgr::CountMissingBotsOfPlayers()
{
    PlayerCircles const circles(players);
    if (circles.IsEmpty())
    {
        return 0;
    }

    uint32 const missing =
        std::count_if(_characters.begin(), _characters.end(), [this, &circles](CharacterInfo const& character)
                      { return circles.HasMember(character.guid) && IsFree(character); });
    if (!missing)
    {
        return 0;
    }

    uint32 const others = std::count_if(currentBots.begin(), currentBots.end(),
                                        [&circles](uint32 bot) { return !circles.HasMember(bot); });
    return std::min(missing, others);
}

// From cmangos (classRaceAllowed), but the numbers count within a side: RandomBotAllianceRatio says how big it is.
std::map<std::pair<uint8, uint8>, int32> RandomPlayerbotMgr::GetClassRacePlaces()
{
    double const maxBots = GetEventValue(0, "bot_count");
    double const totalRatio = sPlayerbotAIConfig.RandomBotAllianceRatio + sPlayerbotAIConfig.RandomBotHordeRatio;
    double const allianceBots = maxBots * sPlayerbotAIConfig.RandomBotAllianceRatio / totalRatio;

    double allianceTotal = 0.0;
    double hordeTotal = 0.0;
    for (auto const& [classAndRace, number] : sPlayerbotAIConfig.ClassRaceProb)
    {
        (IsAlliance(classAndRace.second) ? allianceTotal : hordeTotal) += number;
    }

    std::map<std::pair<uint8, uint8>, int32> places;
    for (auto const& [classAndRace, number] : sPlayerbotAIConfig.ClassRaceProb)
    {
        if (!number)
        {
            continue;
        }

        double const wanted = IsAlliance(classAndRace.second) ? allianceBots * number / allianceTotal
                                                              : (maxBots - allianceBots) * number / hordeTotal;
        // A part of a bot is a chance, so that rare ones are there with few bots too.
        places[classAndRace] = int32(wanted + frand(0.0f, 1.0f));
    }

    for (CharacterInfo const& character : _characters)
    {
        if (currentBots.contains(character.guid))
        {
            --places[{character.rClass, character.rRace}];
        }
    }

    return places;
}

// First the bots in the group or guild of a player who is online (from cmangos), without a look at their faction.
// Then the numbers of ClassRaceProb, when there are any (from cmangos).
// Then it logs-in bots in 4 phases. Phase 1 logs Alliance bots up to how much is expected according to the faction
// ratio, and Phase 2 logs-in the remainder Horde bots to reach the total maxAllowedBotCount. If maxAllowedBotCount is
// not reached after Phase 2, the function goes back to log-in Alliance bots and reach maxAllowedBotCount. This is done
// because not every account is guaranteed 5A/5H bots, so the true ratio might be skewed by a few percentages.
// Finally, Phase 4 is reached if and only if the value of RandomBotAccount.Count is lower than it should.
uint32 RandomPlayerbotMgr::AddRandomBots()
{
    uint32 maxAllowedBotCount = GetEventValue(0, "bot_count");
    static time_t missingBotsTimer = 0;

    if (currentBots.size() < maxAllowedBotCount)
    {
        // Choose all missing bots at once, as in cmangos. LoginBots logs them in, some in each second.
        maxAllowedBotCount -= currentBots.size();

        // Single RNG instance for all shuffling
        std::mt19937 rng(std::chrono::steady_clock::now().time_since_epoch().count());

        // Only need to track the Alliance count, as it's in Phase 1
        uint32 totalRatio = sPlayerbotAIConfig.RandomBotAllianceRatio + sPlayerbotAIConfig.RandomBotHordeRatio;
        uint32 allowedAllianceCount = maxAllowedBotCount * (sPlayerbotAIConfig.RandomBotAllianceRatio) / totalRatio;

        uint32 remainder = maxAllowedBotCount * (sPlayerbotAIConfig.RandomBotAllianceRatio) % totalRatio;

        // Fix #1082: Randomly add one based on reminder
        if (remainder && urand(1, totalRatio) <= remainder)
        {
            allowedAllianceCount++;
        }

        // Shuffle for class balance
        std::vector<CharacterInfo> allCharacters = _characters;
        std::shuffle(allCharacters.begin(), allCharacters.end(), rng);

        // Separate characters by faction for phased login
        std::vector<CharacterInfo> allianceChars;
        std::vector<CharacterInfo> hordeChars;

        for (auto const& charInfo : allCharacters)
        {
            if (!sPlayerbotAIConfig.IsClassRaceAllowed(charInfo.rClass, charInfo.rRace))
            {
                continue;
            }

            if (IsAlliance(charInfo.rRace))
            {
                allianceChars.push_back(charInfo);
            }

            else
            {
                hordeChars.push_back(charInfo);
            }
        }

        // Lambda to handle bot login logic
        auto tryLoginBot = [&](CharacterInfo const& charInfo) -> bool
        {
            if (!IsFree(charInfo))
            {
                return false;
            }

            SetEventValue(charInfo.guid, "add", 1, YEAR);
            currentBots.insert(charInfo.guid);

            return true;
        };

        PlayerCircles const circles(players);
        for (auto const& charInfo : allCharacters)
        {
            if (!maxAllowedBotCount)
            {
                break;
            }

            if (circles.HasMember(charInfo.guid) && tryLoginBot(charInfo))
            {
                maxAllowedBotCount--;
                if (allowedAllianceCount && (IsAlliance(charInfo.rRace) || allowedAllianceCount > maxAllowedBotCount))
                {
                    allowedAllianceCount--;
                }
            }
        }

        if (!sPlayerbotAIConfig.ClassRaceProb.empty())
        {
            std::map<std::pair<uint8, uint8>, int32> places = GetClassRacePlaces();
            for (auto const& charInfo : allCharacters)
            {
                bool const isAlliance = IsAlliance(charInfo.rRace);
                uint32 const allowedOfSide =
                    isAlliance ? allowedAllianceCount : maxAllowedBotCount - allowedAllianceCount;
                int32& placesLeft = places[{charInfo.rClass, charInfo.rRace}];
                if (placesLeft <= 0 || !allowedOfSide || !tryLoginBot(charInfo))
                {
                    continue;
                }

                placesLeft--;
                maxAllowedBotCount--;
                if (isAlliance)
                {
                    allowedAllianceCount--;
                }
            }

            int32 missing = 0;
            for (auto const& [classAndRace, placesLeft] : places)
            {
                missing += std::max(placesLeft, 0);
            }

            static bool isMissingShown = false;
            if (missing && maxAllowedBotCount && !isMissingShown)
            {
                isMissingShown = true;
                LOG_WARN("playerbots",
                         "ClassRaceProb: there are not enough characters for {} bots, others take their place. A "
                         "higher RandomBotAccount.Count makes more.",
                         missing);
            }
        }

        // PHASE 1: Log-in Alliance bots up to allowedAllianceCount
        for (auto const& charInfo : allianceChars)
        {
            if (!allowedAllianceCount)
            {
                break;
            }

            if (tryLoginBot(charInfo))
            {
                maxAllowedBotCount--;
                allowedAllianceCount--;
            }
        }

        // PHASE 2: Log-in Horde bots up to maxAllowedBotCount
        for (auto const& charInfo : hordeChars)
        {
            if (!maxAllowedBotCount)
            {
                break;
            }

            if (tryLoginBot(charInfo))
            {
                maxAllowedBotCount--;
            }
        }

        // PHASE 3: If maxAllowedBotCount wasn't reached, log-in more Alliance bots
        for (auto const& charInfo : allianceChars)
        {
            if (!maxAllowedBotCount)
            {
                break;
            }

            if (tryLoginBot(charInfo))
            {
                maxAllowedBotCount--;
            }
        }

        // PHASE 4: An error is given if maxAllowedBotCount is still not reached
        if (maxAllowedBotCount)
        {
            if (missingBotsTimer == 0)
            {
                missingBotsTimer = time(nullptr);
            }

            if (time(nullptr) - missingBotsTimer >= 10)
            {
                int divisor = RandomPlayerbotFactory::CalculateAvailableCharsPerAccount();
                uint32 moreAccountsNeeded = (maxAllowedBotCount + divisor - 1) / divisor;
                LOG_ERROR(
                    "playerbots",
                    "Can't log-in all the requested bots. Try increasing RandomBotAccount.Count in your conf file.\n"
                    "{} more accounts needed.",
                    moreAccountsNeeded);
                missingBotsTimer = time(nullptr) + HOUR;  // The next message comes after an hour
            }
        }
        else
        {
            missingBotsTimer = 0;  // Reset timer if logins for this interval were successful
        }
    }
    else
    {
        missingBotsTimer = 0;  // Reset timer if there's enough bots
    }

    return currentBots.size();
}

// Whether a randombot can be safely logged out right now for a population downsize. Ineligible Bots are skipped
// and simply get trimmed on a later tick, if they become free and there's still unfulfilled demand for logouts.
bool RandomPlayerbotMgr::IsRemovableBot(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !IsRandomBot(bot))
    {
        return false;
    }

    if (bot->IsInCombat())
    {
        return false;
    }

    // In-flight or mid-teleport.
    if (bot->HasUnitState(UNIT_STATE_IN_FLIGHT) || bot->IsBeingTeleported())
    {
        return false;
    }

    // In a battleground, battlefield (Wintergrasp), arena or any of their queues.
    if (bot->InBattleground() || bot->InBattlefield() || bot->InArena() || bot->InBattlegroundQueue())
    {
        return false;
    }

    // In a dungeon or raid (IsDungeon() covers both).
    if (bot->GetMap()->IsDungeon())
    {
        return false;
    }

    // Controlled by a real player. IsRandomBot is not enough if a real player is logged into a randombot.
    if (PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot))
    {
        // A player would see how it vanishes.
        if (botAI->HasGameClientMaster() || botAI->HasPlayerNearby())
        {
            return false;
        }
    }

    // Grouped with a real player (including a selfbot).
    if (Group* group = bot->GetGroup())
    {
        for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
        {
            Player* member = ref->GetSource();
            if (IsRealPlayer(member) || IsSelfBot(member))
            {
                return false;
            }
        }
    }

    return true;
}

// Logs out randombots when the online population is above the target count for this cycle.
uint32 RandomPlayerbotMgr::RemoveRandomBots(uint32 maxAllowedBotCount)
{
    if (currentBots.size() <= maxAllowedBotCount)
    {
        return 0;
    }

    // The bots in the group or guild of a player go last.
    PlayerCircles const circles(players);
    bool const hasOthers =
        std::any_of(currentBots.begin(), currentBots.end(), [&circles](uint32 bot) { return !circles.HasMember(bot); });
    auto const isKept = [&circles, hasOthers](uint32 bot) { return hasOthers && circles.HasMember(bot); };

    // First the bots that were chosen and are not in the world yet, by chance, so that no side loses more of them.
    std::vector<uint32> offlineBots;
    for (uint32 const bot : currentBots)
    {
        if (!GetPlayerBot(bot) && !IsLoggingIn(bot) && !isKept(bot))
        {
            offlineBots.push_back(bot);
        }
    }

    Acore::Containers::RandomShuffle(offlineBots);
    for (uint32 const bot : offlineBots)
    {
        SetEventValue(bot, "add", 0, 0);
        currentBots.erase(bot);
        if (currentBots.size() <= maxAllowedBotCount)
        {
            return 0;
        }
    }

    // Per-tick cap keeps the downsize gradual: a logout saves the bot.
    uint32 const maxLogouts = std::max<uint32>(1, sPlayerbotAIConfig.RandomBotMaxLoginsPerSecond);
    uint32 toRemove = std::min<uint32>(maxLogouts, currentBots.size() - maxAllowedBotCount);

    // Ineligible bots still count toward their faction, as they keep occupying its share.
    std::vector<ObjectGuid> allianceBots;
    std::vector<ObjectGuid> hordeBots;
    uint32 onlineAlliance = 0;
    uint32 onlineHorde = 0;
    for (auto const& [guid, bot] : playerBots)
    {
        if (!IsRandomBot(bot))
        {
            continue;
        }

        bool isAlliance = IsAlliance(bot->getRace());
        if (isAlliance)
        {
            onlineAlliance++;
        }
        else
        {
            onlineHorde++;
        }

        if (!IsRemovableBot(bot) || isKept(guid.GetCounter()))
        {
            continue;
        }

        if (isAlliance)
        {
            allianceBots.push_back(guid);
        }
        else
        {
            hordeBots.push_back(guid);
        }
    }

    // Each faction is trimmed to its share of the target, so one at or below its share is left alone.
    uint32 totalRatio = sPlayerbotAIConfig.RandomBotAllianceRatio + sPlayerbotAIConfig.RandomBotHordeRatio;
    uint32 keepAlliance = maxAllowedBotCount * sPlayerbotAIConfig.RandomBotAllianceRatio / totalRatio;
    uint32 remainder = maxAllowedBotCount * sPlayerbotAIConfig.RandomBotAllianceRatio % totalRatio;
    if (remainder && urand(1, totalRatio) <= remainder)
    {
        keepAlliance++;
    }
    uint32 keepHorde = maxAllowedBotCount - keepAlliance;

    uint32 removeAlliance = onlineAlliance > keepAlliance ? onlineAlliance - keepAlliance : 0;
    uint32 removeHorde = onlineHorde > keepHorde ? onlineHorde - keepHorde : 0;

    // Never remove more than are actually available in each faction this tick.
    removeAlliance = std::min(removeAlliance, (uint32)allianceBots.size());
    removeHorde = std::min(removeHorde, (uint32)hordeBots.size());

    // Proportional split, so a budget-limited tick does not drain one faction first.
    if (removeAlliance + removeHorde > toRemove)
    {
        uint32 budgetAlliance = toRemove * removeAlliance / (removeAlliance + removeHorde);
        removeAlliance = std::min(removeAlliance, budgetAlliance);
        removeHorde = std::min(removeHorde, toRemove - budgetAlliance);
    }

    // playerBots is ordered by GUID, so without a shuffle the lowest GUIDs would always be the ones logged out.
    std::shuffle(allianceBots.begin(), allianceBots.end(), RandomEngine::Instance());
    std::shuffle(hordeBots.begin(), hordeBots.end(), RandomEngine::Instance());

    std::vector<ObjectGuid> toLogout;
    toLogout.insert(toLogout.end(), allianceBots.begin(), allianceBots.begin() + removeAlliance);
    toLogout.insert(toLogout.end(), hordeBots.begin(), hordeBots.begin() + removeHorde);

    // Reuse the same teardown as the 'add' event expiry path from ProcessBot.
    for (ObjectGuid guid : toLogout)
    {
        uint32 bot = guid.GetCounter();
        SetEventValue(bot, "add", 0, 0);
        currentBots.erase(bot);
        LogoutPlayerBot(guid);
    }

    if (!toLogout.empty())
    {
        LOG_DEBUG("playerbots", "Logged-out {} randombots to match target count of {}", toLogout.size(),
                  maxAllowedBotCount);
    }

    return toLogout.size();
}

// Population target for RandomBotCount.Mode 2: a 24 hour cycle ramping from MinRandomBots at RandomBotCount.MinTime
// up to MaxRandomBots at RandomBotCount.MaxTime, then back down. The target population count is calculated from the
// clock at each interval, so the count is never desynced by a server shutdown/restart.
uint32 RandomPlayerbotMgr::GetScheduledBotCount()
{
    uint32 minCount = sPlayerbotAIConfig.MinRandomBots;
    uint32 maxCount = sPlayerbotAIConfig.MaxRandomBots;

    // No variation if either of the min/max values are equal to each other.
    if (sPlayerbotAIConfig.RandomBotCountMinTime == sPlayerbotAIConfig.RandomBotCountMaxTime || minCount == maxCount)
    {
        return maxCount;
    }

    // Timings are tracked by the second for accurate ramping.
    std::tm localTime = Acore::Time::TimeBreakdown(GameTime::GetGameTime().count());
    uint32 localTimeOfDay = localTime.tm_hour * HOUR + localTime.tm_min * MINUTE + localTime.tm_sec;
    uint32 minCountTime = sPlayerbotAIConfig.RandomBotCountMinTime * HOUR;
    uint32 maxCountTime = sPlayerbotAIConfig.RandomBotCountMaxTime * HOUR;

    // Offsets run forward from minCountTime and wrap, so a maxCountTime earlier in the day needs no separate case.
    uint32 sinceMinCount = (localTimeOfDay + DAY - minCountTime) % DAY;
    uint32 riseDuration = (maxCountTime + DAY - minCountTime) % DAY;
    uint32 fallDuration = DAY - riseDuration;

    uint64 range = maxCount - minCount;  // uint64, for a cursed server with more than 49710 bots.

    if (sinceMinCount < riseDuration)
    {
        return static_cast<uint32>(minCount + range * sinceMinCount / riseDuration);
    }

    return static_cast<uint32>(maxCount - range * (sinceMinCount - riseDuration) / fallDuration);
}

void RandomPlayerbotMgr::LoadBattleMastersCache()
{
    BattleMastersCache.clear();
    BattleMasterSpawnIds.clear();

    LOG_INFO("playerbots", "Loading Battlemasters Cache...");

    QueryResult result = WorldDatabase.Query("SELECT `entry`,`bg_template` FROM `battlemaster_entry`");

    if (!result)
    {
        return;
    }

    std::vector<std::pair<uint32, uint32>> battleMasterEntries;
    do
    {
        Field* fields = result->Fetch();
        uint32 entry = fields[0].Get<uint32>();
        battleMasterEntries.emplace_back(entry, fields[1].Get<uint32>());
        BattleMasterSpawnIds.emplace(entry, 0);
    } while (result->NextRow());

    // Resolve every entry to its first spawn once; 0 marks entries with no static spawn.
    for (auto const& [spawnId, creatureData] : sObjectMgr->GetAllCreatureData())
    {
        auto spawnIt = BattleMasterSpawnIds.find(creatureData.id);
        if (spawnIt != BattleMasterSpawnIds.end() && !spawnIt->second)
        {
            spawnIt->second = spawnId;
        }
    }

    uint32 count = 0;

    for (auto const& [entry, bgTypeId] : battleMasterEntries)
    {
        ++count;

        CreatureTemplate const* bmaster = sObjectMgr->GetCreatureTemplate(entry);
        if (!bmaster)
        {
            continue;
        }

        FactionTemplateEntry const* bmFaction = sFactionTemplateStore.LookupEntry(bmaster->faction);
        uint32 bmFactionId = bmFaction->faction;
        FactionEntry const* bmParentFaction = sFactionStore.LookupEntry(bmFactionId);
        uint32 bmParentTeam = bmParentFaction->team;
        TeamId bmTeam = TEAM_NEUTRAL;
        if (bmParentTeam == 891)
        {
            bmTeam = TEAM_ALLIANCE;
        }

        if (bmFactionId == 189)
        {
            bmTeam = TEAM_ALLIANCE;
        }

        if (bmParentTeam == 892)
        {
            bmTeam = TEAM_HORDE;
        }

        if (bmFactionId == 66)
        {
            bmTeam = TEAM_HORDE;
        }

        BattleMastersCache[bmTeam][BattlegroundTypeId(bgTypeId)].insert(
            BattleMastersCache[bmTeam][BattlegroundTypeId(bgTypeId)].end(), entry);
        LOG_DEBUG("playerbots", "Cached Battlemaster #{} for BG Type {} ({})", entry, bgTypeId,
                  bmTeam == TEAM_ALLIANCE ? "Alliance"
                  : bmTeam == TEAM_HORDE  ? "Horde"
                                          : "Neutral");
    }

    LOG_INFO("playerbots", ">> Loaded {} battlemaster entries", count);
}

/// Reads numbers with commas between them.
std::vector<uint32> parseBrackets(std::string const& str)
{
    std::vector<uint32> brackets;
    std::stringstream ss(str);
    std::string item;

    // A wrong number in the settings is skipped, it must not stop the server.
    while (std::getline(ss, item, ','))
    {
        if (Optional<uint32> const bracket = Acore::StringTo<uint32>(Acore::String::Trim(item)))
        {
            brackets.push_back(*bracket);
        }
    }

    return brackets;
}

void RandomPlayerbotMgr::CheckBgQueue()
{
    if (!BgCheckTimer)
    {
        BgCheckTimer = time(nullptr);
        return;  // Exit immediately after initializing the timer
    }

    if (time(nullptr) < BgCheckTimer)
    {
        return;  // No need to proceed if the current time is less than the timer
    }

    // Update the timer to the current time
    BgCheckTimer = time(nullptr);

    LOG_DEBUG("playerbots", "Checking BG Queue...");

    // Initialize Battleground Data (do not clear here)

    for (int bracket = BG_BRACKET_ID_FIRST; bracket < MAX_BATTLEGROUND_BRACKETS; ++bracket)
    {
        for (int queueType = BATTLEGROUND_QUEUE_AV; queueType < MAX_BATTLEGROUND_QUEUE_TYPES; ++queueType)
        {
            BattlegroundData[queueType][bracket] = BattlegroundInfo();
        }
    }

    // A participant may level past the queue's bracket while waiting or inside the match.
    // Use the bracket assigned by the queue or the instance, never their current level.
    auto getQueueBracket = [&](Player* participant, Battleground* bg, uint8 slot, BattlegroundQueueTypeId queueTypeId,
                               uint32 mapId) -> PvPDifficultyEntry const*
    {
        if (participant->InBattleground() && participant->GetCurrentBattlegroundQueueSlot() == slot)
        {
            return bg ? GetBattlegroundBracketById(mapId, bg->GetBracketId()) : nullptr;
        }

        GroupQueueInfo groupInfo;
        BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(queueTypeId);
        if (!queue.GetPlayerGroupInfoData(participant->GetGUID(), &groupInfo))
        {
            return nullptr;
        }
        return GetBattlegroundBracketById(mapId, BattlegroundBracketId(groupInfo.BracketId));
    };

    // Process real players and populate Battleground Data with player/queue count
    // Opens a queue for bots to join
    for (Player* player : players)
    {
        // Skip player if not currently in a queue
        if (!player->InBattlegroundQueue())
        {
            continue;
        }

        Battleground* bg = player->GetBattleground(true);
        if (bg && bg->GetStatus() == STATUS_WAIT_LEAVE)
        {
            continue;
        }

        TeamId teamId = player->GetTeamId();

        for (uint8 queueType = 0; queueType < PLAYER_MAX_BATTLEGROUND_QUEUES; ++queueType)
        {
            BattlegroundQueueTypeId queueTypeId = player->GetBattlegroundQueueTypeId(queueType);
            if (queueTypeId == BATTLEGROUND_QUEUE_NONE)
            {
                continue;
            }

            // Check if real player is able to create/join this queue
            BattlegroundTypeId bgTypeId = sBattlegroundMgr->BGTemplateId(queueTypeId);
            uint32 mapId = sBattlegroundMgr->GetBattlegroundTemplate(bgTypeId)->GetMapId();
            PvPDifficultyEntry const* pvpDiff = getQueueBracket(player, bg, queueType, queueTypeId, mapId);
            if (!pvpDiff)
            {
                continue;
            }

            // If player is allowed, populate the BattlegroundData with the appropriate level requirements
            BattlegroundBracketId bracketId = pvpDiff->GetBracketId();
            BattlegroundData[queueTypeId][bracketId].minLevel = pvpDiff->minLevel;
            BattlegroundData[queueTypeId][bracketId].maxLevel = pvpDiff->maxLevel;

            // Arena logic
            bool isRated = false;
            if (BattlegroundMgr::BGArenaType(queueTypeId))
            {
                BattlegroundQueue& bgQueue = sBattlegroundMgr->GetBattlegroundQueue(queueTypeId);
                GroupQueueInfo ginfo;

                if (bgQueue.GetPlayerGroupInfoData(player->GetGUID(), &ginfo))
                {
                    isRated = ginfo.IsRated;
                }

                if (bgQueue.IsPlayerInvitedToRatedArena(player->GetGUID()) || (player->InArena() && bg->isRated()))
                {
                    isRated = true;
                }

                if (isRated)
                {
                    BattlegroundData[queueTypeId][bracketId].ratedArenaPlayerCount++;
                }
                else
                {
                    BattlegroundData[queueTypeId][bracketId].skirmishArenaPlayerCount++;
                }
            }
            // BG Logic
            else
            {
                if (teamId == TEAM_ALLIANCE)
                {
                    BattlegroundData[queueTypeId][bracketId].bgAlliancePlayerCount++;
                }
                else
                {
                    BattlegroundData[queueTypeId][bracketId].bgHordePlayerCount++;
                }

                // If a player has joined the BG, update the instance count in BattlegroundData (for consistency)
                if (player->InBattleground() && player->GetCurrentBattlegroundQueueSlot() == queueType)
                {
                    std::vector<uint32>* instanceIds = nullptr;
                    uint32 instanceId = bg->GetInstanceID();

                    instanceIds = &BattlegroundData[queueTypeId][bracketId].bgInstances;
                    if (instanceIds &&
                        std::find(instanceIds->begin(), instanceIds->end(), instanceId) == instanceIds->end())
                    {
                        instanceIds->push_back(instanceId);
                    }

                    BattlegroundData[queueTypeId][bracketId].bgInstanceCount = instanceIds->size();

                    std::vector<uint32>& playerInstances = BattlegroundData[queueTypeId][bracketId].bgPlayerInstances;
                    if (std::find(playerInstances.begin(), playerInstances.end(), instanceId) == playerInstances.end())
                    {
                        playerInstances.push_back(instanceId);
                    }
                    BattlegroundData[queueTypeId][bracketId].bgInstanceCapacity[instanceId] =
                        bg->GetMaxPlayersPerTeam();
                }
            }

            if (!player->IsInvitedForBattlegroundInstance() && !player->InBattleground())
            {
                if (BattlegroundMgr::BGArenaType(queueTypeId))
                {
                    if (isRated)
                    {
                        BattlegroundData[queueTypeId][bracketId].activeRatedArenaQueue = 1;
                    }
                    else
                    {
                        BattlegroundData[queueTypeId][bracketId].activeSkirmishArenaQueue = 1;
                    }
                }
                else
                {
                    BattlegroundData[queueTypeId][bracketId].activeBgQueue = 1;
                }
            }
        }
    }

    // Process player bots
    for (auto& [guid, bot] : playerBots)
    {
        if (!bot || !bot->InBattlegroundQueue() || !bot->IsInWorld() || !IsRandomBot(bot))
        {
            continue;
        }

        Battleground* bg = bot->GetBattleground(true);
        if (bg && bg->GetStatus() == STATUS_WAIT_LEAVE)
        {
            continue;
        }

        TeamId teamId = bot->GetTeamId();

        for (uint8 queueType = 0; queueType < PLAYER_MAX_BATTLEGROUND_QUEUES; ++queueType)
        {
            BattlegroundQueueTypeId queueTypeId = bot->GetBattlegroundQueueTypeId(queueType);
            if (queueTypeId == BATTLEGROUND_QUEUE_NONE)
            {
                continue;
            }

            BattlegroundTypeId bgTypeId = sBattlegroundMgr->BGTemplateId(queueTypeId);
            uint32 mapId = sBattlegroundMgr->GetBattlegroundTemplate(bgTypeId)->GetMapId();
            PvPDifficultyEntry const* pvpDiff = getQueueBracket(bot, bg, queueType, queueTypeId, mapId);
            if (!pvpDiff)
            {
                continue;
            }

            BattlegroundBracketId bracketId = pvpDiff->GetBracketId();
            BattlegroundData[queueTypeId][bracketId].minLevel = pvpDiff->minLevel;
            BattlegroundData[queueTypeId][bracketId].maxLevel = pvpDiff->maxLevel;

            if (BattlegroundMgr::BGArenaType(queueTypeId))
            {
                bool isRated = false;
                BattlegroundQueue& bgQueue = sBattlegroundMgr->GetBattlegroundQueue(queueTypeId);
                GroupQueueInfo ginfo;

                if (bgQueue.GetPlayerGroupInfoData(guid, &ginfo))
                {
                    isRated = ginfo.IsRated;
                }

                if (bgQueue.IsPlayerInvitedToRatedArena(guid) || (bot->InArena() && bg->isRated()))
                {
                    isRated = true;
                }

                if (isRated)
                {
                    BattlegroundData[queueTypeId][bracketId].ratedArenaBotCount++;
                }
                else
                {
                    BattlegroundData[queueTypeId][bracketId].skirmishArenaBotCount++;
                }
            }
            else
            {
                if (teamId == TEAM_ALLIANCE)
                {
                    BattlegroundData[queueTypeId][bracketId].bgAllianceBotCount++;
                }
                else
                {
                    BattlegroundData[queueTypeId][bracketId].bgHordeBotCount++;
                }
            }

            if (bot->InBattleground() && bot->GetCurrentBattlegroundQueueSlot() == queueType)
            {
                std::vector<uint32>* instanceIds = nullptr;
                uint32 instanceId = bg->GetInstanceID();
                bool isArena = false;
                bool isRated = false;

                // Arena logic
                if (bot->InArena())
                {
                    isArena = true;
                    if (bg->isRated())
                    {
                        isRated = true;
                        instanceIds = &BattlegroundData[queueTypeId][bracketId].ratedArenaInstances;
                    }
                    else
                    {
                        instanceIds = &BattlegroundData[queueTypeId][bracketId].skirmishArenaInstances;
                    }
                }
                // BG Logic
                else
                {
                    instanceIds = &BattlegroundData[queueTypeId][bracketId].bgInstances;
                    BattlegroundData[queueTypeId][bracketId].bgInstanceCapacity[instanceId] =
                        bg->GetMaxPlayersPerTeam();
                    ++BattlegroundData[queueTypeId][bracketId].bgInstanceBots[instanceId][teamId];
                }

                if (instanceIds &&
                    std::find(instanceIds->begin(), instanceIds->end(), instanceId) == instanceIds->end())
                {
                    instanceIds->push_back(instanceId);
                }

                if (isArena)
                {
                    if (isRated)
                    {
                        BattlegroundData[queueTypeId][bracketId].ratedArenaInstanceCount = instanceIds->size();
                    }
                    else
                    {
                        BattlegroundData[queueTypeId][bracketId].skirmishArenaInstanceCount = instanceIds->size();
                    }
                }
                else
                {
                    BattlegroundData[queueTypeId][bracketId].bgInstanceCount = instanceIds->size();
                }
            }
        }
    }

    // If enabled, wait for all bots to have logged in before queueing for Arena's / BG's
    if (sPlayerbotAIConfig.RandomBotAutoJoinBG && playerBots.size() >= GetMaxAllowedBotCount())
    {
        uint32 randomBotAutoJoinArenaBracket = sPlayerbotAIConfig.RandomBotAutoJoinArenaBracket;
        uint32 randomBotAutoJoinBGRatedArena2v2Count = sPlayerbotAIConfig.RandomBotAutoJoinBGRatedArena2v2Count;
        uint32 randomBotAutoJoinBGRatedArena3v3Count = sPlayerbotAIConfig.RandomBotAutoJoinBGRatedArena3v3Count;
        uint32 randomBotAutoJoinBGRatedArena5v5Count = sPlayerbotAIConfig.RandomBotAutoJoinBGRatedArena5v5Count;

        uint32 randomBotAutoJoinBGICCount = sPlayerbotAIConfig.RandomBotAutoJoinBGICCount;
        uint32 randomBotAutoJoinBGEYCount = sPlayerbotAIConfig.RandomBotAutoJoinBGEYCount;
        uint32 randomBotAutoJoinBGAVCount = sPlayerbotAIConfig.RandomBotAutoJoinBGAVCount;
        uint32 randomBotAutoJoinBGABCount = sPlayerbotAIConfig.RandomBotAutoJoinBGABCount;
        uint32 randomBotAutoJoinBGWSCount = sPlayerbotAIConfig.RandomBotAutoJoinBGWSCount;

        std::vector<uint32> icBrackets = parseBrackets(sPlayerbotAIConfig.RandomBotAutoJoinICBrackets);
        std::vector<uint32> eyBrackets = parseBrackets(sPlayerbotAIConfig.RandomBotAutoJoinEYBrackets);
        std::vector<uint32> avBrackets = parseBrackets(sPlayerbotAIConfig.RandomBotAutoJoinAVBrackets);
        std::vector<uint32> abBrackets = parseBrackets(sPlayerbotAIConfig.RandomBotAutoJoinABBrackets);
        std::vector<uint32> wsBrackets = parseBrackets(sPlayerbotAIConfig.RandomBotAutoJoinWSBrackets);

        // Check both bgInstanceCount / bgInstances.size
        // to help counter against potentional inconsistencies
        auto updateRatedArenaInstanceCount = [&](uint32 queueType, uint32 bracket, uint32 minCount)
        {
            if (BattlegroundData[queueType][bracket].activeRatedArenaQueue == 0 &&
                BattlegroundData[queueType][bracket].ratedArenaInstanceCount < minCount &&
                BattlegroundData[queueType][bracket].ratedArenaInstances.size() < minCount)
            {
                BattlegroundData[queueType][bracket].activeRatedArenaQueue = 1;
            }
        };

        auto updateBGInstanceCount = [&](uint32 queueType, std::vector<uint32> brackets, uint32 minCount)
        {
            for (uint32 bracket : brackets)
            {
                BattlegroundData[queueType][bracket].bgAutoJoinTarget = minCount;
                if (BattlegroundData[queueType][bracket].activeBgQueue == 0 &&
                    BattlegroundData[queueType][bracket].bgInstanceCount < minCount &&
                    BattlegroundData[queueType][bracket].bgInstances.size() < minCount)
                {
                    BattlegroundData[queueType][bracket].activeBgQueue = 1;
                }
            }
        };

        // Update rated arena instance counts
        updateRatedArenaInstanceCount(BATTLEGROUND_QUEUE_2v2, randomBotAutoJoinArenaBracket,
                                      randomBotAutoJoinBGRatedArena2v2Count);
        updateRatedArenaInstanceCount(BATTLEGROUND_QUEUE_3v3, randomBotAutoJoinArenaBracket,
                                      randomBotAutoJoinBGRatedArena3v3Count);
        updateRatedArenaInstanceCount(BATTLEGROUND_QUEUE_5v5, randomBotAutoJoinArenaBracket,
                                      randomBotAutoJoinBGRatedArena5v5Count);

        // Update battleground instance counts
        updateBGInstanceCount(BATTLEGROUND_QUEUE_IC, icBrackets, randomBotAutoJoinBGICCount);
        updateBGInstanceCount(BATTLEGROUND_QUEUE_EY, eyBrackets, randomBotAutoJoinBGEYCount);
        updateBGInstanceCount(BATTLEGROUND_QUEUE_AV, avBrackets, randomBotAutoJoinBGAVCount);
        updateBGInstanceCount(BATTLEGROUND_QUEUE_AB, abBrackets, randomBotAutoJoinBGABCount);
        updateBGInstanceCount(BATTLEGROUND_QUEUE_WS, wsBrackets, randomBotAutoJoinBGWSCount);
    }

    LogBattlegroundInfo();
}

void RandomPlayerbotMgr::LogBattlegroundInfo()
{
    for (auto const& queueTypePair : BattlegroundData)
    {
        uint8 queueType = queueTypePair.first;

        BattlegroundQueueTypeId queueTypeId = BattlegroundQueueTypeId(queueType);

        if (uint8 type = BattlegroundMgr::BGArenaType(queueTypeId))
        {
            for (auto const& bracketIdPair : queueTypePair.second)
            {
                auto& bgInfo = bracketIdPair.second;
                if (bgInfo.minLevel == 0)
                {
                    continue;
                }
                LOG_INFO("playerbots",
                         "ARENA:{} {}: Player (Skirmish:{}, Rated:{}) Bots (Skirmish:{}, Rated:{}) Total (Skirmish:{} "
                         "Rated:{}), Instances (Skirmish:{} Rated:{})",
                         type == ARENA_TYPE_2v2   ? "2v2"
                         : type == ARENA_TYPE_3v3 ? "3v3"
                                                  : "5v5",
                         std::to_string(bgInfo.minLevel) + "-" + std::to_string(bgInfo.maxLevel),
                         bgInfo.skirmishArenaPlayerCount, bgInfo.ratedArenaPlayerCount, bgInfo.skirmishArenaBotCount,
                         bgInfo.ratedArenaBotCount, bgInfo.skirmishArenaPlayerCount + bgInfo.skirmishArenaBotCount,
                         bgInfo.ratedArenaPlayerCount + bgInfo.ratedArenaBotCount, bgInfo.skirmishArenaInstanceCount,
                         bgInfo.ratedArenaInstanceCount);
            }
            continue;
        }

        BattlegroundTypeId bgTypeId = BattlegroundMgr::BGTemplateId(queueTypeId);
        std::string _bgType;
        switch (bgTypeId)
        {
            case BATTLEGROUND_AV:
                _bgType = "AV";
                break;
            case BATTLEGROUND_WS:
                _bgType = "WSG";
                break;
            case BATTLEGROUND_AB:
                _bgType = "AB";
                break;
            case BATTLEGROUND_EY:
                _bgType = "EotS";
                break;
            case BATTLEGROUND_RB:
                _bgType = "Random";
                break;
            case BATTLEGROUND_SA:
                _bgType = "SotA";
                break;
            case BATTLEGROUND_IC:
                _bgType = "IoC";
                break;
            default:
                _bgType = "Other";
                break;
        }

        for (auto const& bracketIdPair : queueTypePair.second)
        {
            auto& bgInfo = bracketIdPair.second;
            if (bgInfo.minLevel == 0)
            {
                continue;
            }

            LOG_INFO("playerbots",
                     "BG:{} {}: Player ({}:{}) Bot ({}:{}) Total (A:{} H:{}), Instances {}, Active Queue: {}", _bgType,
                     std::to_string(bgInfo.minLevel) + "-" + std::to_string(bgInfo.maxLevel),
                     bgInfo.bgAlliancePlayerCount, bgInfo.bgHordePlayerCount, bgInfo.bgAllianceBotCount,
                     bgInfo.bgHordeBotCount, bgInfo.bgAlliancePlayerCount + bgInfo.bgAllianceBotCount,
                     bgInfo.bgHordePlayerCount + bgInfo.bgHordeBotCount, bgInfo.bgInstanceCount, bgInfo.activeBgQueue);
        }
    }
    LOG_DEBUG("playerbots", "BG Queue check finished");
}

void RandomPlayerbotMgr::CheckLfgQueue()
{
    if (!LfgCheckTimer || time(nullptr) > (LfgCheckTimer + 30))
    {
        LfgCheckTimer = time(nullptr);
    }

    LOG_DEBUG("playerbots", "Checking LFG Queue...");

    // Clear LFG list
    LfgDungeons[TEAM_ALLIANCE].clear();
    LfgDungeons[TEAM_HORDE].clear();

    for (std::vector<Player*>::iterator i = players.begin(); i != players.end(); ++i)
    {
        Player* player = *i;
        if (!player || !player->IsInWorld())
        {
            continue;
        }

        Group* group = player->GetGroup();
        ObjectGuid guid = group ? group->GetGUID() : player->GetGUID();

        lfg::LfgState gState = sLFGMgr->GetState(guid);
        if (gState != lfg::LFG_STATE_NONE && gState < lfg::LFG_STATE_DUNGEON)
        {
            lfg::LfgDungeonSet const& dList = sLFGMgr->GetSelectedDungeons(player->GetGUID());
            for (lfg::LfgDungeonSet::const_iterator itr = dList.begin(); itr != dList.end(); ++itr)
            {
                lfg::LFGDungeonData const* dungeon = sLFGMgr->GetLFGDungeon(*itr);
                if (!dungeon)
                {
                    continue;
                }

                LfgDungeons[player->GetTeamId()].push_back(dungeon->id);
            }
        }
    }

    LOG_DEBUG("playerbots", "LFG Queue check finished");
}

// Init.SyncLevelWithPlayers
constexpr uint32 MAX_LEVELS_ABOVE_PLAYERS = 3;
constexpr uint32 MAX_LEVELS_BELOW_PLAYERS = 3;

void RandomPlayerbotMgr::CheckPlayers()
{
    if (!PlayersCheckTimer || time(nullptr) > (PlayersCheckTimer + 60))
    {
        PlayersCheckTimer = time(nullptr);
    }

    LOG_INFO("playerbots", "Checking Players...");

    // As in cmangos up and down: the highest player who is online now.
    uint32 newLevel = 0;
    for (std::vector<Player*>::iterator i = players.begin(); i != players.end(); ++i)
    {
        Player* player = *i;

        if (player->IsGameMaster())
        {
            continue;
        }

        // if (player->GetSession()->GetSecurity() > SEC_PLAYER)
        //     continue;

        newLevel = std::max<uint32>(newLevel, player->GetLevel());
    }

    // A game master can have a higher one.
    newLevel = std::min(newLevel, sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL));

    // Without a player the last one counts.
    if (newLevel)
    {
        playersLevel = newLevel + MAX_LEVELS_ABOVE_PLAYERS;
    }

    LOG_INFO("playerbots", "Max player level is {}, max bot level set to {}", newLevel, playersLevel);
}

void RandomPlayerbotMgr::ScheduleTeleport(uint32 bot, uint32 time)
{
    if (!time)
    {
        time = 60 + urand(sPlayerbotAIConfig.RandomBotUpdateInterval, sPlayerbotAIConfig.RandomBotUpdateInterval * 3);
    }

    SetEventValue(bot, "teleport", 1, time);
}

bool RandomPlayerbotMgr::ProcessBot(uint32 bot)
{
    ObjectGuid botGUID = ObjectGuid::Create<HighGuid::Player>(bot);
    Player* player = GetPlayerBot(botGUID);
    PlayerbotAI* botAI = player ? GET_PLAYERBOT_AI(player) : nullptr;

    uint32 isValid = GetEventValue(bot, "add");
    if (!isValid)
    {
        if (!player || !player->GetGroup())
        {
            if (player)
            {
                LOG_DEBUG("playerbots", "Bot #{} {}:{} <{}>: log out", bot, IsAlliance(player->getRace()) ? "A" : "H",
                          player->GetLevel(), player->GetName().c_str());
            }
            else
            {
                LOG_DEBUG("playerbots", "Bot #{}: log out", bot);
            }

            SetEventValue(bot, "add", 0, 0);
            currentBots.erase(bot);

            if (player)
            {
                LogoutPlayerBot(botGUID);
            }
        }

        return false;
    }

    uint32 randomTime;
    if (!player)
    {
        AddPlayerBot(botGUID, 0);
        if (!IsLoggingIn(bot))
        {
            OnPlayerLoginError(bot);
            return false;
        }

        // As in cmangos: a new level, items and a teleport come with the first update, some minutes after the login.
        // Each bot has its own moment, so they do not come for all bots at once.
        randomTime = urand(sPlayerbotAIConfig.MinRandomBotReviveTime, sPlayerbotAIConfig.MaxRandomBotReviveTime);
        SetEventValue(bot, "update", 1, randomTime);

        return true;
    }

    // Its turn comes again. A bot that is being teleported would get a new level, but not go to its area.
    if (!player->IsInWorld() || player->IsBeingTeleported() || player->GetSession()->IsLoggingOut())
    {
        return false;
    }

    if (player->GetGroup() || player->HasUnitState(UNIT_STATE_IN_FLIGHT))
    {
        return false;
    }

    // A new bot gets its first level right after the fight, and not at its next turn.
    if (IsNewBot(player) && player->IsInCombat())
    {
        return false;
    }

    uint32 update = GetEventValue(bot, "update");
    if (!update)
    {
        if (botAI)
        {
            botAI->GetAiObjectContext()->GetValue<bool>("random bot update")->Set(true);
        }

        bool update = true;
        if (botAI)
        {
            // botAI->GetAiObjectContext()->GetValue<bool>("random bot update")->Set(true);
            if (!sRandomPlayerbotMgr.IsRandomBot(player))
            {
                update = false;
            }

            if (player->GetGroup() && botAI->GetGroupLeader())
            {
                PlayerbotAI* groupLeaderBotAI = GET_PLAYERBOT_AI(botAI->GetGroupLeader());
                if (!groupLeaderBotAI || IsSelfBot(botAI->GetGroupLeader()))
                {
                    update = false;
                }
            }

            // Not while a player can see it (cmangos).
            if (botAI->HasPlayerNearby())
            {
                update = false;
            }
        }

        if (update)
        {
            _isHeavyUpdate = ProcessBot(player);
        }

        // The rhythm of cmangos: 1 to 25 minutes. With 3000 bots that is 4 updates in a second. A bot that is dead, or
        // waits for its first level, has its next turn after 1 to 5 minutes.
        uint32 const calm = player->isDead() || IsNewBot(player) ? 1 : 5;
        randomTime = urand(sPlayerbotAIConfig.MinRandomBotReviveTime, sPlayerbotAIConfig.MaxRandomBotReviveTime * calm);
        SetEventValue(bot, "update", 1, randomTime);

        return true;
    }

    return false;
}

bool RandomPlayerbotMgr::ProcessBot(Player* bot)
{
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (!botAI)
    {
        return false;
    }

    if (bot->InBattleground())
    {
        return false;
    }

    if (bot->InBattlegroundQueue())
    {
        return false;
    }

    uint32 botId = bot->GetGUID().GetCounter();

    // if death revive
    if (bot->isDead())
    {
        // The mark belongs to one death. Otherwise a bot that came back to life by itself is revived at once, without
        // the time to run to its corpse, when it dies again.
        Corpse const* corpse = bot->GetCorpse();
        uint32 const death = corpse ? uint32(corpse->GetGhostTime()) : 1;
        if (GetEventValue(botId, "dead") != death)
        {
            uint32 randomTime =
                urand(sPlayerbotAIConfig.MinRandomBotReviveTime, sPlayerbotAIConfig.MaxRandomBotReviveTime);
            LOG_DEBUG("playerbots", "Mark bot {} as dead, will be revived in {}s.", bot->GetName().c_str(), randomTime);
            SetEventValue(botId, "dead", death, DAY);
            SetEventValue(botId, "revive", 1, randomTime);
            return false;
        }

        if (!GetEventValue(botId, "revive"))
        {
            Revive(bot);
            return true;
        }

        return false;
    }

    // leave group if leader is rndbot
    Group* group = bot->GetGroup();
    if (group && !group->isLFGGroup() && IsRandomBot(group->GetLeader()) && !PlayerbotAI::HasPlayer(group))
    {
        botAI->LeaveOrDisbandGroup();
        LOG_INFO("playerbots", "Bot {} remove from group since leader is random bot.", bot->GetName().c_str());
    }

    // A bot that travels, quests or rides a transport is busy: a teleport here throws its status away.
    bool const idleBot = !bot->GetTransport() && botAI->rpgInfo.HasNothingToDo();

    // From cmangos: a bot that is too far above or below the players gets a new level. Not with the level brackets,
    // which decide it then. The lowest level that the bot can have is never too high.
    uint32 lowest = sPlayerbotAIConfig.RandomBotMinLevel;
    if (bot->getClass() == CLASS_DEATH_KNIGHT)
    {
        lowest = std::max(lowest, sWorld->getIntConfig(CONFIG_START_HEROIC_PLAYER_LEVEL));
    }

    bool const isFree = idleBot && !bot->GetGroup() && !botAI->IsInRealGuild();
    if (sPlayerbotAIConfig.InitSyncLevelWithPlayers && isFree && !players.empty() && playersLevel &&
        !sPlayerbotAIConfig.InitDisableRandomLevels && !RandomBotLevelMgr::instance().GetLevelForNewBot(bot) &&
        (bot->GetLevel() > std::max(playersLevel, lowest) ||
         bot->GetLevel() + MAX_LEVELS_ABOVE_PLAYERS + MAX_LEVELS_BELOW_PLAYERS < playersLevel))
    {
        LOG_DEBUG("playerbots", "Bot #{} <{}>: level {} does not fit to the players", botId, bot->GetName(),
                  bot->GetLevel());
        RandomizeFirst(bot);
        return true;
    }

    // As in cmangos: level, equipment and items come once. After that a bot earns its things itself. A new bot is on
    // its first quest by now, and does not wait until it has nothing to do.
    if (IsNewBot(bot) && !botAI->IsInRealGuild())
    {
        RandomizeFirst(bot);
        LOG_DEBUG("playerbots", "Bot #{} {}:{} <{}>: first level", botId, bot->GetTeamId() == TEAM_ALLIANCE ? "A" : "H",
                  bot->GetLevel(), bot->GetName());
        return true;
    }

    if (idleBot && !GetEventValue(botId, "teleport"))
    {
        LOG_DEBUG("playerbots", "Bot #{} <{}>: teleport for level and refresh", botId, bot->GetName());
        Refresh(bot);
        RandomTeleportForLevel(bot);
        ScheduleTeleport(botId, urand(sPlayerbotAIConfig.MinRandomBotTeleportInterval,
                                      sPlayerbotAIConfig.MaxRandomBotTeleportInterval));
        return true;
    }

    return false;
}

void RandomPlayerbotMgr::Revive(Player* player)
{
    uint32 bot = player->GetGUID().GetCounter();

    // LOG_INFO("playerbots", "Bot {} revived", player->GetName().c_str());
    SetEventValue(bot, "dead", 0, 0);
    SetEventValue(bot, "revive", 0, 0);

    Refresh(player);
    RandomTeleportGrindForLevel(player);
}

/// From cmangos: twice as far is half the chance, also over ships and portals. So a bot mostly stays in its part of the
/// world, where its quests are.
static void SortByChance(std::vector<WorldPosition>& places, WorldPosition from)
{
    constexpr float NEAR = 1000.0f;
    std::vector<std::pair<float, WorldPosition>> lots;
    lots.reserve(places.size());
    // The smallest one wins: a random time whose average grows with the distance.
    for (WorldPosition& place : places)
    {
        lots.emplace_back(-std::log(std::max(rand_norm(), 1e-9)) * std::max(from.distance(place), NEAR), place);
    }

    std::ranges::sort(lots, {}, &std::pair<float, WorldPosition>::first);
    std::ranges::transform(lots, places.begin(), &std::pair<float, WorldPosition>::second);
}

void RandomPlayerbotMgr::RandomTeleport(Player* bot, std::vector<WorldLocation>& locs, bool hearth)
{
    // The search looks at water, areas and heights on other maps. Their doors, chests and lifts can change meanwhile.
    if (!WorldThread::IsCurrent())
    {
        if (PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot))
        {
            botAI->RunInWorldThread([this, locs, hearth](Player* bot) mutable { RandomTeleport(bot, locs, hearth); });
        }

        return;
    }

    // ignore when alrdy teleported or not in the world yet.
    if (bot->IsBeingTeleported() || !bot->IsInWorld())
    {
        return;
    }

    // no teleport / movement update when rooted.
    if (bot->IsRooted())
    {
        return;
    }

    // ignore when in queue for battle grounds.
    if (bot->InBattlegroundQueue())
    {
        return;
    }

    // ignore when in battle grounds or arena.
    if (bot->InBattleground() || bot->InArena())
    {
        return;
    }

    // ignore when in group (e.g. world, dungeons, raids) and leader is not a player.
    if (bot->GetGroup() && !bot->GetGroup()->IsLeader(bot->GetGUID()))
    {
        return;
    }

    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (botAI)
    {
        // ignore when in when taxi with boat/zeppelin and has players nearby
        if (bot->HasUnitMovementFlag(MOVEMENTFLAG_ONTRANSPORT) && bot->HasUnitState(UNIT_STATE_IGNORE_PATHFINDING) &&
            botAI->HasPlayerNearby())
        {
            return;
        }
    }

    if (locs.empty())
    {
        LOG_DEBUG("playerbots", "Cannot teleport bot {} - no locations available", bot->GetName().c_str());
        return;
    }

    std::vector<WorldPosition> tlocs;
    for (auto& loc : locs)
    {
        tlocs.push_back(WorldPosition(loc));
    }
    std::erase_if(tlocs, [](WorldLocation const& loc) { return !TravelMgr::IsContinent(loc.GetMapId()); });
    if (tlocs.empty())
    {
        LOG_DEBUG("playerbots", "Cannot teleport bot {} - all locations removed by filter", bot->GetName().c_str());
        return;
    }

    PerfMonitorOperation pmo(PERF_MON_RNDBOT, "RandomTeleportByLocations");

    SortByChance(tlocs, WorldPosition(bot));
    for (uint32 i = 0; i < tlocs.size(); i++)
    {
        WorldLocation loc = tlocs[i];

        float x = loc.GetPositionX();
        float y = loc.GetPositionY();
        float z = loc.GetPositionZ();

        Map* map = sMapMgr->FindMap(loc.GetMapId(), 0);
        if (!map)
        {
            continue;
        }

        AreaTableEntry const* zone = sAreaTableStore.LookupEntry(map->GetZoneId(bot->GetPhaseMask(), x, y, z));
        if (!zone)
        {
            continue;
        }

        AreaTableEntry const* area = sAreaTableStore.LookupEntry(map->GetAreaId(bot->GetPhaseMask(), x, y, z));
        if (!area)
        {
            continue;
        }

        // Do not teleport to enemy zones if level is low
        if (zone->team == 4 && bot->GetTeamId() == TEAM_ALLIANCE)
        {
            continue;
        }

        if (zone->team == 2 && bot->GetTeamId() == TEAM_HORDE)
        {
            continue;
        }

        if (map->IsInWater(bot->GetPhaseMask(), x, y, z, bot->GetCollisionHeight()))
        {
            continue;
        }

        float ground = map->GetHeight(bot->GetPhaseMask(), x, y, z + 0.5f);
        if (ground <= INVALID_HEIGHT)
        {
            continue;
        }

        z = 0.05f + ground;

        if (!botAI->StarterLevelDistanceCheck(bot, loc, true))
        {
            continue;
        }

        LocaleConstant const& locale = sWorld->GetDefaultDbcLocale();
        sBotEventCounter.Add(bot, BotEvent::RANDOM_TELEPORT);
        LOG_DEBUG("playerbots",
                  "Random teleporting bot {} (level {}) to Map: {} ({}) Zone: {} ({}) Area: {} ({}) ZoneLevel: {} "
                  "AreaLevel: {} {},{},{} ({}/{} "
                  "locations)",
                  bot->GetName().c_str(), bot->GetLevel(), map->GetId(), map->GetMapName(), zone->ID,
                  zone->area_name[locale], area->ID, area->area_name[locale], zone->area_level, area->area_level, x, y,
                  z, i + 1, tlocs.size());

        // Prevent blink to be detected by visible real players
        if (botAI->HasPlayerNearby(150.0f))
        {
            break;
        }

        // As cmangos: right before the teleport. A bot that stays where it is keeps its home.
        if (hearth)
        {
            bot->SetHomebind(loc, zone->ID);
        }

        botAI->TeleportTo(WorldLocation(loc.GetMapId(), x, y, z, loc.GetOrientation()), true);

        // As cmangos RandomTeleportForLevel: the hearthstone goes to the closest inn. With the old home, it brings the
        // bot back to a place on the other side of the world. TeleportTo can fail, and then the home stays.
        if (!hearth && bot->IsBeingTeleported())
        {
            if (TravelMgr::InnInfo const* inn = sTravelMgr.GetNearestInn(bot, loc))
            {
                bot->SetHomebind(inn->loc, inn->zoneId);
            }
        }

        return;
    }

    // LOG_ERROR("playerbots", "Cannot teleport bot {} - no locations available ({} locations)", bot->GetName().c_str(),
    //           tlocs.size());
}

void RandomPlayerbotMgr::PrepareAddclassCache()
{
    // Using accounts marked as type 2 (AddClass)
    int32 collected = 0;

    for (uint32 accountId : addClassTypeAccounts)
    {
        for (uint8 claz = CLASS_WARRIOR; claz <= CLASS_DRUID; claz++)
        {
            if (claz == 10)
            {
                continue;
            }

            QueryResult results = CharacterDatabase.Query(
                "SELECT guid, race FROM characters "
                "WHERE account = {} AND class = '{}' AND online = 0",
                accountId, claz);

            if (results)
            {
                do
                {
                    Field* fields = results->Fetch();
                    ObjectGuid guid = ObjectGuid(HighGuid::Player, fields[0].Get<uint32>());
                    uint32 race = fields[1].Get<uint32>();
                    bool isAlliance = race == 1 || race == 3 || race == 4 || race == 7 || race == 11;
                    addclassCache[GetTeamClassIdx(isAlliance, claz)].insert(guid);
                    collected++;
                } while (results->NextRow());
            }
        }
    }

    LOG_INFO("playerbots", ">> {} characters collected for addclass command from {} AddClass accounts.", collected,
             addClassTypeAccounts.size());
}

void RandomPlayerbotMgr::LogoutEveryBot()
{
    // Else LoginBots brings them in again.
    _updatesLeft = 0;
    _maxOnlineBots = 0;
    for (Player* player : players)
    {
        if (PlayerbotMgr* playerbotMgr = GET_PLAYERBOT_MGR(player))
        {
            playerbotMgr->LogoutAllBots();
        }
    }

    LogoutAllBots();
    ClearPendingLogins();
}

void RandomPlayerbotMgr::Init()
{
    _characters.clear();
    if (sPlayerbotAIConfig.AddClassCommand)
    {
        sRandomPlayerbotMgr.PrepareAddclassCache();
    }

    if (sPlayerbotAIConfig.RandomBotJoinBG)
    {
        sRandomPlayerbotMgr.LoadBattleMastersCache();
    }

    PlayerbotsDatabasePreparedStatement* stmt =
        PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_DEL_RANDOM_BOTS_BY_EVENT);
    stmt->SetData(0, std::string("add"));
    PlayerbotsDatabase.DirectExecute(stmt);

    LoadEvents();
    LoadFreeAlts();
}

// All events with one search. One by one it took a search for each bot, in the update that chooses the bots.
void RandomPlayerbotMgr::LoadEvents()
{
    std::lock_guard<std::mutex> guard(_eventCacheLock);
    if (QueryResult result = PlayerbotsDatabase.Query(
            "SELECT bot, event, `value`, `time`, validIn, `data` FROM playerbots_random_bots WHERE owner = 0"))
    {
        std::unordered_map<uint32, BotEventCache> loaded;
        do
        {
            Field* fields = result->Fetch();
            CachedEvent e;
            e.value = fields[2].Get<uint32>();
            e.lastChangeTime = fields[3].Get<uint32>();
            e.validIn = fields[4].Get<uint32>();
            e.data = fields[5].Get<std::string>();
            loaded[fields[0].Get<uint32>()].events.emplace(fields[1].Get<std::string>(), std::move(e));
        } while (result->NextRow());

        // From cmangos: the time while the server was off does not count. Else each teleport is due at once.
        uint32 last = 0;
        for (auto const& [bot, cache] : loaded)
        {
            for (auto const& [name, event] : cache.events)
            {
                last = std::max(last, event.lastChangeTime);
            }
        }

        constexpr uint32 MIN_PAUSE = MINUTE;
        uint32 const now = uint32(std::time(nullptr));
        uint32 const pause = last && now > last + MIN_PAUSE ? now - last : 0;
        // Also in the table, else the next start only knows its own pause.
        if (pause)
        {
            PlayerbotsDatabase.Execute(
                "UPDATE playerbots_random_bots SET `time` = `time` + {} WHERE owner = 0 AND `time` <= {}", pause, last);
        }

        for (auto& [bot, cache] : loaded)
        {
            for (auto& [name, event] : cache.events)
            {
                event.lastChangeTime += pause;
            }

            cache.loaded = true;
            if (!eventCache[bot].loaded)
            {
                eventCache[bot] = std::move(cache);
            }
        }
    }

    _areEventsLoaded = true;
}

void RandomPlayerbotMgr::InitArenaTeams()
{
    if (sPlayerbotAIConfig.DeleteRandomBotArenaTeams)
    {
        RandomPlayerbotFactory::DeleteBotArenaTeams();
        return;
    }

    RandomPlayerbotFactory::LoadArenaTeamData();

    LOG_INFO(
        "playerbots", "Bot arena teams: 2v2={}/{}, 3v3={}/{}, 5v5={}/{}",
        RandomPlayerbotFactory::GetBotArenaTeamCount(ARENA_TYPE_2v2), sPlayerbotAIConfig.RandomBotArenaTeam2v2Count,
        RandomPlayerbotFactory::GetBotArenaTeamCount(ARENA_TYPE_3v3), sPlayerbotAIConfig.RandomBotArenaTeam3v3Count,
        RandomPlayerbotFactory::GetBotArenaTeamCount(ARENA_TYPE_5v5), sPlayerbotAIConfig.RandomBotArenaTeam5v5Count);
}

void RandomPlayerbotMgr::RandomTeleportForLevel(Player* bot)
{
    // As in RandomTeleport: the zones of the players are on other maps too.
    if (!WorldThread::IsCurrent())
    {
        if (PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot))
        {
            botAI->RunInWorldThread([this](Player* bot) { RandomTeleportForLevel(bot); });
        }

        return;
    }

    if (bot->InBattleground())
    {
        return;
    }

    // To an inn. Bots go to quests and to a city by themselves.
    std::vector<WorldLocation> locs = sTravelMgr.GetTeleportLocations(bot);

    if (!locs.empty())
    {
        RandomTeleport(bot, locs, false);
    }
}

void RandomPlayerbotMgr::RandomTeleportGrindForLevel(Player* bot)
{
    if (bot->InBattleground())
    {
        return;
    }

    std::vector<WorldLocation> locs = sTravelMgr.GetTeleportLocations(bot);
    LOG_DEBUG("playerbots", "Random teleporting bot {} for level {} ({} locations available)", bot->GetName().c_str(),
              bot->GetLevel(), locs.size());

    RandomTeleport(bot, locs);
}

void RandomPlayerbotMgr::RandomTeleport(Player* bot)
{
    if (bot->InBattleground())
    {
        return;
    }

    PerfMonitorOperation pmo(PERF_MON_RNDBOT, "RandomTeleport");
    RandomTeleportForLevel(bot);
    pmo.Finish();

    Refresh(bot);
}

void RandomPlayerbotMgr::Randomize(Player* bot)
{
    if (bot->InBattleground())
    {
        return;
    }

    if (HasStartLevel(bot))
    {
        RandomizeFirst(bot);
    }
    else
    {
        PlayerbotFactory factory(bot, bot->GetLevel());
        factory.Randomize(true);
    }
}

void RandomPlayerbotMgr::IncreaseLevel(Player* bot)
{
    uint32 maxLevel = sPlayerbotAIConfig.RandomBotMaxLevel;
    if (maxLevel > sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL))
    {
        maxLevel = sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
    }

    PerfMonitorOperation pmo(PERF_MON_RNDBOT, "IncreaseLevel");
    uint32 lastLevel = GetValue(bot, "level");
    uint8 level = bot->GetLevel() + 1;
    if (level > maxLevel)
    {
        level = maxLevel;
    }
    if (lastLevel != level)
    {
        PlayerbotFactory factory(bot, level);
        factory.Randomize(true);
    }
}

void RandomPlayerbotMgr::RandomizeFirst(Player* bot)
{
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (!botAI)
    {
        return;
    }

    uint32 maxLevel = sPlayerbotAIConfig.RandomBotMaxLevel;
    if (maxLevel > sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL))
    {
        maxLevel = sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
    }

    // if lvl sync is enabled, max level is limited by online players lvl
    if (sPlayerbotAIConfig.InitSyncLevelWithPlayers)
    {
        maxLevel = std::max(sPlayerbotAIConfig.RandomBotMinLevel,
                            std::min(playersLevel ? playersLevel : sPlayerbotAIConfig.InitStartingLevel,
                                     sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL)));
    }

    uint32 minLevel = sPlayerbotAIConfig.RandomBotMinLevel;
    if (bot->getClass() == CLASS_DEATH_KNIGHT)
    {
        maxLevel = std::max(maxLevel, sWorld->getIntConfig(CONFIG_START_HEROIC_PLAYER_LEVEL));
        minLevel = std::max(minLevel, sWorld->getIntConfig(CONFIG_START_HEROIC_PLAYER_LEVEL));
    }

    // Not in cmangos, which draws from all levels, and again and again until one fits (ProcessBot).
    constexpr uint32 RANGE = MAX_LEVELS_ABOVE_PLAYERS + MAX_LEVELS_BELOW_PLAYERS;
    if (sPlayerbotAIConfig.InitSyncLevelWithPlayers && !players.empty() && playersLevel > RANGE)
    {
        minLevel = std::min(std::max(minLevel, playersLevel - RANGE), maxLevel);
    }

    PerfMonitorOperation pmo(PERF_MON_RNDBOT, "RandomizeFirst");

    // With the level brackets on: a level that they miss. Otherwise they would have to move the bot again.
    uint32 level = std::min<uint32>(RandomBotLevelMgr::instance().GetLevelForNewBot(bot), maxLevel);
    if (!level)
    {
        // Roll for the top or the bottom of the level range, otherwise land anywhere in between.
        float maxLevelChance = sPlayerbotAIConfig.InitMaxLevelChance;
        float minLevelChance = sPlayerbotAIConfig.InitMinLevelChance;
        uint32 roll = urand(1, 100);

        if (roll <= 100 * maxLevelChance)
        {
            level = maxLevel;
        }
        else if (roll <= 100 * (maxLevelChance + minLevelChance))
        {
            level = minLevel;
        }
        else
        {
            level = urand(minLevel, maxLevel);
        }
    }

    if (sPlayerbotAIConfig.InitDisableRandomLevels)
    {
        // Death knights cannot exist below the heroic starting level.
        if (bot->getClass() == CLASS_DEATH_KNIGHT)
        {
            level =
                std::max(sPlayerbotAIConfig.InitStartingLevel, sWorld->getIntConfig(CONFIG_START_HEROIC_PLAYER_LEVEL));
        }

        else
        {
            level = sPlayerbotAIConfig.InitStartingLevel;
        }
    }

    SetValue(bot, "level", level);
    PlayerbotFactory factory(bot, level);
    factory.Randomize(false);

    // teleport to a random inn for bot level
    botAI->Reset(true);

    if (bot->GetGroup())
    {
        botAI->LeaveOrDisbandGroup();
    }

    pmo.Finish();
    RandomTeleportForLevel(bot);
}

void RandomPlayerbotMgr::Clear(Player* bot)
{
    PlayerbotFactory factory(bot, bot->GetLevel());
    factory.ClearEverything();
}

void RandomPlayerbotMgr::Refresh(Player* bot)
{
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (!botAI)
    {
        return;
    }

    if (bot->isDead())
    {
        bot->ResurrectPlayer(1.0f);
        bot->SpawnCorpseBones();
        botAI->ResetStrategies(false);
    }

    if (bot->InBattleground())
    {
        return;
    }

    LOG_DEBUG("playerbots", "Refreshing bot {} <{}>", bot->GetGUID().ToString().c_str(), bot->GetName().c_str());

    PerfMonitorOperation pmo(PERF_MON_RNDBOT, "Refresh");

    botAI->Reset();

    bot->DurabilityRepairAll(false, 1.0f, false);
    bot->SetFullHealth();
    bot->SetPvP(sWorld->IsPvPRealm());
    PlayerbotFactory factory(bot, bot->GetLevel());
    factory.Refresh();

    if (bot->GetMaxPower(POWER_MANA) > 0)
    {
        bot->SetPower(POWER_MANA, bot->GetMaxPower(POWER_MANA));
    }

    if (bot->GetMaxPower(POWER_ENERGY) > 0)
    {
        bot->SetPower(POWER_ENERGY, bot->GetMaxPower(POWER_ENERGY));
    }

    uint32 money = bot->GetMoney();
    bot->SetMoney(money + 500 * sqrt(urand(1, bot->GetLevel() * 5)));

    if (bot->GetGroup())
    {
        botAI->LeaveOrDisbandGroup();
    }
}

bool RandomPlayerbotMgr::IsRandomBot(Player* bot)
{
    if (bot && GET_PLAYERBOT_AI(bot))
    {
        if (IsSelfBot(bot))
        {
            return false;
        }
    }
    if (bot)
    {
        return IsRandomBot(bot->GetGUID().GetCounter());
    }

    return false;
}

bool RandomPlayerbotMgr::IsRandomBot(ObjectGuid::LowType bot)
{
    if (!currentBots.contains(bot))
    {
        return false;
    }

    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(bot);
    return sPlayerbotAIConfig.IsInRandomAccountList(sCharacterCache->GetCharacterAccountIdByGuid(guid));
}

bool RandomPlayerbotMgr::IsAddclassBot(Player* bot)
{
    if (bot && GET_PLAYERBOT_AI(bot))
    {
        if (IsSelfBot(bot))
        {
            return false;
        }
    }
    if (bot)
    {
        return IsAddclassBot(bot->GetGUID().GetCounter());
    }

    return false;
}

bool RandomPlayerbotMgr::IsAddclassBot(ObjectGuid::LowType bot)
{
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(bot);

    // Check the cache with faction considerations
    for (uint8 claz = CLASS_WARRIOR; claz <= CLASS_DRUID; claz++)
    {
        if (claz == 10)
        {
            continue;
        }

        for (uint8 isAlliance = 0; isAlliance <= 1; isAlliance++)
        {
            if (addclassCache[GetTeamClassIdx(isAlliance, claz)].find(guid) !=
                addclassCache[GetTeamClassIdx(isAlliance, claz)].end())
            {
                return true;
            }
        }
    }

    // If not in cache, check the account type
    return IsAddClassAccount(sCharacterCache->GetCharacterAccountIdByGuid(guid));
}

void RandomPlayerbotMgr::GetBots()
{
    if (!currentBots.empty())
    {
        return;
    }

    PlayerbotsDatabasePreparedStatement* stmt =
        PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_SEL_RANDOM_BOTS_BY_OWNER_AND_EVENT);
    stmt->SetData(0, 0);
    stmt->SetData(1, "add");
    uint32 maxAllowedBotCount = GetEventValue(0, "bot_count");
    if (PreparedQueryResult result = PlayerbotsDatabase.Query(stmt))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 bot = fields[0].Get<uint32>();
            if (GetEventValue(bot, "add"))
            {
                currentBots.insert(bot);
            }

            if (currentBots.size() >= maxAllowedBotCount)
            {
                break;
            }
        } while (result->NextRow());
    }
}

CachedEvent* RandomPlayerbotMgr::FindEvent(uint32 bot, std::string const& event)
{
    BotEventCache& cache = eventCache[bot];

    // A bot that LoadEvents did not find has none.
    if (_areEventsLoaded)
    {
        cache.loaded = true;
    }

    // Load once
    if (!cache.loaded)
    {
        cache.events.clear();

        PlayerbotsDatabasePreparedStatement* stmt =
            PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_SEL_RANDOM_BOTS_BY_OWNER_AND_BOT);
        stmt->SetData(0, 0);
        stmt->SetData(1, bot);

        if (PreparedQueryResult result = PlayerbotsDatabase.Query(stmt))
        {
            do
            {
                Field* fields = result->Fetch();

                CachedEvent e;
                e.value = fields[1].Get<uint32>();
                e.lastChangeTime = fields[2].Get<uint32>();
                e.validIn = fields[3].Get<uint32>();
                e.data = fields[4].Get<std::string>();

                cache.events.emplace(fields[0].Get<std::string>(), std::move(e));
            } while (result->NextRow());
        }

        cache.loaded = true;
    }

    auto it = cache.events.find(event);
    if (it == cache.events.end())
    {
        return nullptr;
    }

    CachedEvent& e = it->second;

    // The spec and the professions of a bot stay.
    static constexpr std::string_view KEPT[] = {"specNo", "specLink", "firstSkill", "secondSkill"};
    if (e.validIn && (NowSeconds() - e.lastChangeTime) >= e.validIn && std::ranges::find(KEPT, event) == std::end(KEPT))
    {
        cache.events.erase(it);
        return nullptr;
    }

    return &e;
}

bool RandomPlayerbotMgr::IsSpecPvp(uint32 bot, uint8 cls)
{
    uint32 stored = GetValue(bot, "specNo");
    if (!stored || stored > MAX_SPECNO)
    {
        return false;
    }

    uint32 specIndex = stored - 1;
    std::string const& name = sPlayerbotAIConfig.PremadeSpecName[cls][specIndex];
    return !name.empty() && name.find("pvp") != std::string::npos;
}

bool RandomPlayerbotMgr::IsSpecCat(uint32 bot)
{
    uint32 const stored = GetValue(bot, "specNo");
    return stored && stored <= MAX_SPECNO &&
           sPlayerbotAIConfig.PremadeSpecName[CLASS_DRUID][stored - 1].starts_with("cat");
}

uint32 RandomPlayerbotMgr::GetEventValue(uint32 bot, std::string const& event)
{
    std::lock_guard<std::mutex> guard(_eventCacheLock);
    if (CachedEvent* e = FindEvent(bot, event))
    {
        return e->value;
    }

    return 0;
}

uint32 RandomPlayerbotMgr::SetEventValue(uint32 bot, std::string const& event, uint32 value, uint32 validIn,
                                         std::string const& data)
{
    PlayerbotsDatabaseTransaction trans = PlayerbotsDatabase.BeginTransaction();

    PlayerbotsDatabasePreparedStatement* stmt =
        PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_DEL_RANDOM_BOTS_BY_OWNER_AND_EVENT);
    stmt->SetData(0, 0);
    stmt->SetData(1, bot);
    stmt->SetData(2, event.c_str());
    trans->Append(stmt);

    if (value)
    {
        stmt = PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_INS_RANDOM_BOTS);
        stmt->SetData(0, 0);
        stmt->SetData(1, bot);
        stmt->SetData(2, NowSeconds());
        stmt->SetData(3, validIn);
        stmt->SetData(4, event.c_str());
        stmt->SetData(5, value);

        if (!data.empty())
        {
            stmt->SetData(6, data.c_str());
        }
        else
        {
            stmt->SetData(6);  // NULL
        }

        trans->Append(stmt);
    }

    PlayerbotsDatabase.CommitTransaction(trans);

    // Update in-memory cache
    std::lock_guard<std::mutex> guard(_eventCacheLock);
    BotEventCache& cache = eventCache[bot];
    cache.loaded = true;

    if (!value)
    {
        cache.events.erase(event);
        return 0;
    }

    CachedEvent& e = cache.events[event];  // create-on-write is OK here
    e.value = value;
    e.lastChangeTime = NowSeconds();
    e.validIn = validIn;
    e.data = data;

    return value;
}

uint32 RandomPlayerbotMgr::GetValue(uint32 bot, std::string const& type)
{
    return GetEventValue(bot, type);
}

uint32 RandomPlayerbotMgr::GetValue(Player* bot, std::string const& type)
{
    return GetValue(bot->GetGUID().GetCounter(), type);
}

void RandomPlayerbotMgr::SetValue(uint32 bot, std::string const& type, uint32 value, std::string const& data)
{
    SetEventValue(bot, type, value, DAY, data);
}

void RandomPlayerbotMgr::SetValue(Player* bot, std::string const& type, uint32 value, std::string const& data)
{
    SetValue(bot->GetGUID().GetCounter(), type, value, data);
}

bool RandomPlayerbotMgr::CanHear(Player* bot, uint32 type, Player* player)
{
    constexpr float RANGE_SAY = 25.0f;
    constexpr float RANGE_YELL = 300.0f;
    switch (type)
    {
        case CHAT_MSG_GUILD:
            return bot->GetGuildId() == player->GetGuildId();
        case CHAT_MSG_SAY:
            return bot->IsWithinDistInMap(player, RANGE_SAY);
        case CHAT_MSG_YELL:
            return bot->IsWithinDistInMap(player, RANGE_YELL);
        default:
            return true;
    }
}

void RandomPlayerbotMgr::HandleCommand(uint32 type, std::string const text, Player* fromPlayer, std::string channelName)
{
    for (PlayerBotMap::const_iterator it = GetPlayerBotsBegin(); it != GetPlayerBotsEnd(); ++it)
    {
        Player* const bot = it->second;
        if (!bot || !CanHear(bot, type, fromPlayer))
        {
            continue;
        }

        if (!channelName.empty())
        {
            if (ChannelMgr* cMgr = ChannelMgr::forTeam(bot->GetTeamId()))
            {
                Channel* chn = cMgr->GetChannel(channelName, bot);
                if (!chn)
                {
                    continue;
                }
            }
        }

        if (PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot))
        {
            botAI->HandleCommand(type, text, fromPlayer);
        }
    }
}

void RandomPlayerbotMgr::OnPlayerLogout(Player* player)
{
    DisablePlayerBot(player->GetGUID());
    PlayerbotsMgr::instance().ForgetMaster(player);
    ForgetPlayer(player);
}

void RandomPlayerbotMgr::ForgetPlayer(Player* player)
{
    RemoveFromPlayerbotsMap(player);
    std::erase(players, player);
}

void RandomPlayerbotMgr::OnBotLoginInternal(Player* const bot)
{
    if (_isBotLogging)
    {
        LOG_INFO("playerbots", "{}/{} Bot {} logged in", playerBots.size(), sRandomPlayerbotMgr.GetMaxAllowedBotCount(),
                 bot->GetName().c_str());

        if (playerBots.size() == sRandomPlayerbotMgr.GetMaxAllowedBotCount())
        {
            _isBotLogging = false;
        }
    }

    // The guild, the arena team and the level of a player's character are not for the server to change.
    if (IsFreeAlt(bot))
    {
        return;
    }

    // Run guild recovery/assignment at login to handle empty guild tables after restart.
    if (sPlayerbotAIConfig.RandomBotGuildCount > 0)
    {
        PlayerbotFactory factory(bot, bot->GetLevel());
        factory.InitGuild();
    }

    RandomPlayerbotFactory::AssignBotToArenaTeam(bot);

    if (sPlayerbotAIConfig.RandomBotFixedLevel)
    {
        bot->SetPlayerFlag(PLAYER_FLAGS_NO_XP_GAIN);
    }
    else
    {
        bot->RemovePlayerFlag(PLAYER_FLAGS_NO_XP_GAIN);
    }
}

void RandomPlayerbotMgr::OnPlayerLogin(Player* player)
{
    for (PlayerBotMap::const_iterator it = GetPlayerBotsBegin(); it != GetPlayerBotsEnd(); ++it)
    {
        Player* const bot = it->second;
        if (player == bot /* || GET_PLAYERBOT_AI(player)*/)  // TEST
        {
            continue;
        }

        // Only its own player leads it (PlayerbotAI::FindNewMaster).
        if (IsFreeAlt(bot))
        {
            continue;
        }

        Group* group = bot->GetGroup();
        if (!group)
        {
            continue;
        }

        for (GroupReference* gref = group->GetFirstMember(); gref; gref = gref->next())
        {
            Player* member = gref->GetSource();
            PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
            if (botAI && member == player && (!botAI->GetMaster() || GET_PLAYERBOT_AI(botAI->GetMaster())))
            {
                if (!bot->InBattleground())
                {
                    botAI->SetMaster(player);
                    botAI->ResetStrategies(true);
                    botAI->TellMaster(PlayerbotTextMgr::instance().GetBotTextOrDefault("hello", "Hello", {}));
                }

                break;
            }
        }
    }

    if (IsRandomBot(player))
    {
        // ObjectGuid::LowType guid = player->GetGUID().GetCounter(); //not used, conditional could be rewritten for
        // simplicity. line marked for removal.
        player->SetPvP(sWorld->IsPvPRealm());
    }
    // Not the character of a player that lives on its own: the bots near it would never pause.
    else if (!_freeAlts.contains(player->GetGUID().GetCounter()) || !player->GetSession()->IsHeadless())
    {
        players.push_back(player);
        LOG_DEBUG("playerbots", "Including non-random bot player {} into random bot update", player->GetName().c_str());
    }
}

// Its login is under way, or it is in the world and OnBotLogin comes in the next update.
bool RandomPlayerbotMgr::IsLoggingIn(uint32 bot) const
{
    ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(bot);
    return botLoading.contains(guid) || ObjectAccessor::FindConnectedPlayer(guid);
}

void RandomPlayerbotMgr::OnPlayerLoginError(uint32 bot)
{
    LOG_ERROR("playerbots", "Bot #{} cannot log in. Another character takes its place for an hour.", bot);
    SetEventValue(bot, "add", 0, 0);
    SetEventValue(bot, "login error", 1, HOUR);  // AddRandomBots takes another character
    currentBots.erase(bot);
}

double RandomPlayerbotMgr::GetBuyMultiplier(Player* bot)
{
    uint32 id = bot->GetGUID().GetCounter();
    uint32 value = GetEventValue(id, "buymultiplier");
    if (!value)
    {
        value = urand(50, 120);
        uint32 validIn = urand(sPlayerbotAIConfig.MinRandomBotsPriceChangeInterval,
                               sPlayerbotAIConfig.MaxRandomBotsPriceChangeInterval);
        SetEventValue(id, "buymultiplier", value, validIn);
    }

    return (double)value / 100.0;
}

double RandomPlayerbotMgr::GetSellMultiplier(Player* bot)
{
    uint32 id = bot->GetGUID().GetCounter();
    uint32 value = GetEventValue(id, "sellmultiplier");
    if (!value)
    {
        value = urand(80, 250);
        uint32 validIn = urand(sPlayerbotAIConfig.MinRandomBotsPriceChangeInterval,
                               sPlayerbotAIConfig.MaxRandomBotsPriceChangeInterval);
        SetEventValue(id, "sellmultiplier", value, validIn);
    }

    return (double)value / 100.0;
}

void RandomPlayerbotMgr::AddTradeDiscount(Player* bot, Player* master, int32 value)
{
    if (!master)
    {
        return;
    }

    uint32 discount = GetTradeDiscount(bot, master);
    int32 result = (int32)discount + value;
    discount = (result < 0 ? 0 : result);

    SetTradeDiscount(bot, master, discount);
}

void RandomPlayerbotMgr::SetTradeDiscount(Player* bot, Player* master, uint32 value)
{
    if (!master)
    {
        return;
    }

    uint32 botId = bot->GetGUID().GetCounter();
    uint32 masterId = master->GetGUID().GetCounter();

    std::ostringstream name;
    name << "trade_discount_" << masterId;
    SetEventValue(botId, name.str(), value, DAY);
}

uint32 RandomPlayerbotMgr::GetTradeDiscount(Player* bot, Player* master)
{
    if (!master)
    {
        return 0;
    }

    uint32 botId = bot->GetGUID().GetCounter();
    uint32 masterId = master->GetGUID().GetCounter();

    std::ostringstream name;
    name << "trade_discount_" << masterId;
    return GetEventValue(botId, name.str());
}

std::string const RandomPlayerbotMgr::HandleRemoteCommand(std::string const request)
{
    std::string::const_iterator pos = std::find(request.begin(), request.end(), ',');
    if (pos == request.end())
    {
        std::ostringstream out;
        out << "invalid request: " << request;
        return out.str();
    }

    std::string const command = std::string(request.begin(), pos);
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(atoi(std::string(pos + 1, request.end()).c_str()));
    Player* bot = GetPlayerBot(guid);
    if (!bot)
    {
        return "invalid guid";
    }

    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (!botAI)
    {
        return "invalid guid";
    }

    return botAI->HandleRemoteCommand(command);
}

CreatureData const* RandomPlayerbotMgr::GetCreatureDataByEntry(uint32 entry)
{
    if (entry != 0)
    {
        for (auto const& itr : sObjectMgr->GetAllCreatureData())
        {
            if (itr.second.id == entry)
            {
                return &itr.second;
            }
        }
    }

    return nullptr;
}

ObjectGuid RandomPlayerbotMgr::GetBattleMasterGUID(Player* bot, BattlegroundTypeId bgTypeId)
{
    ObjectGuid battleMasterGUID = ObjectGuid::Empty;

    TeamId team = bot->GetTeamId();
    std::vector<uint32> Bms;

    for (auto i = std::begin(BattleMastersCache[team][bgTypeId]); i != std::end(BattleMastersCache[team][bgTypeId]);
         ++i)
    {
        Bms.insert(Bms.end(), *i);
    }

    for (auto i = std::begin(BattleMastersCache[TEAM_NEUTRAL][bgTypeId]);
         i != std::end(BattleMastersCache[TEAM_NEUTRAL][bgTypeId]); ++i)
    {
        Bms.insert(Bms.end(), *i);
    }

    if (Bms.empty())
    {
        return battleMasterGUID;
    }

    float dist1 = FLT_MAX;

    for (auto i = begin(Bms); i != end(Bms); ++i)
    {
        CreatureData const* data = nullptr;
        auto spawnIt = BattleMasterSpawnIds.find(*i);
        if (spawnIt == BattleMasterSpawnIds.end())
        {
            data = sRandomPlayerbotMgr.GetCreatureDataByEntry(*i);
        }
        else if (spawnIt->second)
        {
            data = sObjectMgr->GetCreatureData(spawnIt->second);
        }

        if (!data)
        {
            continue;
        }

        Unit* Bm = PlayerbotAI::GetUnit(data);
        if (!Bm)
        {
            continue;
        }

        if (bot->GetMapId() != Bm->GetMapId())
        {
            continue;
        }

        // return first available guid on map if queue from anywhere
        if (!BattlegroundMgr::IsArenaType(bgTypeId))
        {
            battleMasterGUID = Bm->GetGUID();
            break;
        }

        AreaTableEntry const* zone = sAreaTableStore.LookupEntry(Bm->GetZoneId());
        if (!zone)
        {
            continue;
        }

        if (zone->team == 4 && bot->GetTeamId() == TEAM_ALLIANCE)
        {
            continue;
        }

        if (zone->team == 2 && bot->GetTeamId() == TEAM_HORDE)
        {
            continue;
        }

        if (Bm->getDeathState() == DeathState::Dead)
        {
            continue;
        }

        float dist2 = ServerFacade::instance().GetDistance2d(bot, data->posX, data->posY);
        if (dist2 < dist1)
        {
            dist1 = dist2;
            battleMasterGUID = Bm->GetGUID();
        }
    }

    return battleMasterGUID;
}
