/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PLAYERBOTCOMMANDHELP_H
#define PLAYERBOTS_PLAYERBOTCOMMANDHELP_H

#include "Chat.h"
#include "WorldSession.h"
#include <algorithm>
#include <iterator>
#include <string_view>

// The menu of `.playerbots`. A new command needs its line here too. A normal account only sees what it may use.
namespace PlayerbotCommandHelp
{
/// One line of the help: a command, its values and what it does.
struct Line
{
    // Without a word it is a heading.
    std::string_view word;
    std::string_view values;
    std::string_view text;
    bool isForAdmin = true;
};

inline constexpr Line MENU[] = {
    {"", "", "Your bots", false},
    {"bot", "", "Get bots, and let your own character play by itself", false},
    {"account", "", "Use the characters of another account of yours as bots", false},
    {"", "", "All random bots"},
    {"rndbot", "", "How they do, and commands for all of them"},
    {"ah", "", "Their auctions"},
    {"", "", "Tools"},
    {"travel", "", "The travel nodes: add, remove, save, make new"},
    {"debug", "", "Show the travel nodes, or the ways in a battleground"},
    {"pmon", "", "Measure what costs time"},
    {"exec", "<bot> <command>", "This bot does it, as if it told itself"},
    {"inspect", "<bot> <what>", "What it thinks: state strategy action target tpos position movement hp budget values"},
};

inline constexpr Line BOT[] = {
    {"", "", "A new bot", false},
    {"addclass", "<class> [male|female]",
     "Of your level. Classes: warrior paladin hunter rogue priest dk shaman mage "
     "warlock druid",
     false},
    {"lookup", "", "The classes, with pictures", false},
    {"", "", "Your own characters", false},
    {"add", "<name,name>", "They log in as bots. * = all of your group", false},
    {"addaccount", "<account>", "All characters of an account", false},
    {"remove", "<name>", "Logs a bot out. * = all of your group", false},
    {"list", "", "Your bots, and the characters that can be one", false},
    {"self", "", "Your own character plays by itself. The same again stops it. Only with an admin account"},
    {"always", "<name>", "It lives on as a bot while you are away, if the server allows it. The same again ends it",
     false},
    {"", "", "Change a bot that came with addclass", false},
    {"init=auto", "<name>", "New level, talents and equipment, as yours. Also init=rare, init=epic, init=<gear score>",
     false},
    {"levelup", "<name>", "One level more", false},
    {"refresh", "<name>", "Repairs, heals, new food. refresh=raid removes its saved dungeons and raids", false},
    {"random", "<name>", "A completely new bot", false},
    {"quests", "<name>", "Finishes the quests that open dungeons and raids. It empties the bags!", false},
    {"", "", "Careful"},
    {"initself", "",
     "New level, talents and equipment for your OWN character. Also initself=rare, =epic, "
     "=<gear score>"},
    {"reload", "", "Reads playerbots.conf again"},
};

inline constexpr Line RANDOM_BOTS[] = {
    {"", "", "Look"},
    {"stats", "", "How many there are, what they do, which have a problem, and what happened"},
    {"zones", "", "How many there are in each zone, the busiest first"},
    {"nodes", "", "The travel nodes. The same as travel stats, and nodes missing is travel missing"},
    {"queststats", "", "Which quests they finish or give up. In the console"},
    {"questdump", "", "The same in a file"},
    {"", "", "Change. Without a name: all of them"},
    {"refresh", "[name]", "Heals and repairs"},
    {"revive", "[name]", "A dead bot comes back"},
    {"teleport", "[name]", "To a place of its level"},
    {"grind", "[name]", "To a place with enemies of its level"},
    {"levelup", "[name]", "One level more"},
    {"init", "[name]", "New level, talents and equipment"},
    {"", "", "The server"},
    {"reload", "", "Reads playerbots.conf again"},
    {"update", "", "The manager looks at the bots now, not at its next turn"},
    {"", "", "Careful"},
    {"clear", "[name]", "Back to the first level"},
    {"reset", "", "Forgets what the server remembers about the bots. Restart after it"},
};

inline constexpr Line PERF_MON[] = {
    {"", "", "Measure"},
    {"toggle", "", "Starts to measure. The same again stops it"},
    {"reset", "", "Starts at zero"},
    {"", "", "Look"},
    {"total", "", "What costs the most time. The complete table is in the console"},
    {"tick", "", "The same for one update of the server, on average"},
    {"stack", "", "The same, and what called it. Very long"},
    {"map", "", "The same for each map apart. Together works too: tick map"},
};

inline constexpr Line ACCOUNT[] = {
    {"setKey", "<key>", "First, on the other account: choose a key, one word of at least 8 characters", false},
    {"link", "<account> <key>", "Then on your account: link the other one", false},
    {"linkedAccounts", "", "Shows your links", false},
    {"unlink", "<account>", "Ends the link", false},
};

inline constexpr Line AUCTION_HOUSE[] = {
    {"", "", "Look"},
    {"stats", "", "How many auctions there are, of bots and of players"},
    {"price", "<item>", "What bots ask and pay for an item"},
    {"", "", "Change"},
    {"update", "", "The bots look at the auction houses now"},
    {"clear", "", "Ends all auctions of bots without a bid"},
};

inline constexpr Line TRAVEL[] = {
    {"", "", "Look"},
    {"show", "[node | link]",
     "Shows the nodes and links of this zone as lights, for a minute. In a battleground: the ways of the bots"},
    {"stats", "", "How many nodes and links there are, and how many places of the game have one"},
    {"missing", "", "The places without a node, or that no bot can get to. In the console"},
    {"", "", "Change the nodes, first in memory"},
    {"addnode", "[name]", "A new node where you stand. Bots use it at once"},
    {"remnode", "", "Removes the nearest one, up to 50 yards away"},
    {"savenode", "", "Saves what you added and removed"},
    {"", "", "Careful"},
    {"generatenode", "", "At the next start the generated nodes and all links on foot are made new. It takes long"},
};

inline constexpr Line DEBUG[] = {
    {"zone", "showpath=all", "The same as travel show. Also showpath=node and showpath=link"},
    {"bg", "showpath=all",
     "The ways of the bots in this battleground. Also showpath=<number>, showcreature=<id>, "
     "showobject=<id>"},
};

/// Whether the text begins with a word of this menu.
template <std::size_t N>
bool HasWord(std::string_view text, Line const (&lines)[N])
{
    std::string_view const word = text.substr(0, text.find(' '));
    return !word.empty() &&
           std::any_of(std::begin(lines), std::end(lines), [word](Line const& line) { return line.word == word; });
}

/// `part`: the word behind `.playerbots`, or nothing for the whole menu.
template <std::size_t N>
void Send(ChatHandler* handler, std::string_view part, std::string_view title, Line const (&lines)[N])
{
    WorldSession* const session = handler->GetSession();
    bool const isAdmin = !session || session->GetSecurity() >= SEC_GAMEMASTER;
    // The console has no colors, and no dot in front of a command.
    std::string_view const green = session ? "|cff00ff00" : "";
    std::string_view const gold = session ? "|cffffd100" : "";
    std::string_view const blue = session ? "|cff80c0ff" : "";
    std::string_view const end = session ? "|r" : "";
    std::string_view const dot = session ? "." : "";

    handler->PSendSysMessage("{}Playerbots:{} {}", green, end, title);
    std::string_view heading;
    for (Line const& line : lines)
    {
        if (line.isForAdmin && !isAdmin)
        {
            continue;
        }

        if (line.word.empty())
        {
            heading = line.text;
            continue;
        }

        if (!heading.empty())
        {
            handler->PSendSysMessage("{}{}{}", blue, heading, end);
        }

        heading = {};
        handler->PSendSysMessage("  {}{}playerbots {}{}{}{}{}{} - {}", gold, dot, part, part.empty() ? "" : " ",
                                 line.word, end, line.values.empty() ? "" : " ", line.values, line.text);
    }
}
}  // namespace PlayerbotCommandHelp

#endif
