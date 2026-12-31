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
    SayAction(PlayerbotAI* botAI);

    bool Execute(Event event) override;
    bool isUseful() override;
    std::string const getName() override { return "say::" + qualifier; }
};

/// What a bot answers when somebody says something near it, to it or in one of its channels (from cmangos).
class ChatReplyAction : public Action
{
public:
    ChatReplyAction(PlayerbotAI* botAI) : Action(botAI, "chat message") {}
    bool Execute(Event /*event*/) override { return true; }
    bool isUseful() override;

    static void ChatReplyDo(Player* bot, ChatQueuedReply const& heard);

private:
    static void HandleThunderfuryReply(PlayerbotAI* botAI, ChatChannelSource source);
    static void HandleToxicLinksReply(PlayerbotAI* botAI, ChatChannelSource source);
    static bool HandleWTBItemsReply(PlayerbotAI* botAI, ChatChannelSource source, std::string const& msg,
                                    std::string const& name);
    static bool HandleLFGQuestsReply(PlayerbotAI* botAI, ChatChannelSource source, std::string const& msg,
                                     std::string const& name);
    static void SendGeneralResponse(PlayerbotAI* botAI, ChatChannelSource source, std::string const& response,
                                    std::string const& name);
    static std::string GenerateReplyMessage(Player* bot, std::string const& incomingMessage, uint32 guid1,
                                            std::string const& name);
};

/// The command "speak": the bot says the text, after "/s", "/y", "/p", "/r", "/g" or the number of a channel ("/1").
class SpeakAction : public Action
{
public:
    SpeakAction(PlayerbotAI* botAI) : Action(botAI, "speak") {}
    bool Execute(Event event) override;
};

#endif
