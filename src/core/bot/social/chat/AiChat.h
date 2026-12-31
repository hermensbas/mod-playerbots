/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_AICHAT_H
#define PLAYERBOTS_AICHAT_H

#include <deque>
#include <future>
#include <list>
#include <map>
#include <memory>
#include <string>

#include "LlmClient.h"
#include "LlmText.h"
#include "ObjectGuid.h"
#include "PlayerbotAI.h"
#include "PlayerbotTextMgr.h"
#include "SharedDefines.h"

class Creature;
class Player;
class Unit;

/**
 * The conversations of one bot that a language model writes: with players, and with creatures that it visits (from
 * cmangos, ChatReplyAction and RpgAIChatAction).
 *
 * Only used in the update of the bot, or in the world thread while no map updates.
 */
class AiChat
{
public:
    /// For one bot.
    explicit AiChat(PlayerbotAI* botAI) : _botAI(botAI) {}

    /// Whether the model talks for this bot.
    static bool IsUsedBy(PlayerbotAI* botAI);

    /// Says what is ready.
    void Update();

    /// Only in the world thread: who speaks can be on another map.
    void Answer(ChatQueuedReply const& heard, ChatChannelSource source);
    /// What the bot said itself.
    void Remember(ChatChannelSource source, std::string const& message);

    /// A short talk with a creature, once at each visit. Without a first message only sometimes, and when a player
    /// hears it.
    bool StartTalk(Creature* creature, std::string const& firstMessage = "");
    /// Does the bot talk with a creature now?
    [[nodiscard]] bool IsTalking() const { return _talk != nullptr; }

    /// For a test of the settings: tells the player of the bot what the server sends.
    void Test(std::string const& prompt);

private:
    /// A line that waits for its answer.
    struct Question
    {
        ChatMsg type;
        std::string target;   // the player of a whisper, or the channel
        std::string context;  // where it remembers the answer, for a whisper
        uint32 askedAt;
        std::future<LlmAnswer> answer;
    };

    /// A line that the bot says a little later, as if it had to type it.
    struct Message
    {
        ChatMsg type;
        std::string target;
        std::string text;
        uint32 waitUntil;
    };

    /// A talk with a creature. The bot speaks for both.
    struct Talk
    {
        ObjectGuid creature;
        uint32 turns{0};  // left. The bot has the even ones
        std::string context;
        uint32 waitUntil{0};
        std::future<LlmAnswer> answer{};
        std::deque<std::string> messages{};
    };

    /// All that the service may know about somebody: name, race, class, level, place. `observer`: who reads what the
    /// creature has to say.
    static LlmText::Placeholders Describe(Unit* unit, std::string const& name, Player* observer);
    /// What a creature says to somebody who speaks to it.
    static std::string DescribeGossip(Creature* creature, Player* reader);
    /// Puts a question for the service together, and shortens the talk before it when it is too long.
    static LlmQuestion MakeQuestion(std::string const& prePrompt, std::string const& prompt,
                                    std::string const& postPrompt, std::string& context,
                                    LlmText::Placeholders const& placeholders);
    /// Would a real player hear the answer of the bot in this chat?
    static bool IsHeardByPlayer(PlayerbotAI* botAI, ChatChannelSource source);
    /// Under which name the bot remembers this talk.
    static std::string GetContextName(ChatChannelSource source, std::string const& player);

    /// Remembers a sentence of this talk.
    void AddToContext(std::string const& name, std::string const& message);
    /// Cuts the answer into messages, and puts them in a queue.
    void QueueMessages(Question& question);
    /// Goes on with the talk with a creature, or ends it.
    void UpdateTalk();
    /// Asks the service what comes next in the talk.
    void AskForNextTurn(Creature* creature);
    /// Lets the bot or the creature say something.
    void SayInTalk(Creature* creature, std::string const& message);

    PlayerbotAI* const _botAI;
    std::list<Question> _questions;
    std::list<Message> _messages;
    std::map<std::string, std::string> _contexts;
    std::unique_ptr<Talk> _talk;
    ObjectGuid _lastCreature;
    std::future<LlmAnswer> _test;
};

#endif
