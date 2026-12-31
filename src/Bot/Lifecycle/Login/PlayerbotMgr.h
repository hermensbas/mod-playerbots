/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PLAYERBOTMGR_H
#define PLAYERBOTS_PLAYERBOTMGR_H

#include "ObjectGuid.h"
#include "Player.h"
#include "PlayerbotAIBase.h"
#include <atomic>
#include <mutex>
#include <vector>

class ChatHandler;
class PlayerbotAI;
class PlayerbotLoginQueryHolder;
class WorldPacket;
class WorldSession;

typedef std::map<ObjectGuid, Player*> PlayerBotMap;
typedef std::map<std::string, std::set<std::string> > PlayerBotErrorMap;

/// A bot that waits for its data from the database.
struct PendingBotLogin
{
    uint32 masterAccountId = 0;
    WorldSession* session = nullptr;
    bool failed = false;  // torn down by UpdatePendingLogins(), never inside the session's own callback
};

/// Logs bots in and out, and keeps the list of them.
class PlayerbotHolder : public PlayerbotAIBase
{
public:
    PlayerbotHolder();
    virtual ~PlayerbotHolder() {};

    void AddPlayerBot(ObjectGuid guid, uint32 masterAccountId);
    bool IsAccountLinked(uint32 accountId, uint32 masterAccountId);
    void HandlePlayerBotLoginCallback(PlayerbotLoginQueryHolder const& holder, WorldSession* botSession);

    void LogoutPlayerBot(ObjectGuid guid);
    void DisablePlayerBot(ObjectGuid guid);
    // Only this very object: for a moment another one can have the same GUID.
    void RemoveFromPlayerbotsMap(Player* bot);
    Player* GetPlayerBot(ObjectGuid guid) const;
    Player* GetPlayerBot(ObjectGuid::LowType lowGuid) const;
    PlayerBotMap::const_iterator GetPlayerBotsBegin() const { return playerBots.begin(); }
    PlayerBotMap::const_iterator GetPlayerBotsEnd() const { return playerBots.end(); }

    void UpdateAIInternal([[maybe_unused]] uint32 elapsed, [[maybe_unused]] bool minimal = false) override {};
    void UpdateSessions();
    void HandleBotPackets(WorldSession* session);
    static void UpdatePendingLogins();  // world thread, once per tick
    static void ClearPendingLogins();   // shutdown, outside any callback
    // Logs the bot out, because a player logs in with this character. World thread.
    static void MakeWayForPlayer(ObjectGuid guid);

    void LogoutAllBots();
    void OnBotLogin(Player* const bot);

    std::vector<std::string> HandlePlayerbotCommand(char const* args, Player* master = nullptr);
    std::string const ProcessBotCommand(std::string const cmd, ObjectGuid guid, ObjectGuid masterguid, bool admin,
                                        uint32 masterAccountId, uint32 masterGuildId);
    uint32 GetAccountId(std::string const name);
    uint32 GetAccountId(ObjectGuid guid);
    std::string const ListBots(Player* master);
    std::string const LookupBots(Player* master);
    uint32 GetPlayerbotsCount() { return playerBots.size(); }

protected:
    virtual void OnBotLoginInternal(Player* const bot) = 0;

    PlayerBotMap playerBots;
    static void AbandonPendingLogin(ObjectGuid guid);
    static void FinishBotLogin(ObjectGuid guid, uint32 masterAccountId);
    // Makes a group when the player has none.
    static void AddToGroupOf(Player* master, Player* bot);
    static std::unordered_map<ObjectGuid, PendingBotLogin> botLoading;
};

/// The bots of one player.
class PlayerbotMgr : public PlayerbotHolder
{
public:
    PlayerbotMgr(Player* const master);

    static bool HandlePlayerbotMgrCommand(ChatHandler* handler, char const* args);
    void HandleMasterIncomingPacket(WorldPacket const& packet);
    void HandleMasterOutgoingPacket(WorldPacket const& packet);
    void HandleCommand(uint32 type, std::string const text);
    void OnPlayerLogin(Player* player);

    void UpdateAIInternal(uint32 elapsed, bool minimal = false) override;
    void TellError(std::string const botName, std::string const text);

    Player* GetMaster() const { return master; };
    // A StrategyType, for example STRATEGY_TYPE_TANK. From any thread, also when the player is on another map.
    bool HasRole(uint32 role) const { return roles & role; }

    void SaveToDB();

    void HandleSetSecurityKeyCommand(Player* player, std::string const& key);
    void HandleLinkAccountCommand(Player* player, std::string const& accountName, std::string const& key);
    void HandleViewLinkedAccountsCommand(Player* player);
    void HandleUnlinkAccountCommand(Player* player, std::string const& accountName);

protected:
    void OnBotLoginInternal(Player* const bot) override;
    void CheckTellErrors(uint32 elapsed);

private:
    template <class Function>
    void ForEachBotAI(Function function);
    void UpdateRoles();
    void SyncLevels();

    Player* const master;
    // Only the thread of the player can read the talents and auras. The bots read this number.
    std::atomic<uint32> roles{0};
    uint32 rolesTime{0};
    // Each bot adds to it from its own map.
    std::mutex errorsLock;
    PlayerBotErrorMap errors;
    time_t lastErrorTell;
};

/// Finds the AI of a bot and the manager of a player.
class PlayerbotsMgr
{
public:
    static PlayerbotsMgr& instance()
    {
        static PlayerbotsMgr instance;
        return instance;
    }

    // As in cmangos, the AI and the manager stand on the object of the player and end with it. A list of them by GUID
    // can differ from the objects of the core: for a moment two of them can have the same GUID.
    void AddPlayerbotData(Player* player, bool isBotAI);
    void RemovePlayerbotAI(Player* player);
    void OnDestructPlayer(Player* player);

    PlayerbotAI* GetPlayerbotAI(Player* player);
    PlayerbotMgr* GetPlayerbotMgr(Player* player);

    // Removes the old values of the next bot. Only from the world thread: another bot can look at them from its map.
    void ClearExpiredValues();
    // This player logs out. No bot may keep a pointer to them, also not the bot of another player.
    void ForgetMaster(Player* player);

private:
    PlayerbotsMgr() = default;
    ~PlayerbotsMgr() = default;

    PlayerbotsMgr(PlayerbotsMgr const&) = delete;
    PlayerbotsMgr& operator=(PlayerbotsMgr const&) = delete;

    PlayerbotsMgr(PlayerbotsMgr&&) = delete;
    PlayerbotsMgr& operator=(PlayerbotsMgr&&) = delete;

    std::vector<ObjectGuid> GetPlayersWithAI();

    std::vector<ObjectGuid> _botsToClean;
};

#define sPlayerbotsMgr PlayerbotsMgr::instance()

#endif
