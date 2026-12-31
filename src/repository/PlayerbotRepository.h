/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PLAYERBOTREPOSITORY_H
#define PLAYERBOTS_PLAYERBOTREPOSITORY_H

#include "PlayerbotAI.h"
#include "PlayerbotsDatabase.h"
#include <cstdint>
#include <string>
#include <vector>

/// Saves the strategies and settings of a bot, and loads them again.
class PlayerbotRepository
{
public:
    /// The only one, for the whole server.
    static PlayerbotRepository& instance()
    {
        static PlayerbotRepository instance;

        return instance;
    }

    /// Saves the strategies and settings.
    void Save(PlayerbotAI* botAI);
    /// Loads the strategies and settings.
    void Load(PlayerbotAI* botAI);
    /// Deletes what is saved, but not the names of "save ai".
    void Reset(PlayerbotAI* botAI);
    /// "save ai <name>" and "load ai <name>" (from cmangos). The `key` of such a row begins with the name and a colon.
    static bool IsPresetName(std::string const& name);
    /// Saves the strategies and settings under a name.
    void SavePreset(PlayerbotAI* botAI, std::string const& name);
    /// Loads what is saved under this name.
    /// @return false when there is nothing
    bool LoadPreset(PlayerbotAI* botAI, std::string const& name);
    /// The names under which something is saved.
    std::vector<std::string> GetPresets(PlayerbotAI* botAI);
    /// The lists of items in the settings: what the bot keeps, always takes and never takes.
    void DeleteLists(ObjectGuid::LowType guid);
    /// The strategies that a player changed. Those of another build are of no use.
    void DeleteStrategies(PlayerbotAI* botAI);
    /// What a player changed, but not the presets of "save ai".
    void DeleteOrders(PlayerbotAI* botAI);
    /// All settings of a character that is deleted or new.
    void Delete(ObjectGuid::LowType guid);

private:
    /// Begins empty.
    PlayerbotRepository() = default;
    /// Nothing to clean up.
    ~PlayerbotRepository() = default;

    /// It cannot be copied.
    PlayerbotRepository(PlayerbotRepository const&) = delete;
    /// It cannot be assigned.
    PlayerbotRepository& operator=(PlayerbotRepository const&) = delete;

    /// It cannot be moved.
    PlayerbotRepository(PlayerbotRepository&&) = delete;
    /// It cannot be moved.
    PlayerbotRepository& operator=(PlayerbotRepository&&) = delete;

    /// The settings with this at the begin of their key. Without it: those of the bot itself.
    bool LoadRows(PlayerbotAI* botAI, std::string const& prefix);
    /// Saves all lines. `prefix`: the name in front of each key, for "save ai".
    void SaveRows(PlayerbotsDatabaseTransaction trans, PlayerbotAI* botAI, std::string const& prefix,
                  bool withStrategies = true);
    /// Saves one line.
    void SaveValue(PlayerbotsDatabaseTransaction trans, uint32_t guid, std::string const key, std::string const value);
    /// The strategies as text, such as "+aoe,+cc".
    std::string const FormatStrategies(std::string const type, std::vector<std::string> strategies);
};

#endif
