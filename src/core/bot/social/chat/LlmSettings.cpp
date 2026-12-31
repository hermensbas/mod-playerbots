/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "LlmSettings.h"

#include <algorithm>
#include <fstream>
#include <regex>

#include "Config.h"
#include "Log.h"
#include "PlayerbotAI.h"
#include "StringConvert.h"
#include "Tokenize.h"
#include "Util.h"

namespace
{
// The names of cmangos.
std::unordered_map<std::string_view, ChatChannelSource> const CHANNELS = {
    {"guild", SRC_GUILD},
    {"world", SRC_WORLD},
    {"general", SRC_GENERAL},
    {"trade", SRC_TRADE},
    {"lfg", SRC_LOOKING_FOR_GROUP},
    {"ldefence", SRC_LOCAL_DEFENSE},
    {"wdefence", SRC_WORLD_DEFENSE},
    {"grecruitement", SRC_GUILD_RECRUITMENT},
    {"say", SRC_SAY},
    {"whisper", SRC_WHISPER},
    {"emote", SRC_EMOTE},
    {"temote", SRC_TEXT_EMOTE},
    {"yell", SRC_YELL},
    {"party", SRC_PARTY},
    {"raid", SRC_RAID},
};

/// Reads a text from the settings.
std::string GetText(std::string const& name, std::string const& defaultValue)
{
    return sConfigMgr->GetOption<std::string>("Playerbots.LLM." + name, defaultValue);
}

/// Reads a number from the settings.
uint32 GetNumber(std::string const& name, uint32 defaultValue)
{
    return sConfigMgr->GetOption<uint32>("Playerbots.LLM." + name, defaultValue);
}

/// The core drops each double quote of a config file, so there a single quote stands for it.
std::string GetTextWithQuotes(std::string const& name, std::string const& defaultValue)
{
    std::string text = GetText(name, defaultValue);
    std::replace(text.begin(), text.end(), '\'', '"');
    return text;
}

/// Writes an error to the log when this is no pattern.
void CheckPattern(std::string const& name, std::string const& pattern)
{
    try
    {
        std::regex const test(pattern);
    }
    catch (std::regex_error const& error)
    {
        LOG_ERROR("playerbots", "Playerbots.LLM.{} is not a regular expression: {}", name, error.what());
    }
}
}  // namespace

std::optional<LlmEndpoint> LlmEndpoint::Parse(std::string_view url)
{
    constexpr std::string_view HTTP = "http://";
    constexpr std::string_view HTTPS = "https://";

    LlmEndpoint endpoint;
    endpoint.isHttps = url.starts_with(HTTPS);
    if (!endpoint.isHttps && !url.starts_with(HTTP))
    {
        return std::nullopt;
    }

    url.remove_prefix(endpoint.isHttps ? HTTPS.size() : HTTP.size());
    std::size_t const slash = std::min(url.find('/'), url.size());
    std::string_view const server = url.substr(0, slash);
    std::size_t const colon = server.rfind(':');

    endpoint.host = server.substr(0, colon);
    endpoint.port = colon == std::string_view::npos ? (endpoint.isHttps ? "443" : "80") : server.substr(colon + 1);
    endpoint.path = slash < url.size() ? url.substr(slash) : "/";
    if (endpoint.host.empty() || !Acore::StringTo<uint16>(endpoint.port))
    {
        return std::nullopt;
    }

    return endpoint;
}

void LlmSettings::Load()
{
    mode = LlmMode(std::min(GetNumber("Enabled", 0), uint32(LlmMode::ALL)));

    std::string const url = GetText("ApiEndpoint", "http://127.0.0.1:5001/api/v1/generate");
    endpoint = LlmEndpoint::Parse(url);
    if (!endpoint)
    {
        LOG_ERROR("playerbots", "Playerbots.LLM.ApiEndpoint: \"{}\" is not a http or https address.", url);
    }

    apiKey = GetText("ApiKey", "");
    apiJson =
        GetTextWithQuotes("ApiJson", "{'max_length': 100, 'prompt': '[<pre prompt>]<context> <prompt> <post prompt>'}");
    verifyCertificate = sConfigMgr->GetOption<bool>("Playerbots.LLM.VerifyCertificate", true);
    contextLength = GetNumber("ContextLength", 4096);
    timeout = std::max(GetNumber("GenerationTimeout", 600), 1u);
    maxRequests = GetNumber("MaxSimultaneousGenerations", 100);

    prePrompt = GetText(
        "PrePrompt",
        "You are a roleplaying character in World of Warcraft: <expansion name>. Your name is <bot name>. The <other "
        "type> <other name> is speaking to you <channel name> and is an <other gender> <other race> <other class> of "
        "level <other level>. You are level <bot level> and play as a <bot gender> <bot race> <bot class> that is "
        "currently in <bot subzone> <bot zone>. Answer as a roleplaying character. Limit responses to 100 "
        "characters.");
    prompt = GetText("Prompt", "<receiver name>:<initial message>");
    postPrompt = GetText("PostPrompt", "<sender name>:");
    rpgPrompt = GetText(
        "RpgPrompt",
        "In World of Warcraft: <expansion name> in <bot zone> <bot subzone> stands <bot type> <bot name> a level <bot "
        "level> <bot gender> <bot race> <bot class>. Standing nearby is <unit type> <unit name> <unit subname> a level "
        "<unit level> <unit gender> <unit race> <unit faction> <unit class>. Answer as a roleplaying character. Limit "
        "responses to 100 characters.");

    patterns.start = GetTextWithQuotes("ResponseStartPattern", R"(('text':\s*'))");
    patterns.end = GetTextWithQuotes("ResponseEndPattern", R"(('|\b(?!<sender name>\b)(\w+):))");
    patterns.remove = GetText("ResponseDeletePattern", R"((\\n|<sender name>:|\\[^ ]+))");
    patterns.split = GetText("ResponseSplitPattern", R"((\*.*?\*)|(\[.*?\])|(\'.*\')|([^\*\[\] ][^\*\[\]]+?[.?!]))");
    CheckPattern("ResponseStartPattern", patterns.start);
    CheckPattern("ResponseEndPattern", patterns.end);
    CheckPattern("ResponseDeletePattern", patterns.remove);
    CheckPattern("ResponseSplitPattern", patterns.split);

    isGlobalContext = sConfigMgr->GetOption<bool>("Playerbots.LLM.GlobalContext", false);
    botToBotChance = GetNumber("BotToBotChatChance", 0);
    rpgChance = GetNumber("RpgAIChatChance", 100);

    blockedChannels.clear();
    std::string const channels = GetText("BlockedReplyChannels", "");
    for (std::string_view const name : Acore::Tokenize(channels, ',', false))
    {
        std::string const channel = Acore::String::Trim(std::string(name));
        auto const found = CHANNELS.find(channel);
        if (found != CHANNELS.end())
        {
            blockedChannels.insert(found->second);
        }
        else
        {
            LOG_ERROR("playerbots", "Playerbots.LLM.BlockedReplyChannels: there is no channel \"{}\".", channel);
        }
    }

    characters.clear();
    if (mode != LlmMode::OFF)
    {
        LoadCharacters(GetText("DefaultPromptsFile", "llm_character_card.txt"));
    }
}

// One bot in each line: "name::text".
void LlmSettings::LoadCharacters(std::string const& fileName)
{
    std::ifstream file(fileName);
    if (fileName.empty() || !file)
    {
        LOG_INFO("playerbots", "Playerbots.LLM: no file \"{}\" with the characters of the bots.", fileName);
        return;
    }

    constexpr std::string_view SEPARATOR = "::";
    for (std::string line; std::getline(file, line);)
    {
        line = Acore::String::Trim(line);
        if (line.empty() || line.starts_with('#'))
        {
            continue;
        }

        std::size_t const separator = line.find(SEPARATOR);
        std::string const name = Acore::String::Trim(line.substr(0, separator));
        if (separator == std::string::npos || name.empty())
        {
            LOG_ERROR("playerbots", "{}: this line has no \"name::text\": {}", fileName, line);
            continue;
        }

        characters[name] = Acore::String::Trim(line.substr(separator + SEPARATOR.size()));
    }

    LOG_INFO("playerbots", "Loaded {} characters of bots from {}.", characters.size(), fileName);
}
