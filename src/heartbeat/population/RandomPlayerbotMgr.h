/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RANDOMPLAYERBOTMGR_H
#define PLAYERBOTS_RANDOMPLAYERBOTMGR_H

#include "AsyncCallbackProcessor.h"
#include "DatabaseEnv.h"
#include "DatabaseEnvFwd.h"
#include "GameTime.h"
#include "NewRpgInfo.h"
#include "ObjectGuid.h"
#include "PlayerbotCommandServer.h"
#include "PlayerbotMgr.h"
#include "QueryCallback.h"
#include <algorithm>
#include <array>
#include <deque>
#include <mutex>
#include <set>
#include <string>
#include <unordered_set>

/// How many bots and players wait and play in one battleground or arena, by level.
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

    /// How many bots each side still needs, for the battlegrounds that run and those that should start.
    uint32 DemandedBgSlotsPerTeam(uint32 queueTeamSize, TeamId team) const
    {
        uint32 slots = activeBgQueue * queueTeamSize;
        uint32 botOnlyCounted = 0;
        for (auto const& [instanceId, capacity] : bgInstanceCapacity)
        {
            if (std::find(bgPlayerInstances.begin(), bgPlayerInstances.end(), instanceId) != bgPlayerInstances.end())
            {
                slots += capacity;
            }
            else if (botOnlyCounted < bgAutoJoinTarget)
            {
                slots += capacity;
                ++botOnlyCounted;
            }
            // a bot-only instance past the auto-join target only counts the bots it already has
            else if (auto bots = bgInstanceBots.find(instanceId); bots != bgInstanceBots.end())
            {
                slots += bots->second[team];
            }
        }
        return slots;
    }
};

class ChatHandler;
class WorldLocation;

/// A value that the manager remembers about a bot for some time.
struct CachedEvent
{
    uint32 value = 0;
    uint32 lastChangeTime = 0;
    uint32 validIn = 0;
    std::string data;

    /// Is there no value?
    bool IsEmpty() const { return !lastChangeTime; }
};

/// All that the manager remembers about one bot.
struct BotEventCache
{
    bool loaded = false;
    std::unordered_map<std::string, CachedEvent> events;
};

/// The bots of the world: who is online, and when they get new gear, come back to life or go somewhere else.
class RandomPlayerbotMgr : public PlayerbotHolder
{
public:
    /// The only one, for the whole server.
    static RandomPlayerbotMgr& instance()
    {
        static RandomPlayerbotMgr instance;

        return instance;
    }

    /// Writes the places of all bots to a file, for a map.
    void LogPlayerLocation();
    /// Logs bots in and out, looks at queues and players, from time to time.
    void UpdateAIInternal(uint32 elapsed, bool minimal = false) override;
    /// Looks at a few of the bots in each update, so that all have their turn.
    void UpdateBots();
    /// The next bot for an order to many of them, "rndbot init".
    void UpdateOrders();
    /// Logs a few of the bots in that should be online.
    void LoginBots();
    /// The character of a player that lives on its own as a bot while the player is away (AlwaysOnlineAlts). Not the
    /// same character as an altbot: then it is in the list of its player.
    bool IsFreeAlt(Player* bot) const;
    /// World thread.
    void LoginFreeAlts();
    /// ".playerbots bot always": makes a character of a player a free one, or ends that. Returns whether it is one now.
    bool ChangeFreeAlt(ObjectGuid guid);
    /// All that is stored for this character. The next one can get the same number.
    void DeleteStoredEvents(ObjectGuid::LowType character);

    uint32 activeBots = 0;
    /// `.playerbots rndbot …`: the command for the bots of the world.
    static bool HandlePlayerbotConsoleCommand(ChatHandler* handler, char const* args);
    /// Is this a bot of the world?
    bool IsRandomBot(Player* bot);
    /// The bot was made a short time ago, and waits for its first level and items.
    static bool IsNewBot(Player* bot);
    /// Does the manager do something now that takes much time?
    bool IsHeavyUpdate() const { return _isHeavyUpdate; }
    /// Asks the character database a small question each second, and measures the time until the answer.
    void UpdateDatabaseDelay();
    /// All saves, and the logins of the players too, wait in the same queue. Then no bot logs in or gets a new level
    /// or a teleport. cmangos waits with the logins from 10 seconds on, and does not save a changed bot then.
    bool IsDatabaseBusy() const { return _databaseDelay >= 2 * IN_MILLISECONDS; }
    /// Is this a bot of the world?
    bool IsRandomBot(ObjectGuid::LowType bot);
    /// Is this a bot of the command `addclass`?
    bool IsAddclassBot(Player* bot);
    /// Is this a bot of the command `addclass`?
    bool IsAddclassBot(ObjectGuid::LowType bot);
    /// Gives the bot new things for its level, or a level when it has none yet.
    void Randomize(Player* bot);
    /// Takes everything away from the bot.
    void Clear(Player* bot);
    /// Gives a new bot its first level, gear and place.
    void RandomizeFirst(Player* bot);
    /// Gives the bot one level more, and things for it.
    void IncreaseLevel(Player* bot);
    /// The bot goes to another place after this many seconds. 0 = as in the settings.
    void ScheduleTeleport(uint32 bot, uint32 time = 0);
    /// Gives a message in the chat to all random bots that can hear it.
    void HandleCommand(uint32 type, std::string const text, Player* fromPlayer, std::string channelName = "");
    /// Whether what the player says in this chat reaches the bot: its guild, or somebody nearby.
    static bool CanHear(Player* bot, uint32 type, Player* player);
    /// Reads "guid,question" from another program, and answers.
    std::string const HandleRemoteCommand(std::string const request);
    /// A player leaves: its bots have no master any more.
    void OnPlayerLogout(Player* player);
    /// Takes the player or bot out of the lists. World thread.
    void ForgetPlayer(Player* player);
    /// A player comes: the bots in its group follow it again.
    void OnPlayerLogin(Player* player);
    /// Takes another character for one that cannot log in.
    void OnPlayerLoginError(uint32 bot);
    /// It only changes in the world thread, while no map updates.
    std::vector<Player*> const& GetPlayers() const { return players; }
    /// All random bots that are online.
    PlayerBotMap const& GetAllBots() const { return playerBots; }
    /// Reads the arena teams, or deletes them when the settings say so.
    void InitArenaTeams();
    /// In the chat of who asks, otherwise in the console and the log.
    void PrintStats(ChatHandler* handler = nullptr);
    /// For `rndbot zones`: all zones with random bots, the busiest first.
    void PrintZones(ChatHandler* handler);
    /// Adds the lines about quests to an answer.
    static void AddQuestTotals(std::vector<std::string>& lines, NewRpgStatistic const& stats);
    /// The numbers about quests of all bots together.
    NewRpgStatistic CollectQuestStats();
    /// Writes the report about quests to the log.
    void PrintQuestStats();
    /// Writes the report about quests to a file.
    void ExportQuestStatsToJson();
    /// How much this bot pays for something, as a part of the price. Stays the same for a day or longer.
    double GetBuyMultiplier(Player* bot);
    /// For how much this bot sells something, as a part of the price. Stays the same for a day or longer.
    double GetSellMultiplier(Player* bot);
    /// Adds to the discount that this player has with the bot.
    void AddTradeDiscount(Player* bot, Player* master, int32 value);
    /// Sets the discount that this player has with the bot. It ends after a day.
    void SetTradeDiscount(Player* bot, Player* master, uint32 value);
    /// The discount that this player has with the bot, in copper.
    uint32 GetTradeDiscount(Player* bot, Player* master);
    /// Makes the bot like new: alive, healthy, repaired, with food, and without a group.
    void Refresh(Player* bot);
    /// Sends the bot to an inn or a town for its level.
    void RandomTeleportForLevel(Player* bot);
    /// Sends the bot to creatures of its level.
    void RandomTeleportGrindForLevel(Player* bot);
    /// How many bots should be online now.
    uint32 GetMaxAllowedBotCount();
    /// Looks whether the bot should get new gear or go to another place.
    /// @return true when something happened
    bool ProcessBot(Player* player);
    /// Brings a dead bot to life, at another place.
    void Revive(Player* player);
    /// A value that the manager remembers about the bot, 0 = none.
    uint32 GetValue(Player* bot, std::string const& type);
    /// A value that the manager remembers about the bot, 0 = none.
    uint32 GetValue(uint32 bot, std::string const& type);
    /// Remembers a value about the bot.
    void SetValue(uint32 bot, std::string const& type, uint32 value, std::string const& data = "");
    /// Remembers a value about the bot.
    void SetValue(Player* bot, std::string const& type, uint32 value, std::string const& data = "");
    /// Has this bot a build for fights against players?
    bool IsSpecPvp(uint32 bot, uint8 cls);
    /// Has this druid a build for the cat?
    bool IsSpecCat(uint32 bot);
    /// A battlemaster of its side that is there now, or an empty GUID.
    ObjectGuid GetBattleMasterGUID(Player* bot, BattlegroundTypeId bgTypeId);
    /// The first place of this creature, or nullptr.
    CreatureData const* GetCreatureDataByEntry(uint32 entry);
    /// Finds the battlemasters of each battleground. Once, at the start.
    void LoadBattleMastersCache();
    std::map<uint32, std::map<uint32, BattlegroundInfo>> BattlegroundData;
    std::map<uint32, std::map<uint32, std::map<TeamId, uint32>>> VisualBots;
    std::map<uint32, std::map<uint32, std::map<uint32, uint32>>> Supporters;
    std::map<TeamId, std::vector<uint32>> LfgDungeons;
    /// Counts who waits and plays in the battlegrounds, from time to time.
    void CheckBgQueue();
    /// Finds out which dungeons the players wait for, every 30 seconds.
    void CheckLfgQueue();
    /// Finds out the highest level of the players, every minute.
    void CheckPlayers();
    /// Writes the numbers about battlegrounds to the log.
    void LogBattlegroundInfo();

    /// One number for side and class.
    static uint8 GetTeamClassIdx(bool isAlliance, uint8 claz) { return isAlliance * 20 + claz; }

    /// Finds the characters for the command `addclass`.
    void PrepareAddclassCache();
    /// Reads all that the manager needs. Once, at the start and after a reload.
    void Init();
    /// Logs out all random bots, the bots of all players, and those that still log in. World thread.
    void LogoutEveryBot();
    std::map<uint8, std::unordered_set<ObjectGuid>> addclassCache;

    // Account type management
    /// Finds out which accounts are for the bots of the world, and which for the command `addclass`.
    void AssignAccountTypes();
    /// Is this an account for the command `addclass`?
    bool IsAddClassAccount(uint32 accountId) const;

protected:
    /// Counts the bot, and sets whether it gets experience.
    void OnBotLoginInternal(Player* const bot) override;

private:
    /// Starts the server for other programs, and sets all numbers to 0.
    RandomPlayerbotMgr() : PlayerbotHolder()
    {
        if (sPlayerbotAIConfig.Enabled || sPlayerbotAIConfig.RandomBotAutologin)
        {
            PlayerbotCommandServer::instance().Start();
        }

        BattlegroundData.clear();  // Clear here and here only.

        // Cleanup on server start: orphaned pet data that's often left behind by bot pets that no longer exist in the
        // DB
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

    /// Nothing to clean up.
    ~RandomPlayerbotMgr() = default;

    /// It cannot be copied.
    RandomPlayerbotMgr(RandomPlayerbotMgr const&) = delete;
    /// It cannot be assigned.
    RandomPlayerbotMgr& operator=(RandomPlayerbotMgr const&) = delete;

    /// It cannot be moved.
    RandomPlayerbotMgr(RandomPlayerbotMgr&&) = delete;
    /// It cannot be moved.
    RandomPlayerbotMgr& operator=(RandomPlayerbotMgr&&) = delete;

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
    /// Is this character online, or does it log in now?
    bool IsLoggingIn(uint32 bot) const;
    /// Reads the characters of the random bots.
    void LoadCharacters();
    /// Reads all remembered values from the database.
    void LoadEvents();
    /// Finds the characters of players that should play by themselves while their player is away.
    void LoadFreeAlts();
    bool _areEventsLoaded = false;
    /// Only with the lock of the cache.
    CachedEvent* FindEvent(uint32 bot, std::string const& event);
    /// A remembered value, 0 when there is none or it is too old.
    uint32 GetEventValue(uint32 bot, std::string const& event);
    /// Remembers a value for this many seconds, also in the database.
    uint32 SetEventValue(uint32 bot, std::string const& event, uint32 value, uint32 validIn,
                         std::string const& data = "");
    /// The bots that were online before the last stop of the server.
    void GetBots();
    time_t BgCheckTimer;
    time_t LfgCheckTimer;
    time_t PlayersCheckTimer;
    time_t RealPlayerLastTimeSeen = 0;
    time_t DelayLoginBotsTimer;
    time_t printStatsTimer;
    /// Chooses more bots until there are enough.
    /// @return how many there are
    uint32 AddRandomBots();
    /// Logs some bots out when there are too many.
    /// @return how many
    uint32 RemoveRandomBots(uint32 maxAllowedBotCount);
    /// How many bots have to make room for bots in the group or guild of a player.
    uint32 CountMissingBotsOfPlayers();
    /// The places that are left for each class and race, by ClassRaceProb.
    std::map<std::pair<uint8, uint8>, int32> GetClassRacePlaces();
    /// How many bots should be online at this hour, by the settings.
    uint32 GetScheduledBotCount();
    /// May this bot log out now: not in a fight, a battleground or with a player?
    bool IsRemovableBot(Player* bot);
    /// Logs the bot in or out, or does what is due for it.
    /// @return true when something happened
    bool ProcessBot(uint32 bot);
    /// Sends the bot to a place near by, or to creatures of its level.
    void RandomTeleport(Player* bot);
    /// Sends the bot to one of these places. `hearth`: it also becomes its home.
    void RandomTeleport(Player* bot, std::vector<WorldLocation>& locs, bool hearth = false);
    typedef void (RandomPlayerbotMgr::*ConsoleCommandHandler)(Player*);
    /// "rndbot init" and so on, for one bot.
    struct BotOrder
    {
        uint32 bot;
        std::string word;
        ConsoleCommandHandler handler;
    };
    std::deque<BotOrder> _orders;
    std::vector<Player*> players;

    std::map<TeamId, std::map<BattlegroundTypeId, std::vector<uint32>>> BattleMastersCache;
    std::unordered_map<uint32, ObjectGuid::LowType> BattleMasterSpawnIds;
    std::unordered_map<uint32, BotEventCache> eventCache;
    std::mutex _eventCacheLock;  // bots read their values on the map threads
    std::unordered_set<uint32> currentBots;
    /// A character that can be a random bot.
    struct CharacterInfo
    {
        uint32 guid;
        uint8 rClass;
        uint8 rRace;
    };
    std::vector<CharacterInfo> _characters;  // that can be a random bot
    /// Whether the manager can choose it for one more place.
    bool IsFree(CharacterInfo const& character);
    // The highest level that a bot can have with Init.SyncLevelWithPlayers, or 0: nobody has looked yet (CheckPlayers).
    uint32 playersLevel{0};

    // Account lists
    std::vector<uint32> rndBotTypeAccounts;    // Accounts marked as RNDbot (type 1)
    std::vector<uint32> addClassTypeAccounts;  // Accounts marked as AddClass (type 2)

    // void ScaleBotActivity();      // Deprecated function
    /// The time of the server, in seconds.
    static inline uint32 NowSeconds() { return static_cast<uint32>(GameTime::GetGameTime().count()); }
};

#define sRandomPlayerbotMgr RandomPlayerbotMgr::instance()

#endif
