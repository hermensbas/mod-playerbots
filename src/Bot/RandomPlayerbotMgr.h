/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RANDOMPLAYERBOTMGR_H
#define PLAYERBOTS_RANDOMPLAYERBOTMGR_H

#include "AsyncCallbackProcessor.h"
#include "DatabaseEnvFwd.h"
#include "GameTime.h"
#include "NewRpgInfo.h"
#include "ObjectGuid.h"
#include "PlayerbotCommandServer.h"
#include "PlayerbotMgr.h"
#include "QueryCallback.h"
#include <algorithm>
#include <array>
#include <mutex>
#include <set>
#include <unordered_set>

struct BattlegroundInfo
{
    std::vector<uint32> bgInstances;
    std::vector<uint32> ratedArenaInstances;
    std::vector<uint32> skirmishArenaInstances;
    uint32 bgInstanceCount = 0;
    uint32 ratedArenaInstanceCount = 0;
    uint32 skirmishArenaInstanceCount = 0;
    uint32 minLevel = 0;
    uint32 maxLevel = 0;
    uint32 activeRatedArenaQueue = 0;     // 0 = Inactive, 1 = Active
    uint32 activeSkirmishArenaQueue = 0;  // 0 = Inactive, 1 = Active
    uint32 activeBgQueue = 0;             // 0 = Inactive, 1 = Active

    // Bots (Arena)
    uint32 ratedArenaBotCount = 0;
    uint32 skirmishArenaBotCount = 0;

    // Bots (Battleground)
    uint32 bgHordeBotCount = 0;
    uint32 bgAllianceBotCount = 0;

    // Players (Arena)
    uint32 ratedArenaPlayerCount = 0;
    uint32 skirmishArenaPlayerCount = 0;

    // Players (Battleground)
    uint32 bgHordePlayerCount = 0;
    uint32 bgAlliancePlayerCount = 0;

    std::vector<uint32> bgPlayerInstances;
    std::map<uint32, uint32> bgInstanceCapacity;
    std::map<uint32, std::array<uint32, 2>> bgInstanceBots;
    uint32 bgAutoJoinTarget = 0;

    uint32 DemandedBgSlotsPerTeam(uint32 queueTeamSize, TeamId team) const
    {
        uint32 slots = activeBgQueue * queueTeamSize;
        uint32 botOnlyCounted = 0;
        for (auto const& [instanceId, capacity] : bgInstanceCapacity)
        {
            if (std::find(bgPlayerInstances.begin(), bgPlayerInstances.end(), instanceId) != bgPlayerInstances.end())
                slots += capacity;
            else if (botOnlyCounted < bgAutoJoinTarget)
            {
                slots += capacity;
                ++botOnlyCounted;
            }
            // a bot-only instance past the auto-join target only counts the bots it already has
            else if (auto bots = bgInstanceBots.find(instanceId); bots != bgInstanceBots.end())
                slots += bots->second[team];
        }
        return slots;
    }
};

class ChatHandler;
class WorldLocation;

struct CachedEvent
{
    uint32 value = 0;
    uint32 lastChangeTime = 0;
    uint32 validIn = 0;
    std::string data;

    bool IsEmpty() const { return !lastChangeTime; }
};

struct BotEventCache
{
    bool loaded = false;
    std::unordered_map<std::string, CachedEvent> events;
};

// https://gist.github.com/bradley219/5373998

class botPIDImpl;
class botPID
{
public:
    // Kp -  proportional gain
    // Ki -  Integral gain
    // Kd -  derivative gain
    // dt -  loop interval time
    // max - maximum value of manipulated variable
    // min - minimum value of manipulated variable
    botPID(double dt, double max, double min, double Kp, double Ki, double Kd);
    void adjust(double Kp, double Ki, double Kd);
    void reset();

    double calculate(double setpoint, double pv);
    ~botPID();

private:
    botPIDImpl* pimpl;
};

class RandomPlayerbotMgr : public PlayerbotHolder
{
public:
    static RandomPlayerbotMgr& instance()
    {
        static RandomPlayerbotMgr instance;

        return instance;
    }

    void LogPlayerLocation();
    void UpdateAIInternal(uint32 elapsed, bool minimal = false) override;
    void UpdateBots();
    void LoginBots();
    // The character of a player that lives on its own as a bot while the player is away (AlwaysOnlineAlts). Not the
    // same character as an altbot: then it is in the list of its player.
    bool IsFreeAlt(Player* bot) const;
    // World thread.
    void LoginFreeAlts();
    // ".playerbots bot always": makes a character of a player a free one, or ends that. Returns whether it is one now.
    bool ChangeFreeAlt(ObjectGuid guid);

    uint32 activeBots = 0;
    static bool HandlePlayerbotConsoleCommand(ChatHandler* handler, char const* args);
    bool IsRandomBot(Player* bot);
    // The bot was made a short time ago, and waits for its first level and items.
    static bool IsNewBot(Player* bot);
    bool IsHeavyUpdate() const { return _isHeavyUpdate; }
    // Asks the character database a small question each second, and measures the time until the answer.
    void UpdateDatabaseDelay();
    // All saves, and the logins of the players too, wait in the same queue. Then no bot logs in or gets a new level
    // or a teleport. cmangos waits with the logins from 10 seconds on, and does not save a changed bot then.
    bool IsDatabaseBusy() const { return _databaseDelay >= 2 * IN_MILLISECONDS; }
    bool IsRandomBot(ObjectGuid::LowType bot);
    bool IsAddclassBot(Player* bot);
    bool IsAddclassBot(ObjectGuid::LowType bot);
    void Randomize(Player* bot);
    void Clear(Player* bot);
    void RandomizeFirst(Player* bot);
    void IncreaseLevel(Player* bot);
    void ScheduleTeleport(uint32 bot, uint32 time = 0);
    void HandleCommand(uint32 type, std::string const text, Player* fromPlayer, std::string channelName = "");
    // Whether what the player says in this chat reaches the bot: its guild, or somebody nearby.
    static bool CanHear(Player* bot, uint32 type, Player* player);
    std::string const HandleRemoteCommand(std::string const request);
    void OnPlayerLogout(Player* player);
    // Takes the player or bot out of the lists. World thread.
    void ForgetPlayer(Player* player);
    void OnPlayerLogin(Player* player);
    void OnPlayerLoginError(uint32 bot);
    Player* GetRandomPlayer();
    // It only changes in the world thread, while no map updates.
    std::vector<Player*> const& GetPlayers() const { return players; }
    PlayerBotMap GetAllBots() { return playerBots; };
    void InitArenaTeams();
    // In the chat of who asks, otherwise in the console and the log.
    void PrintStats(ChatHandler* handler = nullptr);
    // For `rndbot zones`: all zones with random bots, the busiest first.
    void PrintZones(ChatHandler* handler);
    static void AddQuestTotals(std::vector<std::string>& lines, NewRpgStatistic const& stats);
    NewRpgStatistic CollectQuestStats();
    void PrintQuestStats();
    void ExportQuestStatsToJson();
    double GetBuyMultiplier(Player* bot);
    double GetSellMultiplier(Player* bot);
    void AddTradeDiscount(Player* bot, Player* master, int32 value);
    void SetTradeDiscount(Player* bot, Player* master, uint32 value);
    uint32 GetTradeDiscount(Player* bot, Player* master);
    void Refresh(Player* bot);
    void RandomTeleportForLevel(Player* bot);
    void RandomTeleportGrindForLevel(Player* bot);
    uint32 GetMaxAllowedBotCount();
    bool ProcessBot(Player* player);
    void Revive(Player* player);
    uint32 GetValue(Player* bot, std::string const& type);
    uint32 GetValue(uint32 bot, std::string const& type);
    std::string GetData(uint32 bot, std::string const& type);
    void SetValue(uint32 bot, std::string const& type, uint32 value, std::string const& data = "");
    void SetValue(Player* bot, std::string const& type, uint32 value, std::string const& data = "");
    bool IsSpecPvp(uint32 bot, uint8 cls);
    ObjectGuid GetBattleMasterGUID(Player* bot, BattlegroundTypeId bgTypeId);
    CreatureData const* GetCreatureDataByEntry(uint32 entry);
    void LoadBattleMastersCache();
    std::map<uint32, std::map<uint32, BattlegroundInfo>> BattlegroundData;
    std::map<uint32, std::map<uint32, std::map<TeamId, uint32>>> VisualBots;
    std::map<uint32, std::map<uint32, std::map<uint32, uint32>>> Supporters;
    std::map<TeamId, std::vector<uint32>> LfgDungeons;
    void CheckBgQueue();
    void CheckLfgQueue();
    void CheckPlayers();
    void LogBattlegroundInfo();

    std::map<TeamId, std::map<BattlegroundTypeId, std::vector<uint32>>> getBattleMastersCache()
    {
        return BattleMastersCache;
    }

    float getActivityMod() { return activityMod; }
    float getActivityPercentage() { return activityMod * 100.0f; }
    void setActivityPercentage(float percentage) { activityMod = percentage / 100.0f; }
    static uint8 GetTeamClassIdx(bool isAlliance, uint8 claz) { return isAlliance * 20 + claz; }

    void PrepareAddclassCache();
    void Init();
    std::map<uint8, std::unordered_set<ObjectGuid>> addclassCache;

    // Account type management
    void AssignAccountTypes();
    bool IsAccountType(uint32 accountId, uint8 accountType);
    bool IsAddClassAccount(uint32 accountId) const;

protected:
    void OnBotLoginInternal(Player* const bot) override;

private:
    RandomPlayerbotMgr() : PlayerbotHolder()
    {
        if (sPlayerbotAIConfig.Enabled || sPlayerbotAIConfig.RandomBotAutologin)
        {
            PlayerbotCommandServer::instance().Start();
        }

        BattlegroundData.clear();  // Clear here and here only.

        // Cleanup on server start: orphaned pet data that's often left behind by bot pets that no longer exist in the DB
        CharacterDatabase.Execute("DELETE FROM pet_aura WHERE guid NOT IN (SELECT id FROM character_pet)");
        CharacterDatabase.Execute("DELETE FROM pet_spell WHERE guid NOT IN (SELECT id FROM character_pet)");
        CharacterDatabase.Execute("DELETE FROM pet_spell_cooldown WHERE guid NOT IN (SELECT id FROM character_pet)");

        for (int bracket = BG_BRACKET_ID_FIRST; bracket < MAX_BATTLEGROUND_BRACKETS; ++bracket)
        {
            for (int queueType = BATTLEGROUND_QUEUE_AV; queueType < MAX_BATTLEGROUND_QUEUE_TYPES; ++queueType)
            {
                this->BattlegroundData[queueType][bracket] = BattlegroundInfo();
            }
        }

        this->BgCheckTimer = 0;
        this->LfgCheckTimer = 0;
        this->PlayersCheckTimer = 0;
    }

    ~RandomPlayerbotMgr() = default;

    RandomPlayerbotMgr(RandomPlayerbotMgr const&) = delete;
    RandomPlayerbotMgr& operator=(RandomPlayerbotMgr const&) = delete;

    RandomPlayerbotMgr(RandomPlayerbotMgr&&) = delete;
    RandomPlayerbotMgr& operator=(RandomPlayerbotMgr&&) = delete;

    // pid values are set in constructor
    botPID pid = botPID(1, 50, -50, 0, 0, 0);
    float activityMod = 0.25;
    bool _isBotInitializing = true;
    bool _isBotLogging = true;
    bool _botCountRolled = false;
    uint32 _updatesLeft = 0;       // how many bots UpdateBots can still update in this run
    std::size_t _lastUpdated = 0;  // the place of the last one in the list of the bots
    bool _isHeavyUpdate = false;   // a bot got a new level, new items or a teleport in this update of the server
    uint32 _maxOnlineBots = 0;     // LoginBots goes on until this many are online
    uint32 _lastLogins = 0;
    std::unordered_set<uint32> _freeAlts;  // It only changes in the world thread, while no map has an update.
    uint32 _lastFreeAltLogins = 0;
    QueryCallbackProcessor _databaseQuestions;
    uint32 _lastQuestion = 0;
    bool _isWaitingForAnswer = false;
    uint32 _databaseDelay = 0;  // ms
    uint32 _lastBusyMessage = 0;
    time_t _nextScheduledCountUpdate = 0;
    uint32 _rolledCountMode = 0;
    NewRpgStatistic rpgStasticTotal;
    bool IsLoggingIn(uint32 bot) const;
    void LoadCharacters();
    void LoadEvents();
    void LoadFreeAlts();
    bool _areEventsLoaded = false;
    // Only with the lock of the cache.
    CachedEvent* FindEvent(uint32 bot, std::string const& event);
    uint32 GetEventValue(uint32 bot, std::string const& event);
    std::string GetEventData(uint32 bot, std::string const& event);
    uint32 SetEventValue(uint32 bot, std::string const& event, uint32 value, uint32 validIn,
                         std::string const& data = "");
    void GetBots();
    std::vector<uint32> GetBgBots(uint32 bracket);
    time_t BgCheckTimer;
    time_t LfgCheckTimer;
    time_t PlayersCheckTimer;
    time_t RealPlayerLastTimeSeen = 0;
    time_t DelayLoginBotsTimer;
    time_t printStatsTimer;
    uint32 AddRandomBots();
    uint32 RemoveRandomBots(uint32 maxAllowedBotCount);
    // How many bots have to make room for bots in the group or guild of a player.
    uint32 CountMissingBotsOfPlayers();
    // The places that are left for each class and race, by ClassRaceProb.
    std::map<std::pair<uint8, uint8>, int32> GetClassRacePlaces();
    uint32 GetScheduledBotCount();
    bool IsRemovableBot(Player* bot);
    bool ProcessBot(uint32 bot);
    void RandomTeleport(Player* bot);
    void RandomTeleport(Player* bot, std::vector<WorldLocation>& locs, bool hearth = false);
    typedef void (RandomPlayerbotMgr::*ConsoleCommandHandler)(Player*);
    std::vector<Player*> players;

    std::map<TeamId, std::map<BattlegroundTypeId, std::vector<uint32>>> BattleMastersCache;
    std::unordered_map<uint32, ObjectGuid::LowType> BattleMasterSpawnIds;
    std::unordered_map<uint32, BotEventCache> eventCache;
    std::mutex _eventCacheLock;  // bots read their values on the map threads
    std::unordered_set<uint32> currentBots;
    struct CharacterInfo
    {
        uint32 guid;
        uint8 rClass;
        uint8 rRace;
    };
    std::vector<CharacterInfo> _characters;  // that can be a random bot
    // Whether the manager can choose it for one more place.
    bool IsFree(CharacterInfo const& character);
    // The highest level that a bot can have with Init.SyncLevelWithPlayers, or 0: nobody has looked yet (CheckPlayers).
    uint32 playersLevel{0};

    // Account lists
    std::vector<uint32> rndBotTypeAccounts;             // Accounts marked as RNDbot (type 1)
    std::vector<uint32> addClassTypeAccounts;           // Accounts marked as AddClass (type 2)

    //void ScaleBotActivity();      // Deprecated function
    static inline uint32 NowSeconds() { return static_cast<uint32>(GameTime::GetGameTime().count()); }
};

#define sRandomPlayerbotMgr RandomPlayerbotMgr::instance()

#endif
