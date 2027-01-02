/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AiChat.h"

#include <chrono>
#include <optional>
#include <regex>
#include <string_view>
#include <utility>

#include "BudgetValues.h"
#include "ChatHelper.h"
#include "Creature.h"
#include "DBCStores.h"
#include "NPCHandler.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "RandomPlayerbotMgr.h"
#include "Timer.h"
#include "World.h"
#include "WorldConfig.h"

namespace
{
// So that a message comes as fast as somebody types it.
constexpr uint32 MS_PER_LETTER = 200;
// Of one message in the chat.
constexpr std::size_t MAX_MESSAGE_SIZE = 200;
// What a bot remembers when the length of the context has no limit.
constexpr std::size_t MAX_CONTEXT_SIZE = 64 * 1024;
constexpr std::size_t MAX_CONTEXTS = 20;

/// The settings of the AI chat.
LlmSettings const& GetSettings()
{
    return sPlayerbotAIConfig.Llm;
}

/// How many letters of the talk the service gets.
std::size_t GetMaxContextSize()
{
    return GetSettings().contextLength ? GetSettings().contextLength : MAX_CONTEXT_SIZE;
}

/// Is the answer there?
bool IsReady(std::future<LlmAnswer> const& answer)
{
    return answer.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
}

/// The answer. Empty when the program ends.
LlmAnswer Take(std::future<LlmAnswer>& answer)
{
    try
    {
        return answer.get();
    }
    catch (std::future_error const& error)
    {
        return {{}, error.what()};
    }
}

/// Is this moment over?
bool HasPassed(uint32 time)
{
    return int32(getMSTime() - time) >= 0;
}

/// The model marks what somebody does and does not say: "*smiles*".
bool IsEmote(std::string const& message)
{
    return message.starts_with('*') || message.starts_with('[');
}

/// The text without stars and brackets, which others in the game would not write.
std::string WithoutMarks(std::string message)
{
    std::erase_if(message, [](char c) { return c == '*' || c == '[' || c == ']'; });
    return message;
}

/// A player could write the name of a placeholder.
std::string WithoutPlaceholders(std::string text)
{
    PlayerbotTextMgr::replaceAll(text, "<", "*");
    PlayerbotTextMgr::replaceAll(text, ">", "*");
    return text;
}

/// The name of this area, or an empty text.
std::string GetAreaName(uint32 areaId)
{
    AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId);
    return area ? PlayerbotAI::GetLocalizedAreaName(area) : "";
}

/// What kind of creature this is, as a word.
std::string GetCreatureType(Creature* creature)
{
    switch (creature->GetCreatureType())
    {
        case CREATURE_TYPE_BEAST:
            return "beast";
        case CREATURE_TYPE_DRAGONKIN:
            return "dragonkin";
        case CREATURE_TYPE_DEMON:
            return "demon";
        case CREATURE_TYPE_ELEMENTAL:
            return "elemental";
        case CREATURE_TYPE_GIANT:
            return "giant";
        case CREATURE_TYPE_UNDEAD:
            return "undead";
        case CREATURE_TYPE_HUMANOID:
            return "humanoid";
        case CREATURE_TYPE_CRITTER:
            return "critter";
        case CREATURE_TYPE_MECHANICAL:
            return "mechanical";
        case CREATURE_TYPE_TOTEM:
            return "totem";
        default:
            return "being";
    }
}

/// The kind of chat as words for the service.
char const* DescribeChannel(ChatChannelSource source)
{
    switch (source)
    {
        case SRC_GUILD:
            return "in guild chat";
        case SRC_WORLD:
            return "in world chat";
        case SRC_GENERAL:
            return "in the general channel";
        case SRC_TRADE:
            return "in the trade channel";
        case SRC_LOOKING_FOR_GROUP:
            return "in looking for group";
        case SRC_LOCAL_DEFENSE:
            return "in the local defence channel";
        case SRC_WORLD_DEFENSE:
            return "in the world defence channel";
        case SRC_GUILD_RECRUITMENT:
            return "in guild recruitment";
        case SRC_SAY:
            return "directly";
        case SRC_WHISPER:
            return "in private message";
        case SRC_EMOTE:
            return "with body language";
        case SRC_TEXT_EMOTE:
            return "with an emote";
        case SRC_YELL:
            return "with a yell";
        case SRC_PARTY:
            return "in party chat";
        case SRC_RAID:
            return "in raid chat";
        default:
            return "";
    }
}

/// How the bot answers: in the place where it heard the question.
ChatMsg GetAnswerType(ChatChannelSource source)
{
    switch (source)
    {
        case SRC_SAY:
            return CHAT_MSG_SAY;
        case SRC_YELL:
            return CHAT_MSG_YELL;
        case SRC_PARTY:
            return CHAT_MSG_PARTY;
        case SRC_GUILD:
            return CHAT_MSG_GUILD;
        case SRC_WORLD:
        case SRC_GENERAL:
        case SRC_TRADE:
        case SRC_LOCAL_DEFENSE:
        case SRC_WORLD_DEFENSE:
        case SRC_LOOKING_FOR_GROUP:
        case SRC_GUILD_RECRUITMENT:
            return CHAT_MSG_CHANNEL;
        default:
            return CHAT_MSG_WHISPER;
    }
}
}  // namespace

bool AiChat::IsUsedBy(PlayerbotAI* botAI)
{
    LlmMode const mode = GetSettings().mode;
    return mode == LlmMode::ALL || (mode != LlmMode::OFF && botAI->HasStrategy("ai chat", BOT_STATE_NON_COMBAT));
}

void AiChat::Update()
{
    for (auto question = _questions.begin(); question != _questions.end();)
    {
        if (!IsReady(question->answer))
        {
            ++question;
            continue;
        }

        QueueMessages(*question);
        question = _questions.erase(question);
    }

    for (auto message = _messages.begin(); message != _messages.end();)
    {
        if (!HasPassed(message->waitUntil))
        {
            ++message;
            continue;
        }

        _botAI->SendChatPacket(message->type, message->text, message->target);
        message = _messages.erase(message);
    }

    if (_talk)
    {
        UpdateTalk();
    }

    if (_test.valid() && IsReady(_test))
    {
        LlmAnswer const answer = Take(_test);
        for (std::string const& part : LlmText::SplitLongMessage(answer.raw.substr(0, 2000), MAX_MESSAGE_SIZE))
        {
            _botAI->TellMasterNoFacing(part);
        }

        for (std::string const& message : answer.messages)
        {
            _botAI->TellMasterNoFacing("=> " + message);
        }
    }
}

void AiChat::QueueMessages(Question& question)
{
    LlmAnswer const answer = Take(question.answer);
    if (_botAI->HasStrategy("debug llm", BOT_STATE_NON_COMBAT))
    {
        for (std::string const& part : LlmText::SplitLongMessage(answer.raw.substr(0, 2000), MAX_MESSAGE_SIZE))
        {
            _botAI->TellMasterNoFacing("d:" + part);
        }
    }

    // The time in which the model thought is a part of the time for typing.
    uint32 time = question.askedAt;
    for (std::string const& message : answer.messages)
    {
        bool const isEmote = IsEmote(message);
        if (isEmote && question.type != CHAT_MSG_SAY && question.type != CHAT_MSG_WHISPER)
        {
            continue;
        }

        for (std::string const& part :
             LlmText::SplitLongMessage(isEmote ? WithoutMarks(message) : message, MAX_MESSAGE_SIZE))
        {
            time += part.size() * MS_PER_LETTER;
            if (HasPassed(time))
            {
                time = getMSTime();
            }

            _messages.push_back(
                Message{isEmote ? CHAT_MSG_EMOTE : question.type, isEmote ? "" : question.target, part, time});
            // The bot hears itself everywhere but here.
            if (question.type == CHAT_MSG_WHISPER)
            {
                AddToContext(question.context, _botAI->GetBot()->GetName() + ":" + part);
            }
        }
    }
}

LlmText::Placeholders AiChat::Describe(Unit* unit, std::string const& name, Player* observer)
{
    std::string const start = "<" + name + " ";
    std::string const zone = GetAreaName(unit->GetZoneId());
    FactionTemplateEntry const* factionTemplate = unit->GetFactionTemplateEntry();
    FactionEntry const* faction = factionTemplate ? sFactionStore.LookupEntry(factionTemplate->faction) : nullptr;
    Creature* creature = unit->ToCreature();

    return {
        {start + "name>", unit->GetName()},
        {start + "gender>", unit->getGender() == GENDER_FEMALE ? "female" : "male"},
        {start + "level>", std::to_string(unit->GetLevel())},
        {start + "class>", ChatHelper::FormatClass(unit->getClass())},
        {start + "race>", unit->getRace() ? ChatHelper::FormatRace(unit->getRace()) : ""},
        {start + "faction>", faction ? faction->name[sWorld->GetDefaultDbcLocale()] : ""},
        {start + "zone>", zone},
        {start + "subzone>", unit->GetAreaId() != unit->GetZoneId() ? GetAreaName(unit->GetAreaId()) : ""},
        {start + "type>", creature ? GetCreatureType(creature) : "player"},
        {start + "subname>", creature ? creature->GetCreatureTemplate()->SubName : ""},
        {start + "gossip>", creature && observer ? DescribeGossip(creature, observer) : ""},
    };
}

// What the creature says to a player who talks to it.
std::string AiChat::DescribeGossip(Creature* creature, Player* reader)
{
    constexpr std::size_t MAX_SIZE = 1000;
    std::string gossip;
    auto const add = [&gossip](std::string const& text)
    {
        if (!text.empty() && gossip.size() < MAX_SIZE)
        {
            gossip += " " + text;
        }
    };

    if (GossipText const* text = sObjectMgr->GetGossipText(reader->GetGossipTextId(creature)))
    {
        add(text->Options[0].Text_0.empty() ? text->Options[0].Text_1 : text->Options[0].Text_0);
    }

    auto const [firstItem, lastItem] =
        sObjectMgr->GetGossipMenuItemsMapBounds(creature->GetCreatureTemplate()->GossipMenuId);
    for (auto item = firstItem; item != lastItem; ++item)
    {
        add(item->second.OptionText);
    }

    // The words that the client fills in for the reader.
    static std::regex const GENDER(R"(\$[gG]\s*([^:;]*?)\s*:\s*([^;]*?)\s*;)");
    gossip = std::regex_replace(gossip, GENDER, reader->getGender() == GENDER_FEMALE ? "$2" : "$1");
    for (char const* name : {"$N", "$n"})
    {
        PlayerbotTextMgr::replaceAll(gossip, name, reader->GetName());
    }

    for (char const* race : {"$R", "$r"})
    {
        PlayerbotTextMgr::replaceAll(gossip, race, ChatHelper::FormatRace(reader->getRace()));
    }

    for (char const* className : {"$C", "$c"})
    {
        PlayerbotTextMgr::replaceAll(gossip, className, ChatHelper::FormatClass(reader->getClass()));
    }

    for (char const* newLine : {"$B", "$b"})
    {
        PlayerbotTextMgr::replaceAll(gossip, newLine, " ");
    }

    return WithoutPlaceholders(gossip);
}

LlmQuestion AiChat::MakeQuestion(std::string const& prePrompt, std::string const& prompt, std::string const& postPrompt,
                                 std::string& context, LlmText::Placeholders const& placeholders)
{
    LlmText::Placeholders parts = {
        {"<pre prompt>", LlmText::Fill(prePrompt, placeholders)},
        {"<prompt>", LlmText::Fill(prompt, placeholders)},
        {"<post prompt>", LlmText::Fill(postPrompt, placeholders)},
    };

    std::size_t length = context.size();
    for (auto const& [name, text] : parts)
    {
        length += text.size();
    }

    LlmText::LimitContext(context, length, GetMaxContextSize());
    parts["<context>"] = context;

    return {LlmText::Fill(GetSettings().apiJson, LlmText::EscapeForJson(parts)),
            LlmText::Fill(GetSettings().patterns, placeholders)};
}

std::string AiChat::GetContextName(ChatChannelSource source, std::string const& player)
{
    if (GetSettings().isGlobalContext)
    {
        return "";
    }

    return source == SRC_WHISPER ? player : std::to_string(source);
}

void AiChat::AddToContext(std::string const& name, std::string const& message)
{
    if (_contexts.size() >= MAX_CONTEXTS && !_contexts.contains(name))
    {
        _contexts.clear();
    }

    std::string& context = _contexts[name];
    context += " " + WithoutPlaceholders(message);
    LlmText::LimitContext(context, context.size(), GetMaxContextSize());
}

void AiChat::Remember(ChatChannelSource source, std::string const& message)
{
    if (source != SRC_WHISPER && source != SRC_UNDEFINED)
    {
        AddToContext(GetContextName(source, ""), _botAI->GetBot()->GetName() + ":" + message);
    }
}

// Between bots only when a player hears it.
bool AiChat::IsHeardByPlayer(PlayerbotAI* botAI, ChatChannelSource source)
{
    Player* bot = botAI->GetBot();
    auto const hasPlayer = [bot](auto const& condition)
    {
        for (Player* player : sRandomPlayerbotMgr.GetPlayers())
        {
            if (player->IsInWorld() && player->GetTeamId() == bot->GetTeamId() && condition(player))
            {
                return true;
            }
        }

        return false;
    };

    switch (source)
    {
        case SRC_SAY:
            return botAI->HasPlayerNearby(sWorld->getFloatConfig(CONFIG_LISTEN_RANGE_SAY));
        case SRC_YELL:
            return botAI->HasPlayerNearby(sWorld->getFloatConfig(CONFIG_LISTEN_RANGE_YELL));
        case SRC_PARTY:
            return !botAI->GetRealPlayersInGroup().empty();
        case SRC_GUILD:
            return bot->GetGuildId() &&
                   hasPlayer([bot](Player* player) { return player->GetGuildId() == bot->GetGuildId(); });
        case SRC_GENERAL:
        case SRC_LOCAL_DEFENSE:
            return hasPlayer([bot](Player* player) { return player->GetZoneId() == bot->GetZoneId(); });
        case SRC_TRADE:
        case SRC_GUILD_RECRUITMENT:
            return hasPlayer(
                [](Player* player)
                {
                    AreaTableEntry const* zone = sAreaTableStore.LookupEntry(player->GetZoneId());
                    return zone && (zone->flags & AREA_FLAG_SLAVE_CAPITAL);
                });
        case SRC_WORLD:
        case SRC_LOOKING_FOR_GROUP:
        case SRC_WORLD_DEFENSE:
            return hasPlayer([](Player* /*player*/) { return true; });
        default:
            return false;
    }
}

void AiChat::Answer(ChatQueuedReply const& heard, ChatChannelSource source)
{
    Player* bot = _botAI->GetBot();
    Player* speaker = ObjectAccessor::FindPlayer(ObjectGuid::Create<HighGuid::Player>(heard.m_guid1));
    if (!speaker || speaker == bot)
    {
        return;
    }

    LlmSettings const& settings = GetSettings();
    std::string const contextName = GetContextName(source, heard.m_name);
    std::string const message = WithoutPlaceholders(heard.m_msg);

    bool const isPlayer = IsRealPlayer(speaker) || IsSelfBot(speaker);
    if (!isPlayer && (!IsHeardByPlayer(_botAI, source) || urand(0, 99) >= settings.botToBotChance))
    {
        AddToContext(contextName, heard.m_name + ":" + message);
        return;
    }

    LlmText::Placeholders placeholders = {
        {"<sender name>", bot->GetName()},
        {"<receiver name>", speaker->GetName()},
        {"<expansion name>", "Wrath of the Lich King"},
        {"<channel name>", DescribeChannel(source)},
        {"<initial message>", message},
    };
    placeholders.merge(Describe(bot, "bot", nullptr));
    placeholders.merge(Describe(speaker, "other", nullptr));

    std::string prePrompt = settings.prePrompt;
    auto const character = settings.characters.find(bot->GetName());
    if (character != settings.characters.end())
    {
        prePrompt += " " + character->second;
    }

    auto const known = _contexts.find(contextName);
    std::string context = known != _contexts.end() ? known->second : "";
    LlmQuestion question = MakeQuestion(prePrompt, settings.prompt, settings.postPrompt, context, placeholders);
    AddToContext(contextName, LlmText::Fill(settings.prompt, placeholders));

    ChatMsg const type = GetAnswerType(source);
    std::string target;
    if (type == CHAT_MSG_WHISPER)
    {
        target = speaker->GetName();
    }
    else if (type == CHAT_MSG_CHANNEL)
    {
        target = heard.m_chanName;
    }

    _questions.push_back(
        Question{type, target, contextName, getMSTime(), LlmClient::instance().Ask(std::move(question))});
}

bool AiChat::StartTalk(Creature* creature, std::string const& firstMessage)
{
    Player* bot = _botAI->GetBot();
    if (!creature || !creature->IsAlive() || _talk)
    {
        return false;
    }

    if (firstMessage.empty() &&
        (!IsUsedBy(_botAI) || creature->GetGUID() == _lastCreature || urand(0, 99) >= GetSettings().rpgChance ||
         !_botAI->HasPlayerNearby(sWorld->getFloatConfig(CONFIG_LISTEN_RANGE_SAY))))
    {
        return false;
    }

    _lastCreature = creature->GetGUID();
    _talk = std::make_unique<Talk>();
    _talk->creature = creature->GetGUID();
    if (firstMessage.empty())
    {
        _talk->turns = urand(5, 11);
    }
    else
    {
        // The next turn is the one of the creature.
        _talk->turns = 11;
        bot->Say(firstMessage, _botAI->GetLanguage(), creature);
        _talk->context = " " + bot->GetName() + ":" + WithoutPlaceholders(firstMessage);
    }

    return true;
}

void AiChat::UpdateTalk()
{
    Player* bot = _botAI->GetBot();
    float const range = sWorld->getFloatConfig(CONFIG_LISTEN_RANGE_SAY);
    Creature* creature = ObjectAccessor::GetCreature(*bot, _talk->creature);
    if (!creature || !creature->IsAlive() || !bot->IsAlive() || bot->IsInCombat() || creature->IsInCombat() ||
        !bot->IsWithinDist(creature, range) || !_botAI->HasPlayerNearby(range))
    {
        _talk.reset();
        return;
    }

    if (!HasPassed(_talk->waitUntil))
    {
        return;
    }

    if (!_talk->messages.empty())
    {
        std::string const message = std::move(_talk->messages.front());
        _talk->messages.pop_front();
        SayInTalk(creature, message);
        _talk->waitUntil = getMSTime() + message.size() * MS_PER_LETTER;
        if (_talk->messages.empty())
        {
            --_talk->turns;
        }

        return;
    }

    if (!_talk->answer.valid())
    {
        if (_talk->turns)
        {
            AskForNextTurn(creature);
        }
        else
        {
            _talk.reset();
        }

        return;
    }

    if (!IsReady(_talk->answer))
    {
        return;
    }

    for (std::string const& message : Take(_talk->answer).messages)
    {
        for (std::string& part : LlmText::SplitLongMessage(message, MAX_MESSAGE_SIZE))
        {
            _talk->messages.push_back(std::move(part));
        }
    }

    // A model that is gone, or has nothing to say.
    if (_talk->messages.empty())
    {
        _talk.reset();
    }
}

void AiChat::AskForNextTurn(Creature* creature)
{
    Player* bot = _botAI->GetBot();
    AiObjectContext* context = _botAI->GetAiObjectContext();
    LlmSettings const& settings = GetSettings();

    bool const isBotTalking = _talk->turns % 2 == 0;
    LlmText::Placeholders placeholders = {
        {"<sender name>", isBotTalking ? bot->GetName() : creature->GetName()},
        {"<receiver name>", isBotTalking ? creature->GetName() : bot->GetName()},
        {"<expansion name>", "Wrath of the Lich King"},
    };
    placeholders.merge(Describe(bot, "bot", nullptr));
    placeholders.merge(Describe(creature, "unit", bot));

    std::string prePrompt = settings.rpgPrompt;
    switch (creature->IsQuestGiver() ? bot->GetQuestDialogStatus(creature) : DIALOG_STATUS_NONE)
    {
        case DIALOG_STATUS_AVAILABLE:
        case DIALOG_STATUS_AVAILABLE_REP:
            prePrompt += " <unit name> can offer <bot name> a new quest.";
            break;
        case DIALOG_STATUS_REWARD:
        case DIALOG_STATUS_REWARD2:
        case DIALOG_STATUS_REWARD_REP:
            prePrompt += " <bot name> has just finished a quest for <unit name>.";
            break;
        default:
            break;
    }

    if (creature->HasNpcFlag(UNIT_NPC_FLAG_REPAIR) && AI_VALUE(bool, "can repair"))
    {
        prePrompt += " <unit name> can repair <bot name>'s broken equipment.";
    }
    else if (creature->HasNpcFlag(UNIT_NPC_FLAG_VENDOR) && AI_VALUE(bool, "can sell"))
    {
        prePrompt += " <bot name> has items <unit name> will buy.";
    }
    else if (creature->HasNpcFlag(UNIT_NPC_FLAG_VENDOR))
    {
        prePrompt += " <unit name> has items <bot name> wants to buy.";
    }

    if (!placeholders["<unit gossip>"].empty())
    {
        prePrompt += " <unit name>:<unit gossip>";
    }

    switch (urand(0, 10))
    {
        case 0:
            prePrompt += " <bot name> wants to ask <unit name> about the zone.";
            break;
        case 1:
            prePrompt += " <bot name> wants to ask <unit name> about lore they know about.";
            break;
        case 2:
            prePrompt += " <bot name> wants to ask <unit name> about recent events.";
            break;
        case 3:
            prePrompt += " <bot name> wants to ask <unit name> about nearby npcs.";
            break;
        default:
            prePrompt += " <bot name> wants to have a chat with <unit name>.";
            break;
    }

    std::string const goodbye = _talk->turns == 2 ? "[<bot name> has to go. Say goodbye.]" : "";
    _talk->answer = LlmClient::instance().Ask(
        MakeQuestion(prePrompt, "", goodbye + settings.postPrompt, _talk->context, placeholders));
}

void AiChat::SayInTalk(Creature* creature, std::string const& message)
{
    Player* bot = _botAI->GetBot();
    bool const isBotTalking = _talk->turns % 2 == 0;
    Unit* const speaker = isBotTalking ? static_cast<Unit*>(bot) : creature;
    Unit* const listener = isBotTalking ? static_cast<Unit*>(creature) : bot;
    if (!IsEmote(message))
    {
        speaker->Say(message, _botAI->GetLanguage(), listener);
    }
    else if (isBotTalking)
    {
        speaker->TextEmote(WithoutMarks(message), listener);
    }
    else
    {
        // The client takes this text for a format, where "%s" is the name.
        std::string emote = WithoutMarks(message);
        std::erase(emote, '%');
        speaker->TextEmote("%s " + emote, listener);
    }

    _talk->context += " " + speaker->GetName() + ": " + WithoutPlaceholders(message);
    LlmText::LimitContext(_talk->context, _talk->context.size(), GetMaxContextSize());
}

void AiChat::Test(std::string const& prompt)
{
    std::string context;
    _test = LlmClient::instance().Ask(MakeQuestion("", WithoutPlaceholders(prompt), "", context, {}));
}
