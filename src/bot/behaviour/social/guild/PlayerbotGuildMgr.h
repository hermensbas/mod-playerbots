/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PLAYERBOTGUILDMGR_H
#define PLAYERBOTS_PLAYERBOTGUILDMGR_H

#include "Guild.h"
#include "Player.h"
#include "PlayerbotAI.h"

/// The guilds of the world bots: makes them, and gives bots a place in them.
class PlayerbotGuildMgr
{
public:
    /// The only one, for the whole server.
    static PlayerbotGuildMgr& instance()
    {
        static PlayerbotGuildMgr instance;

        return instance;
    }

    /// Reads names and guilds, or deletes the guilds when the settings say so.
    void Init();
    /// The name of a guild for this bot: one with room, or a new one. Empty when there is none.
    std::string AssignToGuild(Player* player);
    /// Reads the names for new guilds from the database.
    void LoadGuildNames();
    /// Reads all guilds again, with their members and side.
    void ValidateGuildCache();
    /// Forgets all guilds, and all names are free again.
    void ResetGuildCache();
    /// Makes a guild with this bot as leader.
    /// @return false when it did not work
    bool CreateGuild(Player* player, std::string guildName);
    /// A guild has other members now.
    void OnGuildUpdate(Guild* guild);
    /// Gives the guild a random emblem.
    bool SetGuildEmblem(uint32 guildId);
    /// Deletes all guilds with a random bot as leader.
    void DeleteRandomBotGuilds();
    /// Is there a real player in this guild?
    bool IsRealGuild(uint32 guildId);
    /// Is there a real player in the guild of this bot?
    bool IsRealGuild(Player* bot);

private:
    /// Begins empty.
    PlayerbotGuildMgr() = default;
    /// Nothing to clean up.
    ~PlayerbotGuildMgr() = default;

    /// It cannot be copied.
    PlayerbotGuildMgr(PlayerbotGuildMgr const&) = delete;
    /// It cannot be assigned.
    PlayerbotGuildMgr& operator=(PlayerbotGuildMgr const&) = delete;

    /// It cannot be moved.
    PlayerbotGuildMgr(PlayerbotGuildMgr&&) = delete;
    /// It cannot be moved.
    PlayerbotGuildMgr& operator=(PlayerbotGuildMgr&&) = delete;

    std::unordered_map<std::string, bool> _guildNames;

    /// What the bots know about a guild: how full it is, and whether a player is in it.
    struct GuildCache
    {
        std::string name;
        uint8 status;
        uint32 maxMembers = 0;
        uint32 memberCount = 0;
        uint8 faction = 0;
        bool hasRealPlayer = false;
    };
    std::unordered_map<uint32, GuildCache> _guildCache;
    std::vector<std::string> _shuffled_guild_keys;
};

/// Starts the check every hour.
void PlayerBotsGuildValidationScript();

#endif
