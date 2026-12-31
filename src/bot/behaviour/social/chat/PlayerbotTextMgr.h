/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PLAYERBOTTEXTMGR_H
#define PLAYERBOTS_PLAYERBOTTEXTMGR_H

#include "Common.h"
#include <array>
#include <atomic>
#include <map>
#include <vector>

/// A line for bots out of the database, in all languages.
struct BotTextEntry
{
    /// `text`: the line in each language. `reply_type`: to what it is an answer.
    BotTextEntry(std::string name, std::map<uint32, std::string> text, uint32 say_type, uint32 reply_type)
        : m_name(name), m_text(text), m_sayType(say_type), m_replyType(reply_type)
    {
    }
    std::string m_name;
    std::map<uint32, std::string> m_text;
    uint32 m_sayType;
    uint32 m_replyType;
};

/// A line that a bot could answer.
struct ChatReplyData
{
    /// `guid`: who said it. `type`: in which kind of chat.
    ChatReplyData(uint32 guid, uint32 type, std::string chat) : m_type(type), m_guid(guid), m_chat(chat) {}
    uint32 m_type, m_guid = 0;
    std::string m_chat = "";
};

/// A line that a bot answers a little later.
struct ChatQueuedReply
{
    /// `time`: when the answer comes.
    ChatQueuedReply(uint32 type, uint32 guid1, uint32 guid2, std::string msg, std::string chanName, std::string name,
                    time_t time)
        : m_type(type), m_guid1(guid1), m_guid2(guid2), m_msg(msg), m_chanName(chanName), m_name(name), m_time(time)
    {
    }
    uint32 m_type;
    uint32 m_guid1;
    uint32 m_guid2;
    std::string m_msg;
    std::string m_chanName;
    std::string m_name;
    time_t m_time;
};

enum ChatReplyType
{
    REPLY_NOT_UNDERSTAND,
    REPLY_GRUDGE,
    REPLY_VICTIM,
    REPLY_ATTACKER,
    REPLY_HELLO,
    REPLY_NAME,
    REPLY_ADMIN_ABUSE
};

/// All lines for bots out of the database, in the language of the players.
class PlayerbotTextMgr
{
public:
    /// The only one, for the whole server.
    static PlayerbotTextMgr& instance()
    {
        static PlayerbotTextMgr instance;

        return instance;
    }

    /// A random line with this name. `placeholders`: what comes in place of "%name" and others.
    std::string GetBotText(std::string name, std::map<std::string, std::string> placeholders);
    /// A random line with this name.
    std::string GetBotText(std::string name);
    /// A random line of this kind of answer.
    std::string GetBotText(ChatReplyType replyType, std::map<std::string, std::string> placeholders);
    /// A random line of this kind of answer, for somebody with this name.
    std::string GetBotText(ChatReplyType replyType, std::string name);
    /// A random line with this name.
    /// @return false when there is none
    bool GetBotText(std::string name, std::string& text);
    /// A random line with this name.
    /// @return false when there is none
    bool GetBotText(std::string name, std::string& text, std::map<std::string, std::string> placeholders);
    /// A random line with this name, or the text from the code when there is none.
    std::string GetBotTextOrDefault(std::string name, std::string defaultText,
                                    std::map<std::string, std::string> placeholders);
    /// Reads the lines from the database.
    void LoadBotTexts();
    /// Reads from the database how often a bot says each of them.
    void LoadBotTextChance();
    /// Puts a text in place of another one, everywhere.
    static void replaceAll(std::string& str, std::string const& from, std::string const& to);
    /// Do the dice say that the bot should say this now?
    bool rollTextChance(std::string text);

    /// The language that most players use.
    uint32 GetLocalePriority();
    /// Counts the language of a player.
    void AddLocalePriority(uint32 locale);
    /// Forgets the languages of the players.
    void ResetLocalePriority();

private:
    /// Counts the languages from 0 on.
    PlayerbotTextMgr()
    {
        for (uint8 i = 0; i < TOTAL_LOCALES; ++i)
        {
            botTextLocalePriority[i] = 0;
        }
    };
    /// Nothing to clean up.
    ~PlayerbotTextMgr() = default;

    /// It cannot be copied.
    PlayerbotTextMgr(PlayerbotTextMgr const&) = delete;
    /// It cannot be assigned.
    PlayerbotTextMgr& operator=(PlayerbotTextMgr const&) = delete;

    /// It cannot be moved.
    PlayerbotTextMgr(PlayerbotTextMgr&&) = delete;
    /// It cannot be moved.
    PlayerbotTextMgr& operator=(PlayerbotTextMgr&&) = delete;

    std::map<std::string, std::vector<BotTextEntry>> botTexts;
    std::map<std::string, uint32> botTextChance;
    // The bots of all maps read them.
    std::array<std::atomic<uint32>, TOTAL_LOCALES> botTextLocalePriority;
};

#endif
