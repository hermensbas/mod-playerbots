/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CHATFILTER_H
#define PLAYERBOTS_CHATFILTER_H

#include "Common.h"
#include "PlayerbotAIAware.h"
#include <vector>

class PlayerbotAI;

/// The base for orders to some of the bots. An empty text means: not for this bot.
class ChatFilter : public PlayerbotAIAware
{
public:
    /// For one bot.
    ChatFilter(PlayerbotAI* botAI) : PlayerbotAIAware(botAI) {}
    /// Nothing to clean up.
    virtual ~ChatFilter() {}

    /// The message without its first word, or as it is when nothing in it chooses bots.
    virtual std::string const Filter(std::string& message);
};

/// All kinds of "@" together.
class CompositeChatFilter : public ChatFilter
{
public:
    /// For one bot.
    CompositeChatFilter(PlayerbotAI* botAI);

    /// Frees all kinds.
    virtual ~CompositeChatFilter();
    /// The message without these words, or empty when it is not for this bot.
    std::string const Filter(std::string& message) override;

private:
    std::vector<ChatFilter*> filters;
};

#endif
