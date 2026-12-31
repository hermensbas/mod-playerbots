/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LLMSETTINGS_H
#define PLAYERBOTS_LLMSETTINGS_H

#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>

#include "Define.h"
#include "LlmText.h"

/// Where the language model listens.
struct LlmEndpoint
{
    bool isHttps{false};
    std::string host;
    std::string port;
    std::string path;

    /// Reads an address such as "http://127.0.0.1:5001/api". Nothing when it is wrong.
    static std::optional<LlmEndpoint> Parse(std::string_view url);
};

enum class LlmMode : uint32
{
    OFF = 0,
    WITH_STRATEGY = 1,     // the bots with the strategy "ai chat"
    STRATEGY_FOR_ALL = 2,  // all bots start with the strategy
    ALL = 3,               // all bots, with and without it
};

/// The settings Playerbots.LLM (from cmangos).
struct LlmSettings
{
    LlmMode mode{LlmMode::OFF};
    std::optional<LlmEndpoint> endpoint;
    std::string apiKey;
    std::string apiJson;
    bool verifyCertificate{true};
    uint32 contextLength{0};
    uint32 timeout{0};  // seconds
    uint32 maxRequests{0};

    std::string prePrompt;
    std::string prompt;
    std::string postPrompt;
    std::string rpgPrompt;
    LlmPatterns patterns;

    bool isGlobalContext{false};
    uint32 botToBotChance{0};
    uint32 rpgChance{0};
    std::set<uint32> blockedChannels;  // ChatChannelSource
    // What the file with the characters says about a bot, by its name.
    std::unordered_map<std::string, std::string> characters;

    /// Reads the settings.
    void Load();

private:
    /// Reads the file with the characters of the bots, one name in each line.
    void LoadCharacters(std::string const& fileName);
};

#endif
