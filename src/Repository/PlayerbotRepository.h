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
    static PlayerbotRepository& instance()
    {
        static PlayerbotRepository instance;

        return instance;
    }

    void Save(PlayerbotAI* botAI);
    void Load(PlayerbotAI* botAI);
    void Reset(PlayerbotAI* botAI);
    // "save ai <name>" and "load ai <name>" (from cmangos). The `key` of such a row begins with the name and a colon.
    static bool IsPresetName(std::string const& name);
    void SavePreset(PlayerbotAI* botAI, std::string const& name);
    bool LoadPreset(PlayerbotAI* botAI, std::string const& name);
    std::vector<std::string> GetPresets(PlayerbotAI* botAI);
    // The lists of items in the settings: what the bot keeps, always takes and never takes.
    void DeleteLists(ObjectGuid::LowType guid);
    // The strategies that a player changed. Those of another build are of no use.
    void DeleteStrategies(PlayerbotAI* botAI);
    // What a player changed, but not the presets of "save ai".
    void DeleteOrders(PlayerbotAI* botAI);
    // All settings of a character that is deleted or new.
    void Delete(ObjectGuid::LowType guid);

private:
    PlayerbotRepository() = default;
    ~PlayerbotRepository() = default;

    PlayerbotRepository(PlayerbotRepository const&) = delete;
    PlayerbotRepository& operator=(PlayerbotRepository const&) = delete;

    PlayerbotRepository(PlayerbotRepository&&) = delete;
    PlayerbotRepository& operator=(PlayerbotRepository&&) = delete;

    // The settings with this at the begin of their key. Without it: those of the bot itself.
    bool LoadRows(PlayerbotAI* botAI, std::string const& prefix);
    void SaveRows(PlayerbotsDatabaseTransaction trans, PlayerbotAI* botAI, std::string const& prefix,
                  bool withStrategies = true);
    void SaveValue(PlayerbotsDatabaseTransaction trans, uint32_t guid, std::string const key, std::string const value);
    std::string const FormatStrategies(std::string const type, std::vector<std::string> strategies);
};

#endif
