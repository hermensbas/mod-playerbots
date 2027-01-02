/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ChatFilter.h"
#include "AiFactory.h"
#include "DBCStores.h"
#include "Group.h"
#include "GuildMgr.h"
#include "GuildOrderMgr.h"
#include "ItemUsageValue.h"
#include "Playerbots.h"
#include "RtiTargetValue.h"
#include <algorithm>
#include <cctype>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

/// The text in small letters.
static std::string ToLower(std::string const& str)
{
    std::string out = str;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return std::tolower(c); });
    return out;
}

std::string const ChatFilter::Filter(std::string& message)
{
    if (message.find("@") == std::string::npos)
    {
        return message;
    }

    return message.substr(message.find(" ") + 1);
}

/// An order for a role: "@tank", "@heal", "@dps", "@ranged", "@melee".
class StrategyChatFilter : public ChatFilter
{
public:
    /// For one bot.
    StrategyChatFilter(PlayerbotAI* botAI) : ChatFilter(botAI) {}

    /// Empty when the bot has another role.
    std::string const Filter(std::string& message) override
    {
        Player* bot = botAI->GetBot();
        std::string msgLower = ToLower(message);

        bool tank = msgLower.find("@tank") == 0;
        if (tank && !PlayerbotAI::IsTank(bot))
        {
            return "";
        }

        bool dps = msgLower.find("@dps") == 0;
        if (dps && (PlayerbotAI::IsTank(bot) || PlayerbotAI::IsHeal(bot)))
        {
            return "";
        }

        bool heal = msgLower.find("@heal") == 0;
        if (heal && !PlayerbotAI::IsHeal(bot))
        {
            return "";
        }

        bool ranged = msgLower.find("@ranged") == 0;
        if (ranged && !PlayerbotAI::IsRanged(bot))
        {
            return "";
        }

        bool melee = msgLower.find("@melee") == 0;
        if (melee && PlayerbotAI::IsRanged(bot))
        {
            return "";
        }

        bool rangeddps = msgLower.find("@rangeddps") == 0;
        if (rangeddps && (!PlayerbotAI::IsRanged(bot) || PlayerbotAI::IsTank(bot) || PlayerbotAI::IsHeal(bot)))
        {
            return "";
        }

        bool meleedps = msgLower.find("@meleedps") == 0;
        if (meleedps && (!PlayerbotAI::IsMelee(bot) || PlayerbotAI::IsTank(bot) || PlayerbotAI::IsHeal(bot)))
        {
            return "";
        }

        if (tank || dps || heal || ranged || melee)
        {
            return ChatFilter::Filter(message);
        }

        return message;
    }
};

/// "@guild", "@guild=Name", "@noguild" and "@gleader" (from cmangos).
class GuildChatFilter : public ChatFilter
{
public:
    /// For one bot.
    GuildChatFilter(PlayerbotAI* botAI) : ChatFilter(botAI) {}

    /// Empty when it is not for the guild or the rank of the bot.
    std::string const Filter(std::string& message) override
    {
        std::string const word = ToLower(message.substr(0, message.find(' ')));
        constexpr std::string_view WITH_NAME = "@guild=";
        constexpr std::string_view WITH_RANK = "@rank=";
        Player* bot = botAI->GetBot();
        Guild const* guild = sGuildMgr->GetGuildById(bot->GetGuildId());
        bool isFor = false;
        if (word == "@guild")
        {
            isFor = guild;
        }
        else if (word == "@noguild")
        {
            isFor = !guild;
        }
        else if (word == "@gleader")
        {
            isFor = guild && guild->GetLeaderGUID() == bot->GetGUID();
        }
        else if (guild && word.starts_with(WITH_NAME))
        {
            isFor = word.substr(WITH_NAME.size()) == GetAsWord(guild->GetName());
        }
        else if (guild && word.starts_with(WITH_RANK))
        {
            isFor =
                word.substr(WITH_RANK.size()) == GetAsWord(sGuildOrderMgr.GetRankName(guild->GetId(), bot->GetRank()));
        }

        return isFor ? ChatFilter::Filter(message) : message;
    }

private:
    /// A command ends its filter at the first space: "@rank=guildmaster".
    static std::string GetAsWord(std::string const& name)
    {
        std::string word = ToLower(name);
        std::erase(word, ' ');
        return word;
    }
};

/// An order for levels: "@60" or "@10-20".
class LevelChatFilter : public ChatFilter
{
public:
    /// For one bot.
    LevelChatFilter(PlayerbotAI* botAI) : ChatFilter(botAI) {}

    /// Empty when the bot has another level.
    std::string const Filter(std::string& message) override
    {
        Player* bot = botAI->GetBot();
        // "@60" or "@10-20". Not "@group1-4", and not the minus of a command: "@60 nc -loot".
        if (message.size() < 2 || message[0] != '@' || !std::isdigit(static_cast<unsigned char>(message[1])))
        {
            return message;
        }

        std::string const levels = message.substr(1, message.find(' ') - 1);
        size_t const dashPos = levels.find('-');
        uint32 const fromLevel = atoi(levels.c_str());
        uint32 const toLevel = dashPos == std::string::npos ? fromLevel : atoi(levels.substr(dashPos + 1).c_str());
        if (bot->GetLevel() >= fromLevel && bot->GetLevel() <= toLevel)
        {
            return ChatFilter::Filter(message);
        }

        return message;
    }
};

/// An order for bots with an icon, or whose enemy has it: "@skull".
class RtiChatFilter : public ChatFilter
{
public:
    /// For one bot.
    RtiChatFilter(PlayerbotAI* botAI) : ChatFilter(botAI)
    {
        rtis.push_back("@star");
        rtis.push_back("@circle");
        rtis.push_back("@diamond");
        rtis.push_back("@triangle");
        rtis.push_back("@moon");
        rtis.push_back("@square");
        rtis.push_back("@cross");
        rtis.push_back("@skull");
    }

    /// Empty when neither the bot nor its enemy has this icon.
    std::string const Filter(std::string& message) override
    {
        Player* bot = botAI->GetBot();
        std::string msgLower = ToLower(message);
        Group* group = bot->GetGroup();
        if (!group)
        {
            return message;
        }

        bool found = false;
        for (std::vector<std::string>::iterator i = rtis.begin(); i != rtis.end(); i++)
        {
            std::string const rti = *i;
            std::string rtiLower = ToLower(rti);
            // Not "@moonglade".
            bool isRti = msgLower.starts_with(rtiLower + " ");
            if (!isRti)
            {
                continue;
            }

            ObjectGuid rtiTarget = group->GetTargetIcon(RtiTargetValue::GetRtiIndex(rti.substr(1)));
            if (bot->GetGUID() == rtiTarget)
            {
                return ChatFilter::Filter(message);
            }

            Unit* target = *botAI->GetAiObjectContext()->GetValue<Unit*>("current target");
            if (!target)
            {
                return "";
            }

            if (target->GetGUID() != rtiTarget)
            {
                return "";
            }

            found |= isRti;
            if (found)
            {
                break;
            }
        }

        if (found)
        {
            return ChatFilter::Filter(message);
        }

        return message;
    }

private:
    std::vector<std::string> rtis;
};

/// An order for a class: "@mage".
class ClassChatFilter : public ChatFilter
{
public:
    /// For one bot.
    ClassChatFilter(PlayerbotAI* botAI) : ChatFilter(botAI)
    {
        classNames["@dk"] = CLASS_DEATH_KNIGHT;
        classNames["@deathknight"] = CLASS_DEATH_KNIGHT;
        classNames["@druid"] = CLASS_DRUID;
        classNames["@hunter"] = CLASS_HUNTER;
        classNames["@mage"] = CLASS_MAGE;
        classNames["@paladin"] = CLASS_PALADIN;
        classNames["@priest"] = CLASS_PRIEST;
        classNames["@rogue"] = CLASS_ROGUE;
        classNames["@shaman"] = CLASS_SHAMAN;
        classNames["@warlock"] = CLASS_WARLOCK;
        classNames["@warrior"] = CLASS_WARRIOR;
    }

    /// Empty when the bot has another class.
    std::string const Filter(std::string& message) override
    {
        Player* bot = botAI->GetBot();
        std::string msgLower = ToLower(message);

        bool found = false;
        for (std::map<std::string, uint8>::iterator i = classNames.begin(); i != classNames.end(); i++)
        {
            bool isClass = msgLower.find(ToLower(i->first)) == 0;
            if (isClass && bot->getClass() != i->second)
            {
                return "";
            }

            found |= isClass;
            if (found)
            {
                break;
            }
        }

        if (found)
        {
            return ChatFilter::Filter(message);
        }

        return message;
    }

private:
    std::map<std::string, uint8> classNames;
};

/// An order for a group of the raid: "@group2".
class SubGroupChatFilter : public ChatFilter
{
public:
    /// For one bot.
    SubGroupChatFilter(PlayerbotAI* botAI) : ChatFilter(botAI) {}

    /// Empty when the bot is in another group.
    std::string const Filter(std::string& message) override
    {
        Player* bot = botAI->GetBot();
        std::string msgLower = ToLower(message);
        if (msgLower.find("@group") == 0)
        {
            size_t spacePos = message.find(" ");
            if (spacePos == std::string::npos)
            {
                return message;
            }

            std::string pnum = message.substr(6, spacePos - 6);
            std::string actualMessage = message.substr(spacePos + 1);

            if (!bot->GetGroup())
            {
                return message;
            }

            // As in cmangos: no list of all numbers between the two. Every player can write any number here.
            int32 const subGroup = bot->GetSubGroup() + 1;
            std::istringstream ss(pnum);
            std::string token;
            while (std::getline(ss, token, ','))
            {
                size_t const dashPos = token.find("-");
                int32 from = atoi(token.c_str());
                int32 to = dashPos == std::string::npos ? from : atoi(token.substr(dashPos + 1).c_str());
                if (from > to)
                {
                    std::swap(from, to);
                }

                if (subGroup >= from && subGroup <= to)
                {
                    return actualMessage;
                }
            }
        }

        return message;
    }
};

// From cmangos: the full name of a build, for each class that has it.
std::vector<std::pair<std::pair<uint8, int>, std::string>> const FULL_NAMES = {
    {{CLASS_PALADIN, 0}, "holy"},        {{CLASS_PALADIN, 1}, "protection"},  {{CLASS_PALADIN, 2}, "retribution"},
    {{CLASS_PRIEST, 0}, "discipline"},   {{CLASS_PRIEST, 1}, "holy"},         {{CLASS_PRIEST, 2}, "shadow"},
    {{CLASS_MAGE, 0}, "arcane"},         {{CLASS_MAGE, 1}, "fire"},           {{CLASS_MAGE, 2}, "frost"},
    {{CLASS_WARRIOR, 0}, "arms"},        {{CLASS_WARRIOR, 1}, "fury"},        {{CLASS_WARRIOR, 2}, "protection"},
    {{CLASS_WARLOCK, 0}, "affliction"},  {{CLASS_WARLOCK, 1}, "demonology"},  {{CLASS_WARLOCK, 2}, "destruction"},
    {{CLASS_SHAMAN, 0}, "elemental"},    {{CLASS_SHAMAN, 1}, "enhancement"},  {{CLASS_SHAMAN, 2}, "restoration"},
    {{CLASS_DRUID, 0}, "balance"},       {{CLASS_DRUID, 1}, "feral"},         {{CLASS_DRUID, 2}, "restoration"},
    {{CLASS_HUNTER, 0}, "beastmastery"}, {{CLASS_HUNTER, 1}, "marksmanship"}, {{CLASS_HUNTER, 2}, "survival"},
    {{CLASS_ROGUE, 0}, "assassination"}, {{CLASS_ROGUE, 1}, "combat"},        {{CLASS_ROGUE, 2}, "subtlety"},
    {{CLASS_DEATH_KNIGHT, 0}, "blood"},  {{CLASS_DEATH_KNIGHT, 1}, "frost"},  {{CLASS_DEATH_KNIGHT, 2}, "unholy"}};

/// An order for a talent build: "@hpal".
class SpecChatFilter : public ChatFilter
{
public:
    /// For one bot.
    SpecChatFilter(PlayerbotAI* botAI) : ChatFilter(botAI)
    {
        // Map (class, specTab) to spec+class string
        specTabNames[{CLASS_PALADIN, 0}] = "hpal";
        specTabNames[{CLASS_PALADIN, 1}] = "ppal";
        specTabNames[{CLASS_PALADIN, 2}] = "rpal";
        specTabNames[{CLASS_PRIEST, 0}] = "disc";
        specTabNames[{CLASS_PRIEST, 1}] = "hpr";
        specTabNames[{CLASS_PRIEST, 2}] = "spr";
        specTabNames[{CLASS_MAGE, 0}] = "arc";
        specTabNames[{CLASS_MAGE, 1}] = "fire";
        specTabNames[{CLASS_MAGE, 2}] = "frost";
        specTabNames[{CLASS_WARRIOR, 0}] = "arms";
        specTabNames[{CLASS_WARRIOR, 1}] = "fury";
        specTabNames[{CLASS_WARRIOR, 2}] = "pwar";
        specTabNames[{CLASS_WARLOCK, 0}] = "affl";
        specTabNames[{CLASS_WARLOCK, 1}] = "demo";
        specTabNames[{CLASS_WARLOCK, 2}] = "dest";
        specTabNames[{CLASS_SHAMAN, 0}] = "ele";
        specTabNames[{CLASS_SHAMAN, 1}] = "enh";
        specTabNames[{CLASS_SHAMAN, 2}] = "rsha";
        specTabNames[{CLASS_DRUID, 0}] = "bal";
        // See below for feral druid
        specTabNames[{CLASS_DRUID, 2}] = "rdru";
        specTabNames[{CLASS_HUNTER, 0}] = "bmh";
        specTabNames[{CLASS_HUNTER, 1}] = "mmh";
        specTabNames[{CLASS_HUNTER, 2}] = "svh";
        specTabNames[{CLASS_ROGUE, 0}] = "mut";
        specTabNames[{CLASS_ROGUE, 1}] = "comb";
        specTabNames[{CLASS_ROGUE, 2}] = "sub";
        // See below for blood death knight
        specTabNames[{CLASS_DEATH_KNIGHT, 1}] = "fdk";
        specTabNames[{CLASS_DEATH_KNIGHT, 2}] = "udk";
    }

    /// Empty when the bot has another build.
    std::string const Filter(std::string& message) override
    {
        std::string msgLower = ToLower(message);
        std::string specPrefix;
        std::string rest;
        if (!ParseSpecPrefix(message, specPrefix, rest))
        {
            return message;
        }

        Player* bot = botAI->GetBot();
        if (!MatchesSpec(bot, specPrefix))
        {
            return "";
        }

        return rest;
    }

private:
    std::map<std::pair<uint8, int>, std::string> specTabNames;

    /// Takes the word for the build out of the message.
    /// @return false when there is none
    bool ParseSpecPrefix(std::string const& message, std::string& specPrefix, std::string& rest)
    {
        std::string const msgLower = ToLower(message);
        size_t const spacePos = msgLower.find(' ');
        if (spacePos == std::string::npos || !msgLower.starts_with('@'))
        {
            return false;
        }

        // The druids and the tanks among the death knights have no tab of their own.
        static std::set<std::string> const roles = {"bear", "cat", "bdkt", "bdkd"};
        std::string const word = msgLower.substr(1, spacePos - 1);
        auto const isWord = [&word](auto const& entry) { return entry.second == word; };
        if (!roles.contains(word) && std::none_of(specTabNames.begin(), specTabNames.end(), isWord) &&
            std::none_of(FULL_NAMES.begin(), FULL_NAMES.end(), isWord))
        {
            return false;
        }

        specPrefix = word;
        rest = message.substr(spacePos + 1);
        return true;
    }

    /// Has the bot this build? Short words such as "hpal" and full names count.
    bool MatchesSpec(Player* bot, std::string const& specPrefix)
    {
        uint8 cls = bot->getClass();
        int specTab = AiFactory::GetPlayerSpecTab(bot);
        if (std::any_of(FULL_NAMES.begin(), FULL_NAMES.end(), [&](auto const& entry)
                        { return entry.first == std::pair<uint8, int>(cls, specTab) && entry.second == specPrefix; }))
        {
            return true;
        }

        std::string botSpecClass;
        // For druids, specTab==1 is always feral; distinguish bear/cat at runtime by role
        if (cls == CLASS_DRUID && specTab == 1)
        {
            botSpecClass = PlayerbotAI::IsTank(bot) ? "bear" : "cat";
        }
        // For death knights, specTab==0 is always blood; distinguish tank/dps at runtime by role
        else if (cls == CLASS_DEATH_KNIGHT && specTab == 0)
        {
            botSpecClass = PlayerbotAI::IsTank(bot) ? "bdkt" : "bdkd";
        }
        else
        {
            auto it = specTabNames.find({cls, specTab});
            if (it != specTabNames.end())
            {
                botSpecClass = it->second;
            }
        }
        return ToLower(botSpecClass) == ToLower(specPrefix);
    }
};

/// An order for bots with a buff or debuff, or without it: "@aura", "@noaura".
class AuraChatFilter : public ChatFilter
{
public:
    /// For one bot.
    AuraChatFilter(PlayerbotAI* botAI) : ChatFilter(botAI) {}

    /// Empty when the bot has it, or does not have it.
    std::string const Filter(std::string& message) override
    {
        Player* bot = botAI->GetBot();
        std::string msgLower = ToLower(message);
        const std::string auraPrefix = "@aura";
        const std::string noAuraPrefix = "@noaura";
        size_t prefixLen = 0;
        bool isNoAura = false;
        if (msgLower.find(auraPrefix) == 0)
        {
            prefixLen = auraPrefix.length();
            isNoAura = false;
        }
        else if (msgLower.find(noAuraPrefix) == 0)
        {
            prefixLen = noAuraPrefix.length();
            isNoAura = true;
        }
        else
        {
            return message;
        }

        // Trim any leading spaces after @aura or @noaura (can use space between prefix and spell ID if desired, but not
        // required)
        std::string auraIdOrName = message.substr(prefixLen);
        auraIdOrName.erase(0, auraIdOrName.find_first_not_of(' '));
        if (auraIdOrName.empty())
        {
            return message;
        }

        uint32 auraId = 0;
        size_t spacePos = auraIdOrName.find(' ');
        std::string idStr = (spacePos != std::string::npos) ? auraIdOrName.substr(0, spacePos) : auraIdOrName;
        std::string rest = (spacePos != std::string::npos) ? auraIdOrName.substr(spacePos + 1) : "";
        if (!idStr.empty())
        {
            bool isNumeric = std::all_of(idStr.begin(), idStr.end(), ::isdigit);
            if (isNumeric)
            {
                auraId = atoi(idStr.c_str());
            }
        }

        if (auraId == 0)
        {
            return message;
        }

        bool hasAura = bot->HasAura(auraId);
        bool match = isNoAura ? !hasAura : hasAura;
        return match ? rest : "";
    }
};

/// An order for bots that a certain enemy attacks: "@aggroby".
class AggroByChatFilter : public ChatFilter
{
public:
    /// For one bot.
    AggroByChatFilter(PlayerbotAI* botAI) : ChatFilter(botAI) {}

    /// Empty when no such enemy attacks the bot.
    std::string const Filter(std::string& message) override
    {
        Player* bot = botAI->GetBot();
        std::string msgLower = ToLower(message);
        const std::string prefix = "@aggroby";
        size_t prefixLen = prefix.length();
        if (msgLower.find(prefix) != 0)
        {
            return message;
        }

        // Trim any leading spaces after @aggroby (can use space between prefix and entry ID/creature name if desired,
        // but not required)
        std::string enemyStr = message.substr(prefixLen);
        enemyStr.erase(0, enemyStr.find_first_not_of(' '));
        if (enemyStr.empty())
        {
            return message;
        }

        // If creature name is more than one word, it must be enclosed in quotes, e.g. @aggroby "Scarlet Commander
        // Mograine" flee
        std::string rest = "";
        std::string enemyName = "";
        bool isName = false;
        uint32 entryId = 0;

        if (enemyStr[0] == '"')
        {
            size_t endQuote = enemyStr.find('"', 1);
            if (endQuote != std::string::npos)
            {
                enemyName = enemyStr.substr(1, endQuote - 1);
                isName = true;
                size_t spacePos = enemyStr.find(' ', endQuote + 1);
                if (spacePos != std::string::npos)
                {
                    rest = enemyStr.substr(spacePos + 1);
                }
                else
                {
                    rest = "";
                }
            }
            else
            {
                enemyName = enemyStr.substr(1);
                isName = true;
                rest = "";
            }
        }
        else
        {
            size_t splitPos = enemyStr.find_first_of(" ");
            std::string idOrName = (splitPos != std::string::npos) ? enemyStr.substr(0, splitPos) : enemyStr;
            if (splitPos != std::string::npos)
            {
                rest = enemyStr.substr(splitPos + 1);
            }
            else
            {
                rest = "";
            }
            if (!idOrName.empty())
            {
                bool isNumeric = std::all_of(idOrName.begin(), idOrName.end(), ::isdigit);
                if (isNumeric)
                {
                    entryId = atoi(idOrName.c_str());
                }
                else
                {
                    enemyName = idOrName;
                    isName = true;
                }
            }
        }

        const float radius = 100.0f;
        GuidVector npcs = botAI->GetAiObjectContext()->GetValue<GuidVector>("nearest npcs")->Get();
        bool match = false;
        for (auto const& guid : npcs)
        {
            Creature* c = botAI->GetCreature(guid);
            if (!c)
            {
                continue;
            }

            bool nameMatch = isName && ToLower(c->GetName()) == ToLower(enemyName);
            bool idMatch = (entryId != 0) && c->GetEntry() == entryId;
            if ((nameMatch || idMatch) && c->GetDistance2d(bot) <= radius)
            {
                Unit* victim = c->GetVictim();
                if (victim && victim->GetGUID() == bot->GetGUID())
                {
                    match = true;
                    break;
                }
            }
        }
        return match ? rest : "";
    }
};

/// Words that ask one thing about the bot (from cmangos).
class StateChatFilter : public ChatFilter
{
public:
    /// For one bot.
    StateChatFilter(PlayerbotAI* botAI) : ChatFilter(botAI) {}

    /// Empty when it is not for this bot. A word that nobody knows stays in the message.
    std::string const Filter(std::string& message) override
    {
        std::string const lower = ToLower(message);
        if (!lower.starts_with('@'))
        {
            return message;
        }

        // The name of a zone can have a space.
        for (std::string const& place : GetPlaces())
        {
            if (lower.starts_with("@" + place + " "))
            {
                return message.substr(place.size() + 2);
            }
        }

        // So can the link of an item or a quest.
        std::size_t const end = GetEndOfWord(message);
        std::string const word = message.substr(1, end - 1);
        return end < message.size() && IsFor(word) ? message.substr(end + 1) : message;
    }

private:
    /// Where the first word ends. A link with spaces in it counts as one word.
    static std::size_t GetEndOfWord(std::string const& message)
    {
        std::size_t const space = message.find(' ');
        std::size_t const link = message.find("|H");
        bool const isLink = link != std::string::npos && link < space;
        std::size_t const end = isLink ? message.find("|r", link) : std::string::npos;
        return std::min(end != std::string::npos ? end + 2 : space, message.size());
    }

    /// The names of the zone, the area and the map where the bot is.
    std::vector<std::string> GetPlaces()
    {
        Player* bot = botAI->GetBot();
        std::vector<std::string> places;
        if (AreaTableEntry const* zone = sAreaTableStore.LookupEntry(bot->GetZoneId()))
        {
            places.push_back(ToLower(zone->area_name[LOCALE_enUS]));
        }

        if (MapEntry const* map = sMapStore.LookupEntry(bot->GetMapId()))
        {
            places.push_back(ToLower(map->name[LOCALE_enUS]));
        }

        std::erase_if(places, [](std::string const& place) { return place.empty(); });
        return places;
    }

    /// Is a message with this word for the bot?
    bool IsFor(std::string const& word)
    {
        Player* bot = botAI->GetBot();
        AiObjectContext* context = botAI->GetAiObjectContext();
        std::string const lower = ToLower(word);
        std::size_t const sign = lower.find('=');
        if (sign != std::string::npos)
        {
            return IsForParameter(lower.substr(0, sign), word.substr(sign + 1));
        }

        Group const* group = bot->GetGroup();
        bool const isLeader = group && group->GetLeaderGUID() == bot->GetGUID();
        bool const isTank = PlayerbotAI::IsTank(bot);
        bool const isHeal = PlayerbotAI::IsHeal(bot);
        if (lower == "notank")
        {
            return !isTank;
        }
        if (lower == "noheal")
        {
            return !isHeal;
        }
        if (lower == "nodps")
        {
            return isTank || isHeal;
        }
        if (lower == "nogroup")
        {
            return !group;
        }
        if (lower == "leader")
        {
            return isLeader;
        }
        if (lower == "raid")
        {
            return group && group->isRaidGroup();
        }
        if (lower == "noraid")
        {
            return !group || !group->isRaidGroup();
        }
        if (lower == "rleader")
        {
            return isLeader && group->isRaidGroup();
        }
        if (lower == "needrepair")
        {
            return AI_VALUE(uint8, "durability") <= 20;
        }
        if (lower == "bagfull")
        {
            return AI_VALUE(uint8, "bag space") >= 100;
        }
        if (lower == "bagalmostfull")
        {
            return AI_VALUE(uint8, "bag space") >= 80;
        }
        if (lower == "inside")
        {
            return bot->GetMap()->Instanceable();
        }
        if (lower == "outside")
        {
            return !bot->GetMap()->Instanceable();
        }
        if (lower == "random")
        {
            return urand(0, 1);
        }
        if (lower.starts_with(TIER) && lower.size() > TIER.size())
        {
            return IsForTier(lower.substr(TIER.size()));
        }

        static std::unordered_map<std::string, Races> const races = {
            {"human", RACE_HUMAN},       {"orc", RACE_ORC},       {"dwarf", RACE_DWARF},
            {"nightelf", RACE_NIGHTELF}, {"tauren", RACE_TAUREN}, {"undead", RACE_UNDEAD_PLAYER},
            {"gnome", RACE_GNOME},       {"troll", RACE_TROLL},   {"bloodelf", RACE_BLOODELF},
            {"draenei", RACE_DRAENEI}};
        auto const race = races.find(lower);
        return race != races.end() && bot->getRace() == race->second;
    }

    static constexpr std::string_view TIER = "tier";

    /// "7" or "7-8" (from cmangos): the average item level of its equipment is that of this raid equipment.
    bool IsForTier(std::string const& tiers)
    {
        if (!std::isdigit(static_cast<unsigned char>(tiers[0])))
        {
            return false;
        }

        // From tier 1. Equipment between two of them belongs to none.
        static constexpr std::pair<uint32, uint32> ITEM_LEVELS[] = {{61, 69},   {71, 76},   {77, 99},   {120, 132},
                                                                    {133, 145}, {146, 154}, {200, 213}, {225, 232},
                                                                    {233, 245}, {251, 277}};
        uint32 const itemLevel = botAI->GetEquipGearScore(botAI->GetBot());
        std::size_t const dash = tiers.find('-');
        uint32 const from = atoi(tiers.c_str());
        uint32 const to = dash == std::string::npos ? from : atoi(tiers.substr(dash + 1).c_str());
        for (uint32 tier = std::max(from, 1u); tier <= std::min<uint32>(to, std::size(ITEM_LEVELS)); ++tier)
        {
            if (itemLevel >= ITEM_LEVELS[tier - 1].first && itemLevel <= ITEM_LEVELS[tier - 1].second)
            {
                return true;
            }
        }

        return false;
    }

    /// Is a message with "name=value" for the bot?
    bool IsForParameter(std::string const& name, std::string const& value)
    {
        AiObjectContext* context = botAI->GetAiObjectContext();
        if (name == "nc" || name == "nonc")
        {
            return botAI->HasStrategy(ToLower(value), BOT_STATE_NON_COMBAT) == (name == "nc");
        }
        if (name == "co" || name == "noco")
        {
            return botAI->HasStrategy(ToLower(value), BOT_STATE_COMBAT) == (name == "co");
        }
        if (name == "dead" || name == "nodead")
        {
            return botAI->HasStrategy(ToLower(value), BOT_STATE_DEAD) == (name == "dead");
        }
        if (name == "react" || name == "noreact")
        {
            return botAI->HasStrategy(ToLower(value), BOT_STATE_REACTION) == (name == "react");
        }
        // Always the same part of the bots.
        if (name == "fixedrandom")
        {
            return botAI->GetBot()->GetGUID().GetCounter() % 100 < uint32(atoi(value.c_str()));
        }
        if (name == "random")
        {
            return urand(1, 100) <= uint32(atoi(value.c_str()));
        }
        if (name == "quest")
        {
            // One of these quests in the log, also when it is ready to hand in.
            auto const hasQuest = [this](uint32 questId)
            { return questId && botAI->GetBot()->FindQuestSlot(questId) < MAX_QUEST_LOG_SIZE; };
            std::size_t pos = value.find("Hquest:");
            if (pos == std::string::npos)
            {
                return hasQuest(atoi(value.c_str()));
            }

            for (; pos != std::string::npos; pos = value.find("Hquest:", pos + 1))
            {
                if (hasQuest(atoi(value.c_str() + pos + 7)))
                {
                    return true;
                }
            }

            return false;
        }

        ItemIds const itemIds = ChatHelper::parseItems(value);
        if (itemIds.empty())
        {
            return false;
        }

        ItemUsage const usage = AI_VALUE2(ItemUsage, "item usage", *itemIds.begin());
        bool const isToSell = usage == ITEM_USAGE_VENDOR || usage == ITEM_USAGE_AH || usage == ITEM_USAGE_BROKEN_AH;
        bool const isNeeded = usage == ITEM_USAGE_EQUIP || usage == ITEM_USAGE_REPLACE ||
                              usage == ITEM_USAGE_BAD_EQUIP || usage == ITEM_USAGE_FORCE_NEED;
        if (name == "use")
        {
            return usage != ITEM_USAGE_NONE && !isToSell;
        }
        if (name == "sell")
        {
            return isToSell;
        }
        if (name == "need")
        {
            return isNeeded;
        }

        return name == "greed" && usage != ITEM_USAGE_NONE && !isNeeded;
    }
};

CompositeChatFilter::CompositeChatFilter(PlayerbotAI* botAI) : ChatFilter(botAI)
{
    filters.push_back(new StrategyChatFilter(botAI));
    filters.push_back(new ClassChatFilter(botAI));
    filters.push_back(new RtiChatFilter(botAI));
    filters.push_back(new GuildChatFilter(botAI));
    filters.push_back(new StateChatFilter(botAI));
    filters.push_back(new LevelChatFilter(botAI));
    filters.push_back(new SubGroupChatFilter(botAI));
    filters.push_back(new SpecChatFilter(botAI));
    filters.push_back(new AuraChatFilter(botAI));
    filters.push_back(new AggroByChatFilter(botAI));
}

CompositeChatFilter::~CompositeChatFilter()
{
    for (std::vector<ChatFilter*>::iterator i = filters.begin(); i != filters.end(); i++)
    {
        delete (*i);
    }
}

std::string const CompositeChatFilter::Filter(std::string& message)
{
    // Several times: the player writes them in any order.
    std::string last;
    while (message.starts_with('@') && message != last)
    {
        last = message;
        for (auto* filter : filters)
        {
            message = filter->Filter(message);
            if (!message.starts_with('@'))
            {
                return message;
            }
        }
    }

    return message;
}
