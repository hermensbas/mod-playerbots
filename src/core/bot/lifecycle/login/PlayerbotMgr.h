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
    /// Starts without bots.
    PlayerbotHolder();
    /// Nothing to clean up.
    virtual ~PlayerbotHolder() {};

    /// Logs a character in as a bot. `masterAccountId`: the account of its player, 0 = nobody.
    void AddPlayerBot(ObjectGuid guid, uint32 masterAccountId);
    /// Did the owner of the one account allow the other one to use its characters?
    bool IsAccountLinked(uint32 accountId, uint32 masterAccountId);
    /// The data is here: brings the bot into the world.
    void HandlePlayerBotLoginCallback(PlayerbotLoginQueryHolder const& holder, WorldSession* botSession);

    /// Logs the bot out, and saves it.
    void LogoutPlayerBot(ObjectGuid guid);
    /// Takes the AI away, and leaves the character in the world: its own player is there.
    void DisablePlayerBot(ObjectGuid guid);
    /// Only this very object: for a moment another one can have the same GUID.
    void RemoveFromPlayerbotsMap(Player* bot);
    /// The bot with this GUID, or nullptr.
    Player* GetPlayerBot(ObjectGuid guid) const;
    /// The bot with this number, or nullptr.
    Player* GetPlayerBot(ObjectGuid::LowType lowGuid) const;
    /// The first bot in the list.
    PlayerBotMap::const_iterator GetPlayerBotsBegin() const { return playerBots.begin(); }
    /// Behind the last bot in the list.
    PlayerBotMap::const_iterator GetPlayerBotsEnd() const { return playerBots.end(); }

    /// Nothing to do. Only for classes that build on it.
    void UpdateAIInternal([[maybe_unused]] uint32 elapsed, [[maybe_unused]] bool minimal = false) override {};
    /// Works off the packets of all bots.
    void UpdateSessions();
    /// Works off the packets that wait for this bot.
    void HandleBotPackets(WorldSession* session);
    /// Looks after the bots that log in now. Comes from the world thread, once in each update.
    static void UpdatePendingLogins();  // world thread, once per tick
    /// Ends all logins that are not done yet. Only when the server stops.
    static void ClearPendingLogins();  // shutdown, outside any callback
    /// Logs the bot out, because a player logs in with this character. World thread.
    static void MakeWayForPlayer(ObjectGuid guid);

    /// Logs all bots out.
    void LogoutAllBots();
    /// Makes the AI for a bot that just came in: strategies, group, channels.
    void OnBotLogin(Player* const bot);

    /// Reads `.playerbots bot …` and does it.
    /// @return the lines of the answer
    std::vector<std::string> HandlePlayerbotCommand(char const* args, Player* master = nullptr);
    /// Does one command for one character.
    /// @return the answer
    std::string const ProcessBotCommand(std::string const cmd, ObjectGuid guid, ObjectGuid masterguid, bool admin,
                                        uint32 masterAccountId, uint32 masterGuildId);
    /// The account of the character with this name, or 0.
    uint32 GetAccountId(std::string const name);
    /// The account of this character, or 0.
    uint32 GetAccountId(ObjectGuid guid);
    /// The characters that this player can use as bots. A "+" for those that are online.
    std::string const ListBots(Player* master);
    /// The classes that the player can choose from, for `lookup`.
    std::string const LookupBots(Player* master);
    /// How many bots there are.
    uint32 GetPlayerbotsCount() { return playerBots.size(); }

protected:
    /// What a manager does for a bot that just came in.
    virtual void OnBotLoginInternal(Player* const bot) = 0;

    PlayerBotMap playerBots;
    /// Stops this login. The next update cleans up.
    static void AbandonPendingLogin(ObjectGuid guid);
    /// Tells the manager of the player that its bot is there. Else the bot logs out again.
    static void FinishBotLogin(ObjectGuid guid, uint32 masterAccountId);
    /// Makes a group when the player has none.
    static void AddToGroupOf(Player* master, Player* bot);
    static std::unordered_map<ObjectGuid, PendingBotLogin> botLoading;
};

/// The bots of one player.
class PlayerbotMgr : public PlayerbotHolder
{
public:
    /// `master`: the player whose bots these are.
    PlayerbotMgr(Player* const master);

    /// `.playerbots bot <command> <names>`: works with the bots of the player.
    static bool HandlePlayerbotMgrCommand(ChatHandler* handler, char const* args);
    /// Shows a packet that the client of the player sent to all its bots.
    void HandleMasterIncomingPacket(WorldPacket const& packet);
    /// Shows a packet that the client of the player gets to all its bots.
    void HandleMasterOutgoingPacket(WorldPacket const& packet);
    /// Gives an order of the player to all its bots.
    void HandleCommand(uint32 type, std::string const text);
    /// Notes the language of the player. Logs all characters of the account in, when the settings say so.
    void OnPlayerLogin(Player* player);

    /// Tells errors, and looks at the role of the player from time to time.
    void UpdateAIInternal(uint32 elapsed, bool minimal = false) override;
    /// Collects an error of a bot. `CheckTellErrors` tells it.
    void TellError(std::string const botName, std::string const text);

    /// The player whose bots these are.
    Player* GetMaster() const { return master; };
    /// A StrategyType, for example STRATEGY_TYPE_TANK. From any thread, also when the player is on another map.
    bool HasRole(uint32 role) const { return roles & role; }

    /// Saves all bots of the player.
    void SaveToDB();

    /// `.playerbots account setKey`: saves the key of the account.
    void HandleSetSecurityKeyCommand(Player* player, std::string const& key);
    /// `.playerbots account link`: links another account, when the key is right.
    void HandleLinkAccountCommand(Player* player, std::string const& accountName, std::string const& key);
    /// `.playerbots account linkedAccounts`: shows the linked accounts.
    void HandleViewLinkedAccountsCommand(Player* player);
    /// `.playerbots account unlink`: ends the link with another account.
    void HandleUnlinkAccountCommand(Player* player, std::string const& accountName);

protected:
    /// Gives the bot its player and its strategies.
    void OnBotLoginInternal(Player* const bot) override;
    /// Tells the collected errors, with the names of the bots.
    void CheckTellErrors(uint32 elapsed);

private:
    /// Does something with the AI of each bot of this player.
    template <class Function>
    void ForEachBotAI(Function function);
    /// Finds out whether the player tanks, heals or makes damage.
    void UpdateRoles();
    /// Brings its bots up to the level of the player, one level at a time.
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
    /// The only one, for the whole server.
    static PlayerbotsMgr& instance()
    {
        static PlayerbotsMgr instance;
        return instance;
    }

    /// As in cmangos, the AI and the manager stand on the object of the player and end with it. A list of them by GUID
    /// can differ from the objects of the core: for a moment two of them can have the same GUID.
    void AddPlayerbotData(Player* player, bool isBotAI);
    /// Deletes the AI of this character.
    void RemovePlayerbotAI(Player* player);
    /// A character goes away: no list may keep it.
    void OnDestructPlayer(Player* player);

    /// The AI of this character, or nullptr when it is no bot.
    PlayerbotAI* GetPlayerbotAI(Player* player);
    /// The manager of this player, or nullptr when it is a bot.
    PlayerbotMgr* GetPlayerbotMgr(Player* player);

    /// Removes the old values of the next bot. Only from the world thread: another bot can look at them from its map.
    void ClearExpiredValues();
    /// This player logs out. No bot may keep a pointer to them, also not the bot of another player.
    void ForgetMaster(Player* player);

private:
    /// Begins empty.
    PlayerbotsMgr() = default;
    /// Nothing to clean up.
    ~PlayerbotsMgr() = default;

    /// It cannot be copied.
    PlayerbotsMgr(PlayerbotsMgr const&) = delete;
    /// It cannot be assigned.
    PlayerbotsMgr& operator=(PlayerbotsMgr const&) = delete;

    /// It cannot be moved.
    PlayerbotsMgr(PlayerbotsMgr&&) = delete;
    /// It cannot be moved.
    PlayerbotsMgr& operator=(PlayerbotsMgr&&) = delete;

    /// All characters in the world that have an AI.
    std::vector<ObjectGuid> GetPlayersWithAI();

    std::vector<ObjectGuid> _botsToClean;
};

#define sPlayerbotsMgr PlayerbotsMgr::instance()

#endif
