/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SAYACTION_H
#define PLAYERBOTS_SAYACTION_H

#include "Action.h"
#include "NamedObjectContext.h"
#include "PlayerbotAI.h"

class PlayerbotAI;

/// The bot says a line that fits what happens, such as "low health".
class SayAction : public Action, public Qualified
{
public:
    /// The action "say" of a bot.
    SayAction(PlayerbotAI* botAI);

    /// Chooses a line with this name, and says it.
    bool Execute(Event event) override;
    /// Yes when it said nothing of this kind for a while. Not with the strategy "silent".
    bool isUseful() override;
    /// "say::" and the name of the line.
    std::string const getName() override { return "say::" + qualifier; }
};

/// What a bot answers when somebody says something near it, to it or in one of its channels (from cmangos).
class ChatReplyAction : public Action
{
public:
    /// The action "chat message" of a bot.
    ChatReplyAction(PlayerbotAI* botAI) : Action(botAI, "chat message") {}
    /// Nothing to do: `ChatReplyDo` answers.
    bool Execute(Event /*event*/) override { return true; }
    /// Not with the strategy "silent".
    bool isUseful() override;

    /// Answers a message that the bot heard.
    static void ChatReplyDo(Player* bot, ChatQueuedReply const& heard);

private:
    /// Answers the old joke about Thunderfury.
    static void HandleThunderfuryReply(PlayerbotAI* botAI, ChatChannelSource source);
    /// Answers a joke with a link in it with another one.
    static void HandleToxicLinksReply(PlayerbotAI* botAI, ChatChannelSource source);
    /// Answers somebody who looks for an item that the bot has.
    /// @return false when it is about something else
    static bool HandleWTBItemsReply(PlayerbotAI* botAI, ChatChannelSource source, std::string const& msg,
                                    std::string const& name);
    /// Answers somebody who looks for others for a quest that the bot has.
    /// @return false when it is about something else
    static bool HandleLFGQuestsReply(PlayerbotAI* botAI, ChatChannelSource source, std::string const& msg,
                                     std::string const& name);
    /// Says the answer in the same chat, or whispers it.
    static void SendGeneralResponse(PlayerbotAI* botAI, ChatChannelSource source, std::string const& response,
                                    std::string const& name);
    /// Makes an answer that fits the message, as well as it can.
    static std::string GenerateReplyMessage(Player* bot, std::string const& incomingMessage, uint32 guid1,
                                            std::string const& name);
};

/// The command "speak": the bot says the text, after "/s", "/y", "/p", "/r", "/g" or the number of a channel ("/1").
class SpeakAction : public Action
{
public:
    /// The action "speak" of a bot.
    SpeakAction(PlayerbotAI* botAI) : Action(botAI, "speak") {}
    /// Reads where to say it, and says it.
    bool Execute(Event event) override;
};

#endif
